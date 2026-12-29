using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;

namespace Synth.Tests;

//The drivers in src/platform/stm32h7/mcu, on both cores. A test the outside world has a part in is a method here that acts it out; every other one the images have runs by itself in Alone.
[TestClass]
public class DriverTest
{
	private static readonly string[] Acted =
	[
		"gpio.input_follows_its_pin", "gpio.alternate_pin_takes_its_function", "clock.keeps_time", "uart.polled_write_sends_every_byte", "uart.try_write_refuses_when_full",
		"uart.write_async_sends_from_dma", "uart.writes_follow_one_another", "uart.read_to_idle_ends_when_the_line_goes_quiet", "uart.read_to_idle_ends_when_full",
		"uart.read_starts_again_after_a_stop", "uart.ring_keeps_every_byte", "uart.wrong_baud_rate_is_counted", "uart.write_from_local_memory", "ipc.exchange_waits_for_the_other_core",
		"ethernet.answers_until_told_to_stop", "ethernet.takes_a_burst_longer_than_its_ring", "ethernet.stamps_frames_as_they_pass_the_wire", "ethernet.holds_its_clock_on_a_ptp_master", "watchdog.resets_the_chip_unless_petted"
	];

	public static IEnumerable<object[]> Others => from core in (string[])["m7", "m4"] from test in DriverBoard.Tests(core) where !Acted.Contains(test) select new object[] { core, test };

