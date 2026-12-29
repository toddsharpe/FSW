using System.Collections.Generic;
using System.Linq;

namespace Synth.Tests;

//The chips: what each is made of, and the clocks each can be brought up to.
[TestClass]
public class ChipTest
{
	public static IEnumerable<object[]> Single => from chip in (Stm32H7[])[Stm32H7.H743, Stm32H7.H753] select new object[] { chip };

	private static long[] Clocks(Bare board)
	{
		Rcc rcc = board.Machine.Device<Rcc>("RCC");
		return [rcc.System, rcc.Bus, rcc.Apb1, rcc.TimerFrequency(false), board.Machine.Cores[0].Frequency];
	}

	[TestMethod]
	[DynamicData(nameof(Single))]
	public void OneCoreRunsAt480MHz(Chip chip)
	{
		Bare board = new(chip);
		Assert.AreEqual(1, board.Machine.Cores.Count);
		Assert.IsFalse(board.Machine.Devices.ContainsKey("IWDG2"));
		board.Start(switching: false, overdrive: true, n: 240, waits: 4);
		CollectionAssert.AreEqual(new long[] { 480_000_000, 240_000_000, 120_000_000, 240_000_000, 480_000_000 }, Clocks(board));
		board.Clean();
	}

	[TestMethod]
	public void TwoCoresRunAt400And200MHz()
	{
		Bare board = new();
		board.Start(switching: true, overdrive: false, n: 200, waits: 2);
		CollectionAssert.AreEqual(new long[] { 400_000_000, 200_000_000, 100_000_000, 200_000_000, 400_000_000 }, Clocks(board));
		Assert.AreEqual(200_000_000L, board.Machine.Core("m4").Frequency);
		board.Clean();
	}

	[TestMethod]
	public void TheSwitchingSupplyCannotReachScale0()
	{
		Bare board = new();
		board.Start(switching: true, overdrive: true, n: 200, waits: 2);
		StringAssert.Contains(board.Machine.Violations.Single().Text, "voltage scale 0");
	}

	[TestMethod]
	public void TooFastForItsVoltageIsSaid()
	{
		Bare board = new(Stm32H7.H743);
		board.Start(switching: false, overdrive: false, n: 240, waits: 4);
		StringAssert.Contains(board.Machine.Violations.Single().Text, "480 MHz, over the 400 MHz");
	}

	//The supply an H755 board chooses is one the others do not have, so its program never gets past it.
	[TestMethod]
	public void AnH755ProgramStopsAtTheSupplyOnAnH743()
	{
		Nucleo board = new(Stm32H7.H743);
		board.Load(DriverBoard.Drivers("m7"), null);
		board.Machine.RunFor(50 * Time.Millisecond);
		StringAssert.Contains(board.Machine.Violations.Single().Text, "PWR CR3 chooses no supply");
		StringAssert.Contains(board.Machine.Cores[0].Where, "ExitRun0Mode");
	}

	//The cycle counter takes writes on the M7 only once it is unlocked, and counts what the core sleeps through as well.
	[TestMethod]
	public void TheCycleCounterCountsTheCoresClock()
	{
		const uint demcr = 0xE000EDFC, control = 0xE0001000, count = 0xE0001004, unlock = 0xE0001FB0;
		Machine machine = new Bare().Machine;
		Cpu m7 = machine.Core("m7").Cpu, m4 = machine.Core("m4").Cpu;
		foreach (Cpu cpu in (Cpu[])[m7, m4])
		{
			cpu.System.Reset(0x08000000);
			Assert.ThrowsException<NotModeled>(() => cpu.System.Read(count, 4));
			cpu.System.Write(demcr, 1 << 24, 4);
		}

		m7.System.Write(control, 1, 4);
		m7.Cycles += 100;
		Assert.AreEqual(0u, m7.System.Read(count, 4));
		m7.System.Write(unlock, 0xC5ACCE55, 4);

		foreach (Cpu cpu in (Cpu[])[m7, m4])
		{
			cpu.System.Write(count, 0xFFFFFFF0, 4);
			cpu.System.Write(control, cpu.System.Read(control, 4) | 1, 4);
			cpu.Cycles += 20;
			cpu.Slept += 1000;
			Assert.AreEqual(1004u, cpu.System.Read(count, 4));
			cpu.System.Write(control, 0x40000000, 4);
			cpu.Cycles += 50;
			Assert.AreEqual(1004u, cpu.System.Read(count, 4));
		}
	}
}
