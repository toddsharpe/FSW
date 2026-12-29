using System;
using System.Collections.Generic;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Synth;

//A block of memory: the cores that can reach it each see it through their own bus.
public sealed class Memory(string name, uint size, bool flash = false)
{
	public string Name => name;
	public byte[] Data { get; } = Blank(size, flash);
	public bool Flash => flash;

	//Flash words of 32 bytes, by their offsets, whose check bits do not agree with them: a read of one is a bus error.
	public HashSet<uint> Broken { get; } = [];

	//Whether the memory's windows send every read the slow way, to look for a broken word.
	internal bool Watched;

	//It stays where it is, for a Translator's code to reach.
	private static byte[] Blank(uint size, bool flash)
	{
		byte[] data = GC.AllocateArray<byte>((int)size, pinned: true);
		if (flash)
			Array.Fill(data, (byte)0xFF);
		return data;
	}

	//The buses that decoded code from it, which a write has to tell.
	internal Bus[] Runners = [];
}

//What one core reaches at each address, 64 KB at a time.
public sealed unsafe class Bus
{
	private sealed class Window
	{
		public uint Base;
		public uint At;
		public byte[] Data = [];
		public uint Bytes, Halves, Words;
		public uint WriteBytes, WriteHalves, WriteWords;
		public Memory Memory;
		public Device[] Devices;
		public Insn[] Code;
	}

	private static readonly Window Nowhere = new();

	private readonly Machine _machine;
	private readonly Window[] _map = new Window[65536];
	private readonly Dictionary<Memory, List<Window>> _windows = [];
	private uint _claim;
	private uint _claimed;
	private uint _claimSize;

	public Cpu Cpu { get; internal set; }

	//The same map for the core's Translator, or null when it has none.
	private Reach* Reaches => Cpu == null || Cpu.Translator == null ? null : Cpu.Translator.Reaches;

	public Bus(Machine machine)
	{
		_machine = machine;
		Array.Fill(_map, Nowhere);
	}

	public void Map(Memory memory, uint address)
	{
		uint size = (uint)memory.Data.Length;
		if (!_windows.TryGetValue(memory, out List<Window> windows))
			_windows[memory] = windows = [];
		for (uint at = 0; at < size; at += 0x10000)
			windows.Add(_map[address + at >> 16] = new Window
			{
				Base = address,
				At = address + at,
				Data = memory.Data,
				Bytes = size,
				Halves = size - 1,
				Words = size - 3,
				WriteBytes = memory.Flash ? 0 : size,
				WriteHalves = memory.Flash ? 0 : size - 1,
				WriteWords = memory.Flash ? 0 : size - 3,
				Memory = memory
			});
		foreach (Window window in windows)
			Tell(window);
	}

	private void Tell(Window window)
	{
		if (Reaches == null)
			return;
		ref Reach reach = ref Reaches[window.At >> 16];
		reach.Data = (byte*)Unsafe.AsPointer(ref MemoryMarshal.GetArrayDataReference(window.Data));
		reach.Base = window.Base;
		reach.Reads = window.Words;
		reach.Writes = window.WriteWords;
	}

	public void Map(Device device)
	{
		for (uint at = device.Address; at < device.Address + device.Size; at += 0x400)
		{
			ref Window window = ref _map[at >> 16];
			if (window == Nowhere)
				window = new Window { Devices = new Device[64] };
			window.Devices[at >> 10 & 63] = device;
		}
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	private static ref byte At(Window window, uint offset) => ref Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(window.Data), offset);

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public uint Read32(uint address)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		return offset < window.Words ? Unsafe.ReadUnaligned<uint>(ref At(window, offset)) : ReadSlow(address, 4);
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public ushort Read16(uint address)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		return offset < window.Halves ? Unsafe.ReadUnaligned<ushort>(ref At(window, offset)) : (ushort)ReadSlow(address, 2);
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public byte Read8(uint address)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		return offset < window.Bytes ? At(window, offset) : (byte)ReadSlow(address, 1);
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public void Write32(uint address, uint value)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		if (offset < window.WriteWords)
			Unsafe.WriteUnaligned(ref At(window, offset), value);
		else
			WriteSlow(address, value, 4);
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public void Write16(uint address, ushort value)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		if (offset < window.WriteHalves)
			Unsafe.WriteUnaligned(ref At(window, offset), value);
		else
			WriteSlow(address, value, 2);
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	public void Write8(uint address, byte value)
	{
		Window window = Unsafe.Add(ref MemoryMarshal.GetArrayDataReference(_map), address >> 16);
		uint offset = address - window.Base;
		if (offset < window.WriteBytes)
			At(window, offset) = value;
		else
			WriteSlow(address, value, 1);
	}

	[MethodImpl(MethodImplOptions.NoInlining)]
	private uint ReadSlow(uint address, uint size)
	{
		if (address >= 0xE0000000 && Cpu != null)
			return Cpu.System.Read(address, size);
		Window window = _map[address >> 16];
		if (window.Devices != null)
		{
			Aligned(address, size);
			return _machine.ReadDevice(Cpu, window.Devices[address >> 10 & 63], address, size);
		}
		uint value = 0;
		for (uint i = 0; i < size; i++)
		{
			//Each byte by itself, as a read may go across the end of a block and into the next.
			window = _map[address + i >> 16];
			uint offset = address + i - window.Base;
			if (window.Memory == null || offset >= window.Data.Length)
				return Refuse(address);
			if (window.Memory.Watched && window.Memory.Broken.Contains(offset & ~31u))
			{
				_machine.Chip.Broken(_machine, window.Memory, offset);
				return Refuse(address);
			}
			value |= (uint)window.Data[offset] << (int)(8 * i);
		}
		return value;
	}

