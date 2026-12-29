namespace Synth.Tests;

//A chip with no program, whose registers a test writes and reads as a driver would: for the devices FSW has no driver of yet.
public sealed class Bare
{
	public const uint Rcc = 0x58024400;

	public Nucleo Board { get; }
	public Machine Machine => Board.Machine;

	public Bare(Chip chip = null)
	{
		Board = new Nucleo(chip);
	}

	public void Write(uint address, uint value) => Machine.Shared.Write32(address, value);

	public uint Read(uint address) => Machine.Shared.Read32(address);

	public void Set(uint address, uint bits) => Write(address, Read(address) | bits);

	//Waits for bits of a register to be a value.
	public void Until(uint address, uint mask, uint value, long limit = 100 * Time.Millisecond)
	{
		if (!Machine.RunUntil(() => (Read(address) & mask) == value, limit))
			Assert.Fail($"{Machine.Chip.NameOf(address)} stayed 0x{Read(address):x}");
	}

	public void Clean() => Assert.AreEqual(0, Machine.Violations.Count, string.Join("\n", Machine.Violations));

	//Brings the clocks up from the 8 MHz input: PLL1 by its N, its P and Q outputs halved and quartered, the bus at half the cores' clock and the APBs at half of that.
	public void Start(bool switching, bool overdrive, uint n, uint waits)
	{
		const uint pwr = 0x58024800;
		Write(pwr + 0x0C, switching ? 0x44u : 0x46);
		Until(pwr + 0x04, 1 << 13, 1 << 13);
		Write(pwr + 0x18, 3 << 14);
		Until(pwr + 0x18, 1 << 13, 1 << 13);
		if (overdrive)
		{
			Set(Rcc + 0xF4, 1 << 1);
			Set(0x5800042C, 1);
		}
		Set(Rcc, 1 << 18);
		Set(Rcc, 1 << 16);
		Until(Rcc, 1 << 17, 1 << 17);
		Write(Rcc + 0x28, 2 | 2 << 4);
		Write(Rcc + 0x2C, 7 << 16 | 2 << 2);
		Write(Rcc + 0x30, n - 1 | 1 << 9 | 3 << 16 | 1 << 24);
		Set(Rcc, 1 << 24);
		Until(Rcc, 1 << 25, 1 << 25);
		Write(0x52002000, waits);
		Write(Rcc + 0x18, 8 | 4 << 4);
		Write(Rcc + 0x1C, 4 << 4 | 4 << 8);
		Write(Rcc + 0x20, 4 << 4);
		Write(Rcc + 0x10, 3);
		Until(Rcc + 0x10, 7 << 3, 3 << 3);
	}
}