	[TestMethod]
	[DynamicData(nameof(Others))]
	public void Alone(string core, string test) => new DriverBoard(core, test).Finish();

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void GpioInputFollowsItsPin(string core)
	{
		DriverBoard board = new(core, "gpio.input_follows_its_pin");
		board.WaitFor(1);
		board.Board.Port('F').Drive(7, true);
		board.Answer();
		board.WaitFor(2);
		board.Board.Port('F').Drive(7, false);
		board.Answer();
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void GpioAlternatePinTakesItsFunction(string core)
	{
		DriverBoard board = new(core, "gpio.alternate_pin_takes_its_function");
		board.WaitFor(1);
		Assert.AreEqual(2u, board.Board.Port('F').Mode(7));
		Assert.AreEqual(7u, board.Board.Port('F').Alternate(7));
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void ClockKeepsTime(string core)
	{
		DriverBoard board = new(core, "clock.keeps_time");
		board.WaitFor(1);
		long start = board.Machine.Now;
		board.WaitFor(2);
		Assert.AreEqual(5000.0, (board.Machine.Now - start) / (double)Time.Microsecond, 15.0);
		board.Finish();
	}

	[TestMethod]
	public void WatchdogResetsTheChipUnlessPetted()
	{
		DriverBoard board = new("m7", "watchdog.resets_the_chip_unless_petted");
		string cause = null;
		board.Machine.ChipReset += by => cause = by;
		board.WaitFor(1);
		Assert.IsNull(cause);
		long petted = board.Machine.Now;
		Assert.IsTrue(board.Machine.RunUntil(() => cause != null, 100 * Time.Millisecond), "it did not reset the chip");
		Assert.AreEqual("IWDG1", cause);
		Assert.AreEqual(20.0, (board.Machine.Now - petted) / (double)Time.Millisecond, 0.1);
		Assert.AreEqual(0, board.Machine.Violations.Count, string.Join('\n', board.Machine.Violations));
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartPolledWrite(string core)
	{
		DriverBoard board = new(core, "uart.polled_write_sends_every_byte");
		List<long> times = [];
		board.Board.Usart3.Transmitted += _ => times.Add(board.Machine.Now);
		board.Finish();
		Assert.AreEqual("polled", Text(board.Sent));
		//Each byte is ten bits at 115,200 baud, and they leave no gap between them.
		Assert.AreEqual(5 * 10 / 115200.0 * 1e6, (times[^1] - times[0]) / (double)Time.Microsecond, 2.0);
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartTryWrite(string core)
	{
		DriverBoard board = new(core, "uart.try_write_refuses_when_full");
		board.Finish();
		Assert.AreEqual("ab", Text(board.Sent));
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartWriteAsync(string core)
	{
		DriverBoard board = new(core, "uart.write_async_sends_from_dma");
		board.Finish();
		CollectionAssert.AreEqual(Enumerable.Range(0, 256).Select(i => (byte)i).ToArray(), board.Sent);
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartWritesFollow(string core)
	{
		DriverBoard board = new(core, "uart.writes_follow_one_another");
		board.Finish();
		Assert.AreEqual("0.1.2.3.4.5.6.7.8.9.", Text(board.Sent));
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartReadToIdle(string core)
	{
		DriverBoard board = new(core, "uart.read_to_idle_ends_when_the_line_goes_quiet");
		for (uint message = 1; message <= 3; message++)
		{
			board.WaitFor(message);
			board.Board.Usart3.Receive(Encoding.ASCII.GetBytes(string.Concat(Enumerable.Repeat("hello", (int)message))));
		}
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartReadToFull(string core)
	{
		DriverBoard board = new(core, "uart.read_to_idle_ends_when_full");
		board.WaitFor(1);
		board.Board.Usart3.Receive("0123456789abcdefghij"u8);
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartReadAfterStop(string core)
	{
		DriverBoard board = new(core, "uart.read_starts_again_after_a_stop");
		board.WaitFor(1);
		board.Board.Usart3.Receive("yes"u8);
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartRing(string core)
	{
		DriverBoard board = new(core, "uart.ring_keeps_every_byte");
		board.WaitFor(1);
		board.Board.Usart3.Receive(Enumerable.Range(0, 2000).Select(i => (byte)(i * 7)).ToArray());
		board.Finish();
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void UartWrongBaudRate(string core)
	{
		DriverBoard board = new(core, "uart.wrong_baud_rate_is_counted");
		board.WaitFor(1);
		board.Board.Usart3.Receive([0, 0, 0], 115200);
		board.Finish();
	}

	//The M4's own memory is SRAM1, which the DMA reaches; the M7's is its DTCM, which it does not.
	[TestMethod]
	public void UartWriteFromLocalMemory()
	{
		DriverBoard m4 = new("m4", "uart.write_from_local_memory");
		m4.Finish();
		Assert.AreEqual("local", Text(m4.Sent));

		DriverBoard m7 = new("m7", "uart.write_from_local_memory");
		m7.Finish(breaks: "DMA1 stream 1 cannot reach");
		Assert.AreEqual("", Text(m7.Sent));
		StringAssert.Contains(m7.Printed(), "dma stream 1: transfer error");
	}

	[TestMethod]
	[DataRow("m7")]
	[DataRow("m4")]
	public void IpcExchangeWaits(string core)
	{
		DriverBoard board = new(core, "ipc.exchange_waits_for_the_other_core");
		board.WaitFor(1);
		Hsem semaphores = board.Machine.Device<Hsem>("HSEM");
		semaphores.Hold(1, core == "m7" ? 1u : 3u);
		board.Answer();
		board.WaitFor(2);
		board.Machine.RunFor(Time.Millisecond);
		semaphores.Hold(1, 0);
		long freed = board.Machine.Now;
		board.WaitFor(3, 20 * Time.Microsecond);
		Assert.IsTrue(board.Machine.Now > freed);
		board.Finish();
		Assert.IsFalse(semaphores.Held(1));
	}

	[TestMethod]
	public void EthernetAnswersPing()
	{
		DriverBoard board = new("m7", "ethernet.answers_until_told_to_stop");
		Wire wire = new(board.Board);
		board.WaitFor(1, Time.Second);
		//The PHY offers 100 Mb/s full duplex and nothing else.
		Assert.AreEqual(0x0101, board.Board.Phy.Read(4));
		Pings(wire);

		//The cable out and in again: nothing watches it, and frames pass once it is back.
		board.Board.Phy.Plugged = false;
		board.Machine.RunFor(300 * Time.Millisecond);
		board.Board.Phy.Plugged = true;
		board.Machine.RunFor(200 * Time.Millisecond);
		Pings(wire);
		board.Answer();
		board.Finish();
		StringAssert.Matches(board.Printed(), new Regex("eth: link up in (99|100) ms"));
	}

	//The start waits 3 s for a cable, and one that comes later still works.
	[TestMethod]
	public void EthernetStartsWithNoCable()
	{
		DriverBoard board = new("m7", "ethernet.answers_until_told_to_stop");
		Wire wire = new(board.Board);
		board.Board.Phy.Plugged = false;
		long start = board.Machine.Now;
		board.WaitFor(1, 4 * Time.Second);
		Assert.AreEqual(3.0, (board.Machine.Now - start) / (double)Time.Second, 0.1);
		board.Board.Phy.Plugged = true;
		board.Machine.RunFor(200 * Time.Millisecond);
		Pings(wire);
		board.Answer();
		board.Finish();
		StringAssert.Contains(board.Printed(), "eth: no link, going on without it");
	}

	private static void Pings(Wire wire)
	{
		byte[] mac = wire.Resolve(Wire.Board);
		Assert.AreEqual(0x02, mac[0]);
		for (ushort sequence = 1; sequence <= 5; sequence++)
			CollectionAssert.AreEqual("synth"u8.ToArray(), wire.Ping(mac, Wire.Board, sequence, "synth"u8.ToArray()));
	}

	[TestMethod]
	public void EthernetBurst()
	{
		DriverBoard board = new("m7", "ethernet.takes_a_burst_longer_than_its_ring");
		Wire wire = new(board.Board);
		board.WaitFor(1, Time.Second);
		for (int i = 0; i < 12; i++)
			wire.Udp([239, 1, 1, 1], 9000, new byte[100]);
		//Another station's frame, and a group's the board has not joined, are the filter's to drop.
		wire.Send([0x02, 0, 0, 0, 0, 9], 0x88B5, new byte[100]);
		wire.Send([0x01, 0, 0x5E, 1, 2, 3], 0x88B5, new byte[100]);
		board.Machine.RunFor(Time.Millisecond);
		board.Answer();
		board.Finish();
		Assert.AreEqual(2L, board.Board.Ethernet.FramesFiltered);
		Assert.AreEqual(0L, board.Board.Ethernet.FramesIgnored);
	}

	//The stamps are the times on the wire: each to the MAC's 10 ns, and against each other across both ways.
	[TestMethod]
	public void EthernetStamps()
	{
		DriverBoard board = new("m7", "ethernet.stamps_frames_as_they_pass_the_wire");
		Wire wire = new(board.Board);
		List<long> passed = [];
		board.WaitFor(1, Time.Second);
		foreach (long gap in (long[])[10, 137, 3, 1000, 41])
		{
			board.Machine.RunFor(gap * 10 * Time.Microsecond);
			passed.Add(board.Machine.Now);
			wire.Udp([239, 1, 1, 1], 9000, new byte[20]);
		}
		board.Machine.RunFor(Time.Millisecond);
		//A datagram's one byte says which it is, and those that leave 2 over 3 are the ones the test asks for no stamp on.
		board.Board.Ethernet.Sent += (frame, start) =>
		{
			if (frame[42] % 3 != 2)
				passed.Add(start);
		};
		board.Answer();
		board.Finish();

		string[] lines = board.Printed().Split('\n');
		long[] stamps = [.. lines.Where(line => line.StartsWith("rx ") || line.StartsWith("tx ")).Select(line => long.Parse(line[3..]))];
		Assert.AreEqual(5, lines.Count(line => line.StartsWith("rx ")));
		Assert.AreEqual(5, lines.Count(line => line.StartsWith("tx ")));
		Assert.AreEqual(10, passed.Count);
		for (int i = 1; i < 10; i++)
			Assert.AreEqual((passed[i] - passed[0]) / (double)Time.Nanosecond, stamps[i] - stamps[0], 10.0, $"stamp {i}");
	}

	//A two-step PTP master 700 ns away, on UTC as ptp4l's is with software stamps, whose clock runs 0.5% faster than the board's. The MAC's clock ends on the master's time.
	[TestMethod]
	public void EthernetHoldsItsClockOnPtpMaster()
	{
		const long Path = 700;
		byte[] group = [224, 0, 1, 129], identity = [1, 2, 3, 0xFF, 0xFE, 4, 5, 6, 0, 1];
		DriverBoard board = new("m7", "ethernet.holds_its_clock_on_a_ptp_master");
		Wire wire = new(board.Board);
		board.WaitFor(1, Time.Second);

		long Master(long time) => 1_790_000_000_123_456_789 + time / Time.Nanosecond + time / Time.Nanosecond / 200;
		byte[] Message(byte type, ushort flags, byte[] sequence, long time, params byte[] rest)
		{
			byte[] seconds = BitConverter.GetBytes(time / 1_000_000_000), nanoseconds = BitConverter.GetBytes((int)(time % 1_000_000_000));
			byte[] body = [seconds[5], seconds[4], seconds[3], seconds[2], seconds[1], seconds[0], nanoseconds[3], nanoseconds[2], nanoseconds[1], nanoseconds[0], .. rest];
			return [type, 2, 0, (byte)(34 + body.Length), 0, 0, (byte)(flags >> 8), (byte)flags, .. new byte[12], .. identity, .. sequence, 0, 0, .. body];
		}
		int asked = 0;
		board.Board.Ethernet.Sent += (frame, start) =>
		{
			if (frame[36] != 1 || frame[37] != 0x3F)
				return;
			asked++;
			CollectionAssert.AreEqual(group, frame[30..34]);
			CollectionAssert.AreEqual((byte[])[1, 2, 0, 44], frame[42..46]);
			byte[] answer = Message(9, 0, frame[72..74], Master(start) + Path, frame[62..72]);
			board.Machine.Schedule(board.Machine.Now + 50 * Time.Microsecond, () => wire.Udp(group, 320, answer));
		};

		wire.Udp(group, 320, Message(11, 0, [0, 0], 0, new byte[20]));
		board.Machine.RunFor(Time.Millisecond);
		const byte Syncs = 40;
		for (byte i = 1; i <= Syncs; i++)
		{
			long left = Master(board.Machine.Now) - Path;
			wire.Udp(group, 319, Message(0, 0x0200, [0, i], 0));
			board.Machine.RunFor(100 * Time.Microsecond);
			wire.Udp(group, 320, Message(8, 0, [0, i], left));
			board.Machine.RunFor(Time.Second / 4);
		}
		board.Answer();
		board.Finish();

		Assert.AreEqual((int)Syncs, asked);
		long own = board.Board.Ethernet.Read(0xB08) * 1_000_000_000L + board.Board.Ethernet.Read(0xB0C);
		Assert.AreEqual(0.0, own - Master(board.Machine.Now), 50.0, "the clock");
		long[] said = [.. board.Printed().Split('\n').Single(line => line.StartsWith("ptp ")).Split(' ')[1..].Select(long.Parse)];
		Assert.AreEqual(0.0, said[0], 50.0, "the offset");
		Assert.AreEqual((double)Path, said[1], 20.0, "the path");
	}

	private static string Text(List<byte> bytes) => Encoding.ASCII.GetString(bytes.ToArray());
}
