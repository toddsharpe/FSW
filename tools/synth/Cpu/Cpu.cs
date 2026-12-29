using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Synth;

public enum CoreKind
{
	CortexM4,
	CortexM7
}

//One Cortex-M core: its registers, and the loop that runs instructions from the bus. An instruction is one cycle, and a device's register DeviceCycles more. Where this computer is one a Translator writes code for, that code runs in the loop's place, and does the same.
public sealed unsafe partial class Cpu
{
	private const uint PageSize = 65536;

	public readonly string Name;
	public readonly CoreKind Kind;
	public readonly Bus Bus;
	public readonly SystemControl System;

	private readonly Fixed _memory = Fixed.Zeroed((nuint)sizeof(State));
	private readonly State* _state;
	private Translator _translator;

	public Span<uint> R => new(_state->R, 16);
	public Span<uint> S => new(_state->S, 32);
	public ref bool N => ref _state->N;
	public ref bool Z => ref _state->Z;
	public ref bool C => ref _state->C;
	public ref bool V => ref _state->V;
	public ref bool Q => ref _state->Q;
	public uint Ge;
	public ref uint Fpscr => ref _state->Fpscr;
	public ref byte It => ref _state->It;
	public uint Exception;
	public uint Primask, Basepri, Faultmask;
	private uint _control;

	public uint Control
	{
		get => _control;
		set
		{
			_control = value;
			_state->Floats = false;
		}
	}

	//The next FPU instruction finds out whether it may go ahead.
	internal void FloatsChanged() => _state->Floats = false;

	public ref long Cycles => ref _state->Cycles;

	//The cycles that went by while it slept through a wait, which it did not run.
	public long Slept;

	//The cycles of its clock so far.
	public long Clock => Cycles + Slept;

	public ref long Limit => ref _state->Limit;

	//Where the instruction running now is.
	public ref uint At => ref _state->At;

	//The two addresses a wait begins at and what to do there: see Waits.
	public Waits Waits;

	public event Action<Cpu, CpuFault> Faulted;

	//The program asked for the chip to be reset, by SYSRESETREQ.
	public event Action<Cpu> ResetAsked;

	internal void AskReset() => ResetAsked?.Invoke(this);

	private uint _pageAt = 1;

	//The IT state the instruction running now is in, or 0 outside an IT block.
	private byte _itAt;
	private uint _otherStack;

	public Cpu(string name, CoreKind kind, Bus bus)
	{
		Name = name;
		Kind = kind;
		Bus = bus;
		_state = (State*)_memory.Address;
		System = new SystemControl(this);
		bus.Cpu = this;
		if (Translator.Works)
			_translator = Translator.For(this, _state);
	}

	//The code written from its program's, or null where the program is interpreted.
	internal Translator Translator => _translator;

	//Has its program interpreted from here on, and not translated.
	public void Interpret() => _translator = null;

	public bool Doubles => Kind == CoreKind.CortexM7;

	public uint Apsr
	{
		get => (N ? 1u << 31 : 0) | (Z ? 1u << 30 : 0) | (C ? 1u << 29 : 0) | (V ? 1u << 28 : 0) | (Q ? 1u << 27 : 0) | Ge << 16;
		set
		{
			Flags(value);
			Ge = value >> 16 & 0xF;
		}
	}

	//Starts from the vector table at an address: its first word is the stack, its second the code.
	public void Reset(uint vectors)
	{
		R.Clear();
		S.Clear();
		Apsr = 0;
		Fpscr = 0;
		It = _itAt = 0;
		Exception = 0;
		Primask = Basepri = Faultmask = Control = 0;
		_otherStack = 0;
		_pageAt = 1;
		System.Reset(vectors);
		R[13] = Bus.Read32(vectors) & ~3u;
		R[14] = 0xFFFFFFFF;
		uint entry = Bus.Read32(vectors + 4);
		R[15] = entry & ~1u;
		if ((entry & 1) == 0)
			throw new NotModeled($"{Name}: the vector table at 0x{vectors:x8} has no code: its reset vector is 0x{entry:x8}");
	}

