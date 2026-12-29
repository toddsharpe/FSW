using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using Common;
using TypeCode = Common.TypeCode;

namespace Synth.Tests;

//The rocket's pyro board, by the images that are flashed to it: pyro1 on the M7 and pyro_co1 on the M4. The fire line is PE9, and the arm line PE11.
[TestClass]
public class PyroTest
{
	private const string Made = "make -C src/platform/stm32h7";
	private const int Fire = 9;
	private const int Arm = 11;

	private static readonly byte[] CommandGroup = [239, 255, 60, 1];
	private const ushort CommandPort = 47601;
	private static readonly byte[] FlightGroup = [239, 255, 61, 1];
	private const ushort FlightPort = 47611;

	private sealed class Bench
	{
		private readonly ushort _flight = Node("fc1");
		private ushort _sequence;
		private ushort _commands;
		private bool _arm, _fire, _talks;

		//The node the commands are sent to.
		public ushort To { get; set; } = Node("pyro1");

		public Nucleo Board { get; } = new();
		public Machine Machine => Board.Machine;
		public Wire Wire { get; }

		//Each change of the fire and the arm line: its time, the line, and its level.
		public List<(long Time, int Pin, bool Level)> Lines { get; } = [];

		public bool Armed => Board.Port('E').Level(Arm);
		public bool Fires => Board.Port('E').Level(Fire);

		public Bench(bool skipWaits = false)
		{
			Board.Load(Repo.Program("nighthawk/rocket/pyro1.elf", Made), Repo.Program("nighthawk/rocket/pyro_co1.elf", Made), skipWaits);
			Wire = new Wire(Board);
			Board.Port('E').Changed += (pin, level) =>
			{
				if (pin is Fire or Arm)
					Lines.Add((Machine.Now, pin, level));
			};
			Machine.Schedule(0, Turn);
		}

		public static ushort Node(string name)
		{
			string path = Path.Combine(Repo.Root, "build", "gen", "nighthawk", "rocket", "node_ids.txt");
			foreach (string line in File.ReadLines(path).Skip(1))
				if (line.Split(' ') is [string id, string found] && found == name)
					return ushort.Parse(id);
			throw new InvalidDataException($"{path} has no {name}");
		}

