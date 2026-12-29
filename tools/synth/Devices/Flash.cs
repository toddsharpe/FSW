using System;

namespace Synth;

//The flash interface: its wait states, which have to suit how fast it is read, and each bank's erasing and programming. A flash word is 32 bytes, programmed whole and once between erases, a sector 128 KB.
public sealed class Flash(Machine machine, uint address) : Registers(machine, "Flash", address, starts: new() { [0x00] = 0x37, [0x100] = 0x37, [0x0C] = 0x31, [0x10C] = 0x31, [0x18] = 1, [0x118] = 1 })
{
	private const uint Keyr = 0x04;
	private const uint Cr = 0x0C;
	private const uint Sr = 0x10;
	private const uint Ccr = 0x14;

	private const uint Locked = 1;
	private const uint Programs = 1 << 1;
	private const uint ErasesSector = 1 << 2;
	private const uint ErasesBank = 1 << 3;
	private const uint Starts = 1 << 7;

	private const uint Busy = 1;
	private const uint Waits = 1 << 1;
	private const uint Queued = 1 << 2;
	private const uint Done = 1 << 16;
	private const uint SequenceError = 1 << 18;
	private const uint StrobeError = 1 << 19;
	private const uint DoubleError = 1 << 26;

	private const uint Word = 32;
	private const uint Sector = 128 << 10;
	private const uint BankSize = 1 << 20;

	//What the datasheet gives as typical, with 64 bits programmed at a time.
	private const long ProgramTime = 100 * Time.Microsecond;
	private const long EraseTime = Time.Second;

	//The fastest bus clock, in MHz, each number of wait states can keep up with at voltage scales 3, 2, and 1 or 0: RM0399 table 17.
	private static readonly int[][] Limits = [[45, 90, 135, 180, 225], [55, 110, 165, 225, 225], [70, 140, 210, 225, 240]];

	//A bank: how far into its two unlocking keys it is, the word being gathered, and until when it is busy.
	private struct Bank
	{
		public int Keys;
		public uint WordAt, Filled;
		public byte[] Held;
		public long BusyUntil;
	}

	private readonly Bank[] _banks = new Bank[2];

	public int WaitStates => (int)(Values[0] & 15);

	public override void Reset()
	{
		base.Reset();
		for (int i = 0; i < 2; i++)
			_banks[i] = new Bank { Held = new byte[Word] };
	}

	//Says so when the flash is read faster than its wait states allow.
	public void Check(long frequency, int scale)
	{
		int[] limits = Limits[scale == 3 ? 0 : scale == 2 ? 1 : 2];
		if (WaitStates < limits.Length && frequency > limits[WaitStates] * 1_000_000L)
			Violate($"the flash is read at {frequency / 1_000_000} MHz with {WaitStates} wait states, which reach {limits[WaitStates]} MHz at voltage scale {scale}");
	}

	public override uint Read(uint offset)
	{
		uint value = base.Read(offset);
		if ((offset & 0xFF) != Sr)
			return value;
		ref Bank bank = ref _banks[offset >> 8 & 1];
		return value | (Machine.Now < bank.BusyUntil ? Busy | Queued : 0) | (bank.Filled != 0 ? Waits : 0);
	}

	public override void Write(uint offset, uint value)
	{
		int number = (int)(offset >> 8 & 1);
		ref Bank bank = ref _banks[number];
		uint start = offset & 0x100;
		ref uint control = ref Values[(start + Cr) / 4];
		switch (offset & 0xFF)
		{
			case 0x00:
				//One register, whichever bank's copy of it is written.
				Values[0] = Values[0x100 / 4] = value & 0x3F;
				return;
			case Keyr:
				uint wanted = bank.Keys == 0 ? 0x45670123 : 0xCDEF89AB;
				if ((control & Locked) == 0 || bank.Keys < 0 || value != wanted)
				{
					//A wrong key locks the bank until the chip is reset.
					bank.Keys = -1;
					Violate($"flash bank {number + 1} is unlocked by a wrong key, 0x{value:x8}, which locks it until a reset");
					return;
				}
				if (++bank.Keys == 2)
				{
					control &= ~Locked;
					bank.Keys = 0;
				}
				return;
			case Cr:
				if ((control & Locked) != 0)
				{
					Violate($"flash bank {number + 1}'s CR is written while it is locked");
					return;
				}
				if (Machine.Now < bank.BusyUntil && ((control ^ value) & ~Locked) != 0)
					Violate($"flash bank {number + 1}'s CR is written while the bank is busy");
				control = value & ~Starts;
				if ((value & Starts) != 0)
					Erase(number, ref bank, value);
				return;
			case Sr:
				return;
			case Ccr:
				Values[(start + Sr) / 4] &= ~(value & 0x07EF0000);
				return;
			case 0x08 or 0x18 or 0x1C or 0x20:
				throw new NotModeled($"writes {NameOf(offset)}, for the option bytes");
			default:
				base.Write(offset, value);
				return;
		}
	}