	//Runs until the cycle count reaches a limit, which a device may pull in through Limit.
	public void Run(long until)
	{
		Limit = until;
		while (Cycles < Limit)
		{
			try
			{
				if (_translator != null)
					Native();
				else
					Loop();
			}
			catch (CpuFault fault)
			{
				Take(fault);
			}
		}
	}

	private void Loop(bool once = false)
	{
		uint pageAt = 1;
		ref Insn first = ref Unsafe.NullRef<Insn>();
		ref uint r15 = ref R[15];
		while (Cycles < Limit)
		{
			uint pc = r15;
			uint page = pc & ~(PageSize - 1);
			//Another page, or the same one forgotten, which 1 never is.
			if (page != pageAt || _pageAt != pageAt)
			{
				first = ref MemoryMarshal.GetArrayDataReference(Bus.Code(page));
				pageAt = _pageAt = page;
			}
			ref Insn insn = ref Unsafe.Add(ref first, pc - page >> 1);
			At = pc;
			if (insn.Run == null)
				Decode(pc, ref insn, It != 0);
			Cycles++;
			if (It != 0 || insn.InIt)
				Conditional(pc, ref insn);
			else
			{
				r15 = pc + insn.Size;
				insn.Run(this, ref insn);
			}
			if (once)
				return;
		}
	}

	//Runs the code a Translator writes, and by the interpreter what it hands back and what does not fit before the limit.
	private void Native()
	{
		Translator code = _translator;
		while (Cycles < Limit)
		{
			byte* from = It == 0 ? code.Find(R[15]) : null;
			if (from == null)
			{
				Loop(once: true);
				continue;
			}
			Site* site = code.Run(from);
			while (site > Translator.Full)
			{
				code.Handed++;
				uint next = site->At + site->Insn.Size;
				At = site->At;
				R[15] = next;
				Cycles -= site->Before;
				_itAt = site->ItAt;
				It = site->It;
				site->Insn.Run(this, ref site->Insn);
				_itAt = 0;
				if (R[15] != next || code.Dropped || site->Floats && !_state->Floats)
					break;
				if (Cycles + site->After > Limit)
				{
					site = Translator.Full;
					break;
				}
				It = 0;
				Cycles += site->After;
				site = code.Run(site->Continue);
			}
			if (site == Translator.Full)
				Loop();
		}
		GC.KeepAlive(this);
	}

	//An instruction for the Translator, decoded as the interpreter would when it came to it.
	internal Insn Decoded(uint pc, bool inIt)
	{
		ref Insn insn = ref Bus.Code(pc & ~(PageSize - 1))[(pc & (PageSize - 1)) >> 1];
		if (insn.Run == null || insn.InIt != inIt)
			Decode(pc, ref insn, inIt);
		return insn;
	}

	//Runs an instruction in an IT block, when the block's condition for it holds.
	private void Conditional(uint pc, ref Insn insn)
	{
		if (insn.InIt != (It != 0))
			Decode(pc, ref insn, It != 0);
		R[15] = pc + insn.Size;
		if (It != 0)
		{
			byte it = It;
			It = (byte)((it & 7) == 0 ? 0 : it & 0xE0 | it << 1 & 0x1F);
			if (!Passed((uint)it >> 4))
				return;
			_itAt = it;
		}
		insn.Run(this, ref insn);
		_itAt = 0;
	}