	//A bus error on a read, which a core that masks its faults and ignores data ones carries on from.
	private uint Refuse(uint address)
	{
		if (Cpu == null || !Cpu.System.IgnoresBusFaults || Cpu.Faultmask == 0)
			throw new CpuFault(FaultKind.Bus, address);
		Cpu.System.Ignored(address);
		return 0;
	}

	//Has every read of a flash go the slow way, once a word in it is broken.
	internal void Watch(Memory memory)
	{
		if (_windows.TryGetValue(memory, out List<Window> windows))
			foreach (Window window in windows)
			{
				window.Bytes = window.Halves = window.Words = 0;
				Tell(window);
			}
	}

	[MethodImpl(MethodImplOptions.NoInlining)]
	private void WriteSlow(uint address, uint value, uint size)
	{
		if (address >= 0xE0000000 && Cpu != null)
		{
			Cpu.System.Write(address, value, size);
			return;
		}
		Window window = _map[address >> 16];
		if (window.Devices != null)
		{
			Aligned(address, size);
			_machine.WriteDevice(Cpu, window.Devices[address >> 10 & 63], address, value, size);
			return;
		}
		uint offset = address - window.Base;
		if (window.Memory == null || offset >= window.Data.Length)
			throw new CpuFault(FaultKind.Bus, address);
		if (window.Memory.Flash)
		{
			Aligned(address, size);
			_machine.Chip.WriteFlash(_machine, window.Memory, offset, value, size);
			return;
		}
		if (size > 1 && offset + size > window.Data.Length)
		{
			for (uint i = 0; i < size; i++)
				Write8(address + i, (byte)(value >> (int)(8 * i)));
			return;
		}
		for (uint i = 0; i < size; i++)
			window.Data[offset + i] = (byte)(value >> (int)(8 * i));
		Changed(window.Memory, offset, size);
	}

	private static void Aligned(uint address, uint size)
	{
		if ((address & size - 1) != 0)
			throw new CpuFault(FaultKind.Unaligned, address);
	}

	//Memory that code runs from was written: every core that runs from it decodes what changed again.
	internal static void Changed(Memory memory, uint offset, uint size)
	{
		foreach (Bus bus in memory.Runners)
			foreach (Window window in bus._windows[memory])
			{
				if (window.Code == null)
					continue;
				//An instruction may have begun in the halfword before. It is only marked, as it may be the one that runs now, and not done.
				long from = window.Base + (long)offset - window.At, to = from + size;
				for (long at = Math.Max(from - 2 & ~1L, 0); at < Math.Min(to, 0x10000); at += 2)
					window.Code[at >> 1].Run = null;
				if (from < 0x10000 && to > 0)
					bus.Cpu.Translator?.Changed(window.At, (uint)Math.Max(from, 0), (uint)Math.Min(to, 0x10000));
			}
	}

	//Forgets every decoded instruction, as after the MPU changed what may run.
	public void DropAll()
	{
		foreach (List<Window> windows in _windows.Values)
			foreach (Window window in windows)
				window.Code = null;
		Cpu.Forget();
	}

	public ushort Fetch(uint address)
	{
		if (!CanFetch(address))
			throw new CpuFault(FaultKind.Execute, address);
		Window window = _map[address >> 16];
		return Unsafe.ReadUnaligned<ushort>(ref At(window, address - window.Base));
	}

	internal bool CanFetch(uint address)
	{
		Window window = _map[address >> 16];
		return address - window.Base + 1 < window.Data.Length && !Cpu.System.ExecuteNever(address);
	}

	//Whether there is memory at an address, for code to run from.
	internal bool Runs(uint address) => _map[address >> 16].Memory != null;

	//The decoded instructions of a 64 KB page. Writes to memory that code runs from go the slow way from then on, to be noticed.
	internal Insn[] Code(uint page)
	{
		Window window = _map[page >> 16];
		if (window.Memory == null)
			throw new CpuFault(FaultKind.Execute, page);
		if (window.Code == null)
		{
			window.Code = new Insn[32768];
			if (Array.IndexOf(window.Memory.Runners, this) < 0)
				window.Memory.Runners = [.. window.Memory.Runners, this];
			if (!window.Memory.Flash)
				_machine.Slow(window.Memory);
		}
		return window.Code;
	}

	internal void Slow(Memory memory)
	{
		if (_windows.TryGetValue(memory, out List<Window> windows))
			foreach (Window window in windows)
			{
				window.WriteBytes = window.WriteHalves = window.WriteWords = 0;
				Tell(window);
			}
	}

	//The exclusive monitor. A claim is found lost by the value there having changed.
	internal void Claim(uint address, uint value, uint size)
	{
		_claim = address;
		_claimed = value;
		_claimSize = size;
	}

	internal bool Claimed(uint address, uint size)
	{
		bool held = _claimSize == size && _claim == address && _claimed == (size == 4 ? Read32(address) : size == 2 ? Read16(address) : Read8(address));
		_claimSize = 0;
		return held;
	}

	internal void Unclaim() => _claimSize = 0;

	//The block of memory at an address, for a DMA that reaches it, and how far into it the address is.
	public Memory Find(uint address, out uint offset)
	{
		Window window = _map[address >> 16];
		offset = address - window.Base;
		return offset < window.Data.Length ? window.Memory : null;
	}
}
