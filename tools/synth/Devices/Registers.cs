using System;
using System.Collections.Generic;

namespace Synth;

//A device that only remembers what is written to it, from the values it starts with: for blocks that configure something Synth has no use for.
public class Registers(Machine machine, string name, uint address, uint size = 0x400, Dictionary<uint, uint> starts = null, uint[] fixes = null) : Device(machine, name, address, size)
{
	protected readonly uint[] Values = new uint[size / 4];

	public override void Reset()
	{
		Array.Clear(Values);
		if (starts != null)
			foreach ((uint offset, uint value) in starts)
				Values[offset / 4] = value;
	}

	public override uint Read(uint offset) => Values[offset / 4];

	public override void Write(uint offset, uint value)
	{
		if (fixes == null || Array.IndexOf(fixes, offset) < 0)
			Values[offset / 4] = value;
	}
}
