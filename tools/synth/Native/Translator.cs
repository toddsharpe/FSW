using System;
using System.Collections.Generic;
using System.Numerics;
using System.Runtime.InteropServices;
using System.Runtime.Intrinsics.X86;

namespace Synth;

//An instruction the interpreter runs in the middle of translated code: one there is no x64 for, or one that took a slow way, as a read of a device. Continue is where the code goes on.
internal unsafe struct Site
{
	public Insn Insn;
	public byte* Continue;
	public uint At;

	//The cycles that were counted ahead of it: all of its block's from it on, and those of what comes after it.
	public int Before;
	public int After;

	//The IT state it is in, and the one after it.
	public byte ItAt;
	public byte It;

	//Whether the code after it takes the FPU to be on.
	public bool Floats;
}

//Writes x64 code for a core's program, a block of instructions at a time as the program comes to each, and runs it. A block does what the interpreter does with the same instructions, cycle for cycle: it begins only when all of it fits before the core's limit, and hands the interpreter what it cannot do itself.
//Translator.Emit.cs has the x64 for each instruction. While code runs, RDI is the State, RSI the cycles, R8 the limit and R9 the Reaches; the rest are free.
internal sealed unsafe partial class Translator
{
	//Whether it can write code for this computer.
	public static readonly bool Works = OperatingSystem.IsLinux() && RuntimeInformation.ProcessArchitecture == Architecture.X64 && Fma.IsSupported && Lzcnt.IsSupported;

	private const int PageSize = 65536;
	private const int EntriesSize = PageSize / 2 * 8;
	private const int MostPages = 64;
	private const int SitesSize = 16 << 20;
	private const int CodeSize = 32 << 20;

	//Room for the code of any one block.
	private const int MostCode = 64 << 10;

	//What the code returns in place of a Site: it came to code that is not translated, or to a block that does not fit before the limit.
	private static readonly Site* Untranslated = null;
	public static readonly Site* Full = (Site*)1;

	private sealed class Page
	{
		public nint* Entries;

		//The halfwords some block was made from.
		public readonly bool[] Covered = new bool[PageSize / 2];
	}

	private readonly Cpu _cpu;
	private readonly State* _state;
	private readonly Fixed _memory;
	private readonly Reach* _reaches;
	private readonly byte* _entries;
	private readonly byte* _sites;
	private readonly byte* _code;
	private readonly byte* _enter;
	private readonly byte* _exit;
	private readonly byte* _full;
	private readonly byte* _leave;
	private readonly byte* _firstCode;
	private readonly Dictionary<uint, Page> _pages = [];
	private byte* _nextSite;
	private Assembler _a;

	//Whether code it was made from changed, so that none of it may run again.
	public bool Dropped { get; private set; }

	//The most instructions in a block, and how many are enough to end one at a branch that may not be taken.
	internal int Longest = 32;
	internal int Enough = 8;

	//The block it wrote last: how many instructions, and how many cycles.
	internal int Instructions => _steps.Count;
	internal int Cycles { get; private set; }

	//How many times the interpreter has run an instruction for it.
	internal long Handed;

	public Reach* Reaches => _reaches;

	//A translator for a core, or null where the computer gives no memory to run code from.
	public static Translator For(Cpu cpu, State* state)
	{
		Fixed memory = Fixed.Runnable(PageSize * (nuint)sizeof(Reach) + MostPages * (nuint)EntriesSize + SitesSize + CodeSize);
		return memory == null ? null : new Translator(cpu, state, memory);
	}

	private Translator(Cpu cpu, State* state, Fixed memory)
	{
		_cpu = cpu;
		_state = state;
		_memory = memory;
		_reaches = (Reach*)memory.Address;
		_entries = memory.Address + PageSize * sizeof(Reach);
		_sites = _entries + MostPages * EntriesSize;
		_code = _sites + SitesSize;
		state->Reaches = _reaches;

		_a = new Assembler(_code);
		_enter = _a.Here;
		_a.MoveWide(X.Ax, X.Si);
		_a.LoadWide(X.Si, CyclesPlace);
		_a.LoadWide(X.R8, LimitPlace);
		_a.LoadWide(X.R9, ReachesPlace);
		_a.Jump(X.Ax);
		_exit = _a.Here;
		_a.StoreWide(CyclesPlace, X.Si);
		_a.MoveWide(X.Ax, (nint)Untranslated);
		_a.Return();
		_full = _a.Here;
		_a.StoreWide(CyclesPlace, X.Si);
		_a.MoveWide(X.Ax, (nint)Full);
		_a.Return();
		_leave = _a.Here;
		_a.StoreWide(CyclesPlace, X.Si);
		_a.Return();
		_firstCode = _a.Here;
		_nextSite = _sites;
	}

