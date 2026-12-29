namespace Synth;

public sealed class SysCfg(Machine machine, uint address) : Registers(machine, "SYSCFG", address, starts: new() { [0x304] = 0x00010001, [0x308] = 0x08000000, [0x30C] = 0x08101FF0, [0x310] = 0x00001000 })
{
	private const uint Pmcr = 0x04;
	private const uint Pwrcr = 0x2C;

	//Whether the Ethernet MAC talks to its PHY over RMII.
	public bool Rmii => (Values[Pmcr / 4] >> 21 & 7) == 4;

	//Where the M4 starts once it is released: the option bytes' address, bank 2, until a program writes another. It is UR3's upper half, as a NUCLEO-H755 reads, where RM0399 draws it in the lower.
	public uint M4Boot => Values[0x30C / 4] & 0xFFFF0000;

	public override void Write(uint offset, uint value)
	{
		base.Write(offset, value);
		if (offset != Pwrcr)
			return;
		Pwr power = Machine.Device<Pwr>("PWR");
		power.Overdriven = (value & 1) != 0;
		if (power.Overdriven && power.Switching)
			Violate("SYSCFG PWRCR asks for voltage scale 0, which the switching supply cannot give");
	}
}