	//Forgets what was decoded, after memory with code in it was written.
	public void Forget()
	{
		_pageAt = 1;
		_translator?.Drop();
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public bool Passed(uint condition)
	{
		bool passed = (condition >> 1) switch
		{
			0 => Z,
			1 => C,
			2 => N,
			3 => V,
			4 => C && !Z,
			5 => N == V,
			6 => !Z && N == V,
			_ => true
		};
		return (condition & 1) != 0 && condition != 15 ? !passed : passed;
	}

	private void Flags(uint value)
	{
		N = (value & 1u << 31) != 0;
		Z = (value & 1u << 30) != 0;
		C = (value & 1u << 29) != 0;
		V = (value & 1u << 28) != 0;
		Q = (value & 1u << 27) != 0;
	}

	//Goes to an address from a register or the stack, whose lowest bit is the Thumb bit.
	private void Interwork(uint target)
	{
		if (target >= 0xFFFFFFE0 && Exception != 0)
			throw new NotModeled($"{Name}: a return from exception {Exception}");
		R[15] = target & ~1u;
		if ((target & 1) == 0)
			throw new CpuFault(FaultKind.State, target);
	}

	//Takes a fault: its registers go on the stack and its handler runs, or HardFault's when its own is not enabled.
	private void Take(CpuFault fault)
	{
		int number = System.Record(fault, Exception != 0);
		Faulted?.Invoke(this, fault);
		if (Exception != 0)
			throw new NotModeled($"{Name}: locked up, by {fault.Message} at 0x{At:x8} in the handler of exception {Exception}");

		uint psr = Apsr | 1u << 24;
		if (fault.Kind == FaultKind.Execute)
			At = R[15];
		else
			psr |= (uint)(_itAt & 3) << 25 | (uint)(_itAt >> 2) << 10;
		_itAt = 0;
		uint back = fault.Kind == FaultKind.SupervisorCall ? R[15] : At;
		bool floats = (Control & 4) != 0;
		uint size = floats ? 0x68u : 0x20u;
		uint aligned = (R[13] - size) & ~7u;
		psr |= (R[13] - size & 4) << 7;
		uint[] frame = [R[0], R[1], R[2], R[3], R[12], R[14], back, psr];
		uint process = Control & 2;
		if (process != 0)
		{
			(_otherStack, R[13]) = (aligned, _otherStack);
			Control &= ~2u;
		}
		else
			R[13] = aligned;
		uint at = At;
		try
		{
			for (int i = 0; i < frame.Length; i++)
				Bus.Write32(aligned + (uint)i * 4, frame[i]);
			for (int i = 0; i < 16 && floats; i++)
				Bus.Write32(aligned + 0x20 + (uint)i * 4, S[i]);
			if (floats)
				Bus.Write32(aligned + 0x60, Fpscr);
		}
		catch (CpuFault)
		{
			throw new NotModeled($"{Name}: locked up, by {fault.Message} at 0x{at:x8} with its stack at 0x{aligned:x8}, where there is no memory for it");
		}
		if (floats)
			Control &= ~4u;
		R[14] = 0xFFFFFFE1 | (floats ? 0u : 16u) | (process != 0 ? 12u : 8u);
		It = 0;
		Exception = (uint)number;
		uint handler = Bus.Read32(System.Vectors + (uint)number * 4);
		R[15] = handler & ~1u;
	}

	//Special registers, by the number MRS and MSR give them.
	private uint Special(uint number) => number switch
	{
		0 or 1 or 2 or 3 => ((number & 4) == 0 ? Apsr : 0) | ((number & 1) != 0 ? Exception : 0),
		5 or 7 => Exception,
		6 => 0,
		8 => (Control & 2) != 0 ? _otherStack : R[13],
		9 => (Control & 2) != 0 ? R[13] : _otherStack,
		16 => Primask,
		17 or 18 => Basepri,
		19 => Faultmask,
		20 => Control,
		_ => throw new CpuFault(FaultKind.Undefined)
	};

	private void Special(uint number, uint mask, uint value)
	{
		switch (number)
		{
			case 0 or 1 or 2 or 3:
				if ((mask & 2) != 0)
					Flags(value);
				if ((mask & 1) != 0)
					Ge = value >> 16 & 0xF;
				break;
			case 5 or 6 or 7:
				break;
			case 8:
				if ((Control & 2) != 0) _otherStack = value & ~3u; else R[13] = value & ~3u;
				break;
			case 9:
				if ((Control & 2) != 0) R[13] = value & ~3u; else _otherStack = value & ~3u;
				break;
			case 16:
				Primask = value & 1;
				break;
			case 17:
				Basepri = value & 0xF0;
				break;
			case 18:
				if ((value & 0xF0) != 0 && (Basepri == 0 || (value & 0xF0) < Basepri))
					Basepri = value & 0xF0;
				break;
			case 19:
				Faultmask = value & 1;
				break;
			case 20:
				if (((value ^ Control) & 2) != 0 && Exception == 0)
				{
					(R[13], _otherStack) = (_otherStack, R[13]);
					Control ^= 2;
				}
				Control = Control & ~5u | value & 5;
				break;
			default:
				throw new CpuFault(FaultKind.Undefined);
		}
	}
}