	//Runs code from a place until it hands back a Site, comes to code that is not translated, or is Full. It calls nothing and is done within the core's turn, so the garbage collector need not know.
	public Site* Run(byte* from) => ((delegate* unmanaged[Cdecl, SuppressGCTransition]<State*, byte*, Site*>)_enter)(_state, from);

	//The code for a program's address, written now if it has not been, or null where the interpreter has to go.
	public byte* Find(uint pc)
	{
		if (Dropped)
			Clear();
		nint* entries = _reaches[pc >> 16].Entries;
		if (entries != null)
		{
			byte* found = (byte*)entries[(pc & PageSize - 1) >> 1];
			if (found != _exit)
				return found;
		}
		return Translate(pc);
	}

	//Has all of it written again, once what runs now is done.
	public void Drop() => Dropped = true;

	//Some of 64 KB that the program runs from was written.
	public void Changed(uint page, uint from, uint to)
	{
		if (!_pages.TryGetValue(page >> 16, out Page written))
			return;
		for (uint half = from >> 1; half <= to - 1 >> 1; half++)
			if (written.Covered[half])
				Dropped = true;
	}

	private void Clear()
	{
		Dropped = false;
		foreach (Page page in _pages.Values)
		{
			new Span<nint>(page.Entries, PageSize / 2).Fill((nint)_exit);
			Array.Clear(page.Covered);
		}
		_a.Here = _firstCode;
		_nextSite = _sites;
	}

	private Page PageOf(uint pc)
	{
		if (_pages.TryGetValue(pc >> 16, out Page page))
			return page;
		if (_pages.Count == MostPages || !_cpu.Bus.Runs(pc))
			return null;
		page = new Page { Entries = (nint*)(_entries + _pages.Count * EntriesSize) };
		new Span<nint>(page.Entries, PageSize / 2).Fill((nint)_exit);
		_reaches[pc >> 16].Entries = page.Entries;
		_pages[pc >> 16] = page;
		return page;
	}

	//One instruction of the block being written.
	private struct Step
	{
		public Insn Insn;
		public Form Form;
		public uint At;

		//The IT state it is in, or 0 outside an IT block, and the one after it.
		public byte ItAt;
		public byte It;

		//The cycles it takes on top of its one.
		public int More;

		//Which flags are looked at after it.
		public Flags Live;

		public readonly bool Conditional => ItAt != 0 && ItAt >> 4 < 14;
		public readonly uint Next => At + Insn.Size;
	}

	[Flags]
	private enum Flags
	{
		None = 0,
		N = 1,
		Z = 2,
		C = 4,
		V = 8,
		All = 15
	}

	private readonly List<Step> _steps = [];

	private byte* Translate(uint pc)
	{
		if (_nextSite > _sites + SitesSize - 256 * sizeof(Site) || _a.Here > _code + CodeSize - MostCode)
			Clear();
		Page page = PageOf(pc);
		if (page == null || !Gather(pc))
			return null;
		foreach (Step step in _steps)
			for (uint at = step.At; at < step.Next; at += 2)
				page.Covered[(at & PageSize - 1) >> 1] = true;
		byte* code = _a.Here;
		Write();
		page.Entries[(pc & PageSize - 1) >> 1] = (nint)code;
		return code;
	}