	private void Erase(int number, ref Bank bank, uint value)
	{
		uint from = (uint)number * BankSize, size;
		if ((value & ErasesBank) != 0)
			size = BankSize;
		else if ((value & ErasesSector) != 0)
		{
			from += (value >> 8 & 7) * Sector;
			size = Sector;
		}
		else
			return;
		Memory memory = Machine.Memories["flash"];
		Occupy(number, ref bank, EraseTime, from);
		Array.Fill(memory.Data, (byte)0xFF, (int)from, (int)size);
		memory.Broken.RemoveWhere(word => word >= from && word < from + size);
		Machine.Forget(memory, from, size);
		Finish(number, bank.BusyUntil);
	}

	//Takes a write to the flash's own addresses: once a whole word has come, it is programmed.
	public void Program(uint at, uint value, uint size)
	{
		int number = (int)(at / BankSize);
		ref Bank bank = ref _banks[number];
		uint start = (uint)number * 0x100;
		uint control = Values[(start + Cr) / 4];
		if ((control & Locked) != 0 || (control & Programs) == 0)
		{
			Values[(start + Sr) / 4] |= SequenceError;
			Violate($"flash at 0x{0x08000000 + at:x8} is written with its bank {((control & Locked) != 0 ? "locked" : "not set to program")}, which does nothing");
			return;
		}
		uint word = at & ~(Word - 1);
		if (bank.Filled != 0 && bank.WordAt != word)
		{
			Values[(start + Sr) / 4] |= StrobeError;
			Violate($"flash at 0x{0x08000000 + at:x8} is written before the word at 0x{0x08000000 + bank.WordAt:x8} was whole");
			return;
		}
		bank.WordAt = word;
		for (uint i = 0; i < size; i++)
		{
			bank.Held[at - word + i] = (byte)(value >> (int)(8 * i));
			bank.Filled |= 1u << (int)(at - word + i);
		}
		if (bank.Filled != uint.MaxValue)
			return;
		bank.Filled = 0;
		Memory memory = Machine.Memories["flash"];
		bool erased = memory.Data.AsSpan((int)word, (int)Word).IndexOfAnyExcept((byte)0xFF) < 0;
		for (int i = 0; i < Word; i++)
			memory.Data[word + i] &= bank.Held[i];
		if (!erased)
		{
			Violate($"the flash word at 0x{0x08000000 + word:x8} is programmed twice without an erase, which breaks its check bits");
			Break(word);
		}
		Occupy(number, ref bank, ProgramTime, word);
		Machine.Forget(memory, word, Word);
		Finish(number, bank.BusyUntil);
	}

	//A core that runs from the bank waits for it, as the bank cannot be read while it works.
	private void Occupy(int number, ref Bank bank, long time, uint at)
	{
		bank.BusyUntil = Math.Max(Machine.Now, bank.BusyUntil) + time;
		if (Machine.Running is { } core && core.Cpu.At - 0x08000000u - (uint)number * BankSize < BankSize)
			Machine.Stall(bank.BusyUntil);
	}

	private void Finish(int number, long until) => Machine.Schedule(until, () => Values[((uint)number * 0x100 + Sr) / 4] |= Done);

	//Has a word's check bits disagree with it, as power lost while it was programmed leaves it.
	public void Break(uint offset)
	{
		Memory memory = Machine.Memories["flash"];
		memory.Broken.Add(offset & ~(Word - 1));
		if (memory.Watched)
			return;
		memory.Watched = true;
		foreach (Core core in Machine.Cores)
			core.Cpu.Bus.Watch(memory);
		Machine.Shared.Watch(memory);
	}

	internal void Broken(uint offset) => Values[(offset / BankSize * 0x100 + Sr) / 4] |= DoubleError;
}
