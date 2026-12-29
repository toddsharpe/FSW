namespace Synth;

//A peripheral: a block of registers, read and written a word at a time.
public abstract class Device(Machine machine, string name, uint address, uint size = 0x400)
{
	protected Machine Machine => machine;

	public string Name => name;
	public uint Address => address;
	public uint Size => size;

	//Where the RCC turns its clock on and holds it in reset: an enable register's offset and a bit in it. Zero for a device whose clock is always on.
	internal Rcc Rcc;
	internal uint Gate;
	internal uint GateBit;

	public bool Clocked => GateBit == 0 || Rcc.Enabled(Gate, GateBit);

	public abstract void Reset();

	public abstract uint Read(uint offset);

	public abstract void Write(uint offset, uint value);

	//A byte or a halfword read from a register, for the ones where how much is read matters.
	public virtual uint ReadPart(uint offset, int at, int size) => Read(offset) >> at * 8 & uint.MaxValue >> 32 - size * 8;

	//A byte or a halfword written into a register, which keeps the rest of it.
	public virtual void WritePart(uint offset, uint value, int at, int size)
	{
		uint mask = uint.MaxValue >> 32 - size * 8 << at * 8;
		Write(offset, Stored(offset) & ~mask | value << at * 8 & mask);
	}

	protected virtual uint Stored(uint offset) => Read(offset);

	protected void Violate(string text) => machine.Violate(text);

	protected string NameOf(uint offset) => machine.Chip.NameOf(address + offset);
}