	//Decodes the block that begins at an address: up to where the program must go elsewhere, or enough of it. An IT block is in it whole or not at all.
	private bool Gather(uint pc)
	{
		_steps.Clear();
		uint page = pc >> 16;
		byte it = 0;
		int whole = 0;
		while (_steps.Count < Longest || it != 0)
		{
			if (pc + 2 >> 16 != page || !_cpu.Bus.CanFetch(pc) || !_cpu.Bus.CanFetch(pc + 2))
				break;
			Step step = new() { At = pc, ItAt = it, Insn = _cpu.Decoded(pc, it != 0) };
			step.Form = Cpu.FormOf(ref step.Insn);
			step.More = step.Form.Does switch
			{
				Does.LoadMany or Does.StoreMany => BitOperations.PopCount(step.Insn.Imm) * 4 >> 3,
				Does.FloatLoadMany or Does.FloatStoreMany => (int)step.Insn.Imm >> 1,
				_ => 0
			};
			if (step.Form.Does == Does.IfThen)
			{
				if (it != 0)
					break;
				it = (byte)step.Insn.Imm;
			}
			else if (it != 0)
				it = (byte)((it & 7) == 0 ? 0 : it & 0xE0 | it << 1 & 0x1F);
			step.It = it;
			_steps.Add(step);
			pc += step.Insn.Size;
			if (it == 0)
				whole = _steps.Count;
			if (!step.Conditional && Ends(step) || it == 0 && _steps.Count >= Enough && step.Form.Does is Does.BranchIf or Does.CompareBranch)
				break;
		}
		//An IT block that ends early, by a jump out of it that is always taken, is whole too.
		if (it != 0 && _steps.Count > 0 && !_steps[^1].Conditional && Ends(_steps[^1]))
			whole = _steps.Count;
		_steps.RemoveRange(whole, _steps.Count - whole);
		if (_steps.Count == 0)
			return false;

		Flags live = Flags.All;
		Span<Step> steps = CollectionsMarshal.AsSpan(_steps);
		for (int i = steps.Length - 1; i >= 0; i--)
		{
			steps[i].Live = live;
			(Flags reads, Flags writes) = Uses(steps[i]);
			if (!steps[i].Conditional)
				live &= ~writes;
			live |= reads;
		}
		return true;
	}

	//Whether nothing after an instruction runs.
	private static bool Ends(in Step step) => step.Form.Does switch
	{
		Does.Branch or Does.BranchLink or Does.BranchExchange or Does.BranchLinkExchange or Does.TableBranch or Does.LoadPc => true,
		Does.LoadMany => (step.Insn.Imm & 1 << 15) != 0,
		Does.AddHigh or Does.MoveHigh => step.Insn.Rd == 15,
		Does.Other => step.Insn.Jump == Jump.Always,
		_ => false
	};

	//The flags an instruction needs to be right in memory, and those it sets whatever they were. One that may go the interpreter's way, or elsewhere, needs them all.
	private static (Flags Reads, Flags Writes) Uses(in Step step)
	{
		ref readonly Insn i = ref step.Insn;
		Flags condition = step.Conditional ? Read(step.ItAt >> 4) : Flags.None;
		switch (step.Form.Does)
		{
			case Does.And or Does.Bic or Does.Orr or Does.Orn or Does.Eor or Does.Mov or Does.Mvn or Does.TestAnd or Does.TestEor:
				if (step.Form.From == From.ByRegister && step.Form.Flags)
					return (Flags.All, Flags.None);
				if (step.Form.From == From.Shifted && i.Shift == Shift.Rrx)
					condition |= Flags.C;
				if (!step.Form.Flags)
					return (condition, Flags.None);
				bool carries = step.Form.From == From.Shifted || step.Form.From == From.Immediate && i.Aux != 0;
				return (condition, Flags.N | Flags.Z | (carries ? Flags.C : Flags.None));
			case Does.Adc or Does.Sbc:
				return (condition | Flags.C, step.Form.Flags ? Flags.All : Flags.None);
			case Does.Add or Does.Sub or Does.Rsb or Does.CompareSub or Does.CompareAdd:
				if (step.Form.From == From.Shifted && i.Shift == Shift.Rrx)
					condition |= Flags.C;
				return (condition, step.Form.Flags ? Flags.All : Flags.None);
			case Does.MultiplyFlags:
				return (condition, Flags.N | Flags.Z);
			case Does.Constant or Does.MoveTop or Does.Nothing or Does.IfThen or Does.Extend or Does.Reverse or Does.CountZeros or Does.ExtractSigned or Does.Extract or Does.Insert:
			case Does.Multiply or Does.MultiplyAdd or Does.MultiplySubtract or Does.MultiplyLong or Does.MultiplyLongSigned or Does.MultiplyAddLong or Does.MultiplyAddLongSigned or Does.MultiplyAddAddLong:
				return (condition, Flags.None);
			default:
				return (Flags.All, Flags.None);
		}
	}

	private static Flags Read(int condition) => (condition >> 1) switch
	{
		0 => Flags.Z,
		1 => Flags.C,
		2 => Flags.N,
		3 => Flags.V,
		4 => Flags.C | Flags.Z,
		5 => Flags.N | Flags.V,
		6 => Flags.N | Flags.V | Flags.Z,
		_ => Flags.None
	};
}
