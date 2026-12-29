using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;

namespace Synth;

//A core a chip has: where its vector table is, the number it has on the bus, and how many cycles a device's register costs it.
public sealed record CoreSpec(string Name, CoreKind Kind, uint Vectors, uint BusMaster, int DeviceCycles);

//A block of memory a chip has, at each of its addresses. One that names a core is that core's own.
public sealed record MemorySpec(string Name, uint Size, uint[] Addresses, string Core = null, bool Flash = false);

//What a chip is made of. It holds nothing of a run: a machine is made from it.
public abstract class Chip
{
	private readonly SortedList<uint, (string Name, Dictionary<uint, string> Registers)> _names = [];

	public string Name { get; }
	public abstract IReadOnlyList<CoreSpec> Cores { get; }
	public abstract IReadOnlyList<MemorySpec> Memories { get; }

	//Every device, each made for a machine.
	public abstract IEnumerable<Device> Devices(Machine machine);

	//Starts what runs from power on.
	public abstract void Power(Machine machine);

	//Starts the core another one has been holding.
	public abstract void Release(Machine machine);

	//Notes why the chip was reset, where a program looks for it.
	public abstract void Resets(Machine machine, string cause);

	//A core or a DMA writes to the flash's own addresses, to program it.
	public abstract void WriteFlash(Machine machine, Memory memory, uint offset, uint value, uint size);

	//A word of flash was read whose check bits do not agree with it.
	public abstract void Broken(Machine machine, Memory memory, uint offset);

	protected Chip(string name)
	{
		Name = name;
		using StreamReader names = new(Assembly.GetExecutingAssembly().GetManifestResourceStream($"Synth.Chips.{name.ToLowerInvariant()}.regs") ?? throw new ArgumentException($"no register names for {name}"));
		while (names.ReadLine() is { } line)
		{
			string[] header = line.Split(' ');
			Dictionary<uint, string> registers = [];
			foreach (string register in names.ReadLine().Split(' ', StringSplitOptions.RemoveEmptyEntries))
			{
				int colon = register.IndexOf(':');
				registers[Convert.ToUInt32(register[..colon], 16)] = register[(colon + 1)..];
			}
			_names[Convert.ToUInt32(header[1], 16)] = (header[0], registers);
		}
	}

	//What an address is: a device's register, by the names the chip's SVD has, or the memory it is in.
	public string NameOf(uint address)
	{
		foreach (MemorySpec memory in Memories)
			foreach (uint at in memory.Addresses)
				if (address >= at && address - at < memory.Size)
					return memory.Name;
		int low = 0, high = _names.Count;
		while (low < high)
		{
			int middle = (low + high) / 2;
			if (_names.Keys[middle] <= address)
				low = middle + 1;
			else
				high = middle;
		}
		if (low == 0 || address - _names.Keys[low - 1] >= 0x1400)
			return "nothing the chip has";
		(string name, Dictionary<uint, string> registers) = _names.Values[low - 1];
		uint offset = address - _names.Keys[low - 1];
		return registers.TryGetValue(offset & ~3u, out string register) ? $"{name} {register}" : $"{name}+0x{offset:x}";
	}
}