		//fc1's share for pyro1, every 10 ms as the flight computer sends it.
		private void Turn()
		{
			if (_talks)
			{
				byte[] frame = new byte[66];
				"NMP1"u8.CopyTo(frame);
				BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(4), 1);
				BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(6), _flight);
				BinaryPrimitives.WriteInt64LittleEndian(frame.AsSpan(8), Machine.Now / Time.Nanosecond);
				BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(16), 1);
				BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(20), _sequence++);
				frame[23] = 1;
				BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(30), 2);
				MD5.HashData("bool:flight.arm;bool:flight.fire"u8).CopyTo(frame, 32);
				frame[64] = (byte)(_arm ? 1 : 0);
				frame[65] = (byte)(_fire ? 1 : 0);
				Wire.Udp(FlightGroup, FlightPort, frame);
			}
			Machine.Schedule(Machine.Now + 10 * Time.Millisecond, Turn);
		}

		//Has the flight computer be there, or not, and say what it does.
		public void Flight(bool talks, bool arm = false, bool fire = false) => (_talks, _arm, _fire) = (talks, arm, fire);

		public void Command(string name, bool value) => Command(name, TypeCode.bool_, BitConverter.GetBytes(value));

		public void Command(string name, float value) => Command(name, TypeCode.f32, BitConverter.GetBytes(value));

		private void Command(string name, TypeCode type, byte[] value) =>
			Wire.Udp(CommandGroup, CommandPort, CommandFrame.Encode(To, CommandFrame.Hash(name), type, value, 0, Frame.Serial, _commands++));

		//Boots, and waits for the network.
		public void Boot()
		{
			Assert.IsTrue(Board.Expect("eth: link up", Time.Second), $"no link; the console has:\n{Board.Console}");
			Machine.RunFor(300 * Time.Millisecond);
		}

		//Clears the links' alarms, which latched before the other ends were there.
		public void Ready()
		{
			Flight(true);
			Machine.RunFor(100 * Time.Millisecond);
			foreach (string alarm in (string[])["alarm.fc_link_reset", "alarm.co_link_reset"])
			{
				Command(alarm, true);
				Machine.RunFor(30 * Time.Millisecond);
				Command(alarm, false);
				Machine.RunFor(30 * Time.Millisecond);
			}
		}

		//Every program keeps the chip's rules.
		public void Clean() => Assert.AreEqual(0, Machine.Violations.Count, string.Join("\n", Machine.Violations));
	}

	[TestMethod]
	public void BootsAsOnTheBoard()
	{
		Bench bench = new();
		bench.Boot();
		//What the NUCLEO prints, a line at a time, each core's in its order.
		foreach (string line in (string[])
		[
			"pyro1 on NUCLEO-H755ZI-Q, M7 at 400 MHz", "pyro_co1 on NUCLEO-H755ZI-Q, M4 at 200 MHz",
			"udp rx 239.255.60.2:47602: no network on the M4", "eth: link up in 100 ms"
		])
			StringAssert.Contains(bench.Board.Console, line + "\n");
		Assert.IsFalse(bench.Board.Red);
		Assert.IsFalse(bench.Armed || bench.Fires);
		bench.Clean();
	}

	[TestMethod]
	public void SendsTelemetryEveryTenthOfASecond()
	{
		Bench bench = new();
		bench.Boot();
		List<(byte[] Frame, long Time)> frames = [];
		bench.Board.Ethernet.Sent += (frame, time) =>
		{
			if (Udp(frame, [239, 1, 1, 1], 9000) && frame[46] == 1)
				frames.Add((frame, time));
		};
		bench.Machine.RunFor(Time.Second);
		Assert.AreEqual(10, frames.Count);
		//The board's own clock stamps them, a period apart, and keeps the chip's time.
		long[] stamps = [.. frames.Select(sent => BinaryPrimitives.ReadInt64LittleEndian(sent.Frame.AsSpan(50)))];
		for (int i = 1; i < stamps.Length; i++)
			Assert.AreEqual(100_000_000L, stamps[i] - stamps[i - 1]);
		Assert.AreEqual((stamps[^1] - stamps[0]) / 1e3, (frames[^1].Time - frames[0].Time) / 1e6, 5, "microseconds from the first to the last");
		Assert.IsTrue(frames.All(sent => sent.Frame.AsSpan(106).IndexOf(Wire.Uid) >= 0), "a frame has not the chip's unique ID");
		bench.Clean();
	}

	[TestMethod]
	public void ArmsAndFires()
	{
		Bench bench = new();
		bench.Boot();
		bench.Ready();
		Assert.AreEqual(0, bench.Lines.Count, "a line moved before it was asked to");

		bench.Flight(true, arm: true);
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Armed, 100 * Time.Millisecond), $"the arm line did not go up; the console has:\n{bench.Board.Console}");
		bench.Machine.RunFor(100 * Time.Millisecond);
		Assert.IsFalse(bench.Fires);

		bench.Flight(true, arm: true, fire: true);
		bench.Machine.RunFor(Time.Second);
		Assert.IsFalse(bench.Armed || bench.Fires, "a line stayed up");
		//Armed, then half a second of fire, then both down.
		CollectionAssert.AreEqual(new[] { (Arm, true), (Fire, true), (Fire, false), (Arm, false) }, bench.Lines.Select(line => (line.Pin, line.Level)).ToArray());
		Assert.AreEqual(500.0, (bench.Lines[2].Time - bench.Lines[1].Time) / (double)Time.Millisecond, 10.5);
		StringAssert.Contains(bench.Board.Console, "igniter fired");
		bench.Clean();
	}

	//The M7 is the node its pins said when it started: its frames carry that id, and it takes that node's commands alone. The M4 is pyro_co1 all the same.
	[TestMethod]
	public void IsTheNodeItsPinsSay()
	{
		const ushort id = 10;
		Bench bench = new();
		bench.Board.Node = id;
		bench.Boot();
		//The pins have pulls of their own to say 0 when they are open.
		Assert.AreEqual(0b10101010u, bench.Board.Port('C').Read(0x0C) >> 16 & 0xFF);
		bench.Board.Node = 5;

		void Arms()
		{
			bench.Command("seq.arm_operator", true);
			bench.Command("seq.arm_override", true);
			bench.Machine.RunFor(100 * Time.Millisecond);
		}
		Arms();
		Assert.IsFalse(bench.Armed, "it took a command to pyro1");
		bench.To = id;
		Arms();
		Assert.IsTrue(bench.Armed, $"it did not take its own commands; the console has:\n{bench.Board.Console}");

		ushort[] sent = [.. bench.Wire.Frames.Where(frame => Udp(frame, [239, 1, 1, 1], 9000)).Select(frame => BinaryPrimitives.ReadUInt16LittleEndian(frame.AsSpan(48))).Distinct()];
		CollectionAssert.AreEqual(new[] { id }, sent);
		//The two cores' shares to each other, in SRAM4.
		byte[] shared = bench.Machine.Memories["SRAM4"].Data;
		SortedSet<ushort> senders = [];
		for (int at = 0; at < shared.Length - 32; at += 4)
			if (shared.AsSpan(at, 4).SequenceEqual("NMP1"u8))
				senders.Add(BinaryPrimitives.ReadUInt16LittleEndian(shared.AsSpan(at + 6)));
		CollectionAssert.AreEqual(new[] { Bench.Node("pyro_co1"), id }, senders.ToArray());
		bench.Clean();
	}

	[TestMethod]
	public void FireWithoutArmDoesNothing()
	{
		Bench bench = new();
		bench.Boot();
		bench.Ready();
		bench.Flight(true, arm: false, fire: true);
		bench.Machine.RunFor(500 * Time.Millisecond);
		Assert.AreEqual(0, bench.Lines.Count);
		bench.Clean();
	}

	[TestMethod]
	public void LosingTheFlightComputerDisarms()
	{
		Bench bench = new();
		bench.Boot();
		bench.Ready();
		bench.Flight(true, arm: true);
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Armed, 100 * Time.Millisecond));
		bench.Board.Phy.Plugged = false;
		long lost = bench.Machine.Now;
		Assert.IsTrue(bench.Machine.RunUntil(() => !bench.Armed, Time.Second), "the arm line stayed up with the cable out");
		//The link is lost after its share's timeout, and its alarm needs 25 cycles more.
		Assert.IsTrue(bench.Machine.Now - lost < 600 * Time.Millisecond, $"it took {(bench.Machine.Now - lost) / Time.Millisecond} ms");
		Assert.IsFalse(bench.Lines.Any(line => line.Pin == Fire));
		bench.Clean();
	}

	//The supply is 12 V, inside its alarm's 11 and 13 V, until the operator moves one of them past it.
	[TestMethod]
	public void AVoltageLimitCanBeChangedWhileItRuns()
	{
		Bench bench = new(true);
		bench.Boot();
		byte[][] Telemetry() => [.. bench.Wire.Frames.Where(frame => Udp(frame, [239, 1, 1, 1], 9000) && frame[46] == 1).Select(frame => frame[42..])];
		//Each frame carries a piece of the schema, and it takes them all to read one.
		int pieces = BinaryPrimitives.ReadUInt16LittleEndian(Telemetry()[0].AsSpan(30));
		bench.Machine.RunFor(pieces * 100 * Time.Millisecond);
		TelemetrySchema schema = new(TelemetrySchema.Inflate([.. Telemetry().TakeLast(pieces).OrderBy(frame => BinaryPrimitives.ReadUInt16LittleEndian(frame.AsSpan(28))).SelectMany(frame => frame[48..64])]));

		void Expect(float low, float high, bool alarm, bool alarmed)
		{
			bench.Machine.RunFor(250 * Time.Millisecond);
			byte[] payload = Telemetry()[^1][Frame.HeaderSize..];
			int At(string name) => schema.Entries.Single(entry => entry.Name == name).Offset;
			float Value(string name) => BinaryPrimitives.ReadSingleLittleEndian(payload.AsSpan(At(name)));
			bool Flag(string name) => payload[At(name)] != 0;
			Assert.AreEqual((12f, low, high, alarm, alarmed), (Value("supply.voltage"), Value("alarm.voltage_1_value2"), Value("alarm.voltage_2_value2"), Flag("alarm.voltage"), Flag("alarm.voltage_alarmed")));
		}
		Expect(11, 13, false, false);
		bench.Command("alarm.voltage_2_value2_operator", 11.5f);
		Expect(11, 13, false, false);
		bench.Command("alarm.voltage_2_value2_override", true);
		Expect(11, 11.5f, true, true);
		bench.Command("alarm.voltage_2_value2_override", false);
		Expect(11, 13, false, true);
		bench.Command("alarm.voltage_reset", true);
		Expect(11, 13, false, false);
		bench.Command("alarm.voltage_1_value2_operator", 12.5f);
		bench.Command("alarm.voltage_1_value2_override", true);
		Expect(12.5f, 13, true, true);
		bench.Clean();
	}

	//A core that faults stops its node, and until the watchdog restarts the board it still says why: to the probe, and to the ground.
	[TestMethod]
	public void AFaultStopsTheNodeAndReachesTheGround()
	{
		Bench bench = new();
		bench.Boot();
		bench.Ready();
		bench.Flight(true, arm: true);
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Armed, 100 * Time.Millisecond));

		int before = bench.Wire.Frames.Count;
		bench.Machine.Core("m7").Cpu.R[15] = 0xE0000000;
		long faulted = bench.Machine.Now;
		Assert.IsTrue(bench.Machine.RunUntil(() => !bench.Armed, 2 * Time.Second), "the arm line stayed up");
		Assert.IsTrue(bench.Machine.Now - faulted < 600 * Time.Millisecond, $"the arm line took {(bench.Machine.Now - faulted) / Time.Millisecond} ms");
		bench.Machine.RunFor(100 * Time.Millisecond);
		StringAssert.Contains(bench.Board.Console, "fault 3: pc 0xe0000000");
		Assert.IsTrue(bench.Board.Red);
		Assert.IsFalse(bench.Board.Green);
		Assert.IsFalse(bench.Lines.Any(line => line.Pin == Fire));

		List<byte[]> sent = bench.Wire.Frames.GetRange(before, bench.Wire.Frames.Count - before);
		Assert.IsTrue(sent.Any(frame => Encoding.ASCII.GetString(frame).Contains("fault 3: pc 0xe0000000")), "the ground did not hear of the fault");
		//A frame's type is at 46, and 4 is the console's.
		before = bench.Wire.Frames.Count;
		bench.Machine.RunFor(500 * Time.Millisecond);
		Assert.IsFalse(bench.Wire.Frames.Skip(before).Any(frame => Udp(frame, [239, 1, 1, 1], 9000) && frame[46] != 4), "it went on sending telemetry");
		bench.Wire.Ping(bench.Wire.Resolve(Wire.Board), Wire.Board, 1, [1, 2, 3]);
	}

	[TestMethod]
	public void RunsTheSameEveryTime()
	{
		static string Run()
		{
			Bench bench = new();
			bench.Boot();
			bench.Ready();
			bench.Flight(true, arm: true);
			bench.Machine.RunFor(200 * Time.Millisecond);
			return $"{bench.Machine.Cores[0].Cpu.Cycles} {bench.Machine.Cores[1].Cpu.Cycles} {string.Join(",", bench.Lines)} {bench.Wire.Frames.Count} {bench.Board.Console}";
		}

		Assert.AreEqual(Run(), Run());
	}

	//Skipping through the programs' waits changes when a turn of one is, by at most Waits.Step, and nothing else.
	[TestMethod]
	public void WaitsAreSkippedWithoutBeingSeen()
	{
		static (List<(long Time, int Pin, bool Level)>, string[], int) Run(bool skipWaits)
		{
			Bench bench = new(skipWaits);
			bench.Boot();
			bench.Ready();
			bench.Flight(true, arm: true);
			bench.Machine.RunFor(100 * Time.Millisecond);
			bench.Clean();
			//Two cores print, so their lines may come in another order.
			return (bench.Lines, [.. bench.Board.Console.Split('\n').Order(StringComparer.Ordinal)], bench.Wire.Frames.Count(frame => Udp(frame, [239, 1, 1, 1], 9000) && frame[46] == 1));
		}

		(List<(long Time, int Pin, bool Level)> lines, string[] console, int telemetry) = Run(true);
		(List<(long Time, int Pin, bool Level)> slowLines, string[] slowConsole, int slowTelemetry) = Run(false);
		CollectionAssert.AreEqual(slowConsole, console);
		Assert.AreEqual(slowTelemetry, telemetry);
		Assert.AreEqual(1, lines.Count);
		Assert.AreEqual((slowLines[0].Pin, slowLines[0].Level), (lines[0].Pin, lines[0].Level));
		Assert.AreEqual(slowLines[0].Time / (double)Time.Millisecond, lines[0].Time / (double)Time.Millisecond, 10.5);
	}

	private static bool Udp(byte[] frame, byte[] to, ushort port) =>
		frame[12] == 8 && frame[13] == 0 && frame[23] == 17 && frame.AsSpan(30, 4).SequenceEqual(to) && (frame[36] << 8 | frame[37]) == port;
}
