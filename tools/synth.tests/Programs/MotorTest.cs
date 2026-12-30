using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Linq;
using System.Security.Cryptography;
using Common;

namespace Synth.Tests;

//The rocket's motor boards, by the programs that are flashed to them: motor1 and motor2, each alone on its M7. Fin a's servo is on PC6, TIM8's channel 1, and fin b's on PC7, its channel 2.
[TestClass]
public class MotorTest
{
	private const string Made = "make -C src/platform/stm32h7";

	private sealed class Bench
	{
		private readonly Wire _wire;
		private readonly byte[] _group;
		private readonly ushort _port;
		private ushort _sequence;
		private float _pitch, _yaw, _roll;
		private bool _test, _control;

		public Nucleo Board { get; }
		public Machine Machine => Board.Machine;

		public Bench(NodeIds node)
		{
			(_group, _port) = node == NodeIds.motor1 ? ((byte[])[239, 255, 61, 3], (ushort)47613) : ([239, 255, 61, 4], (ushort)47614);
			Board = new Nucleo { Node = (ushort)node };
			Board.Load(Repo.Program($"nighthawk/rocket/{node}.elf", Made), null);
			_wire = new Wire(Board);
			Machine.Schedule(0, Turn);
			Assert.IsTrue(Board.Expect("eth: link up", Time.Second), $"no link; the console has:\n{Board.Console}");
			Machine.RunFor(300 * Time.Millisecond);
		}

		//The payload of each frame of telemetry it sent.
		public IEnumerable<byte[]> Telemetry => _wire.Frames.Where(frame => frame[12] == 8 && frame[13] == 0 && frame.AsSpan(30, 4).SequenceEqual((byte[])[239, 1, 1, 1]) && frame[46] == 1).Select(frame => frame[106..]);

		//fc1's share for its motors, every 10 ms as the flight computer sends it.
		private void Turn()
		{
			byte[] frame = new byte[78];
			"NMP1"u8.CopyTo(frame);
			BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(4), 1);
			BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(6), (ushort)NodeIds.fc1);
			BinaryPrimitives.WriteInt64LittleEndian(frame.AsSpan(8), Machine.Now / Time.Nanosecond);
			BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(16), 1);
			BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(20), _sequence++);
			frame[23] = 1;
			BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(30), 14);
			MD5.HashData("f32:fc_gnc1.ctrl.pitch;f32:fc_gnc1.ctrl.roll;f32:fc_gnc1.ctrl.yaw;bool:flight.control;bool:flight.test"u8).CopyTo(frame, 32);
			BinaryPrimitives.WriteSingleLittleEndian(frame.AsSpan(64), _pitch);
			BinaryPrimitives.WriteSingleLittleEndian(frame.AsSpan(68), _roll);
			BinaryPrimitives.WriteSingleLittleEndian(frame.AsSpan(72), _yaw);
			frame[76] = (byte)(_control ? 1 : 0);
			frame[77] = (byte)(_test ? 1 : 0);
			_wire.Udp(_group, _port, frame);
			Machine.Schedule(Machine.Now + 10 * Time.Millisecond, Turn);
		}

		public void Flight(bool test = false, bool control = false, float pitch = 0, float yaw = 0, float roll = 0) => (_test, _control, _pitch, _yaw, _roll) = (test, control, pitch, yaw, roll);

		//Each servo's pulse in microseconds, one every 20 ms, or 0 for none, once a new one has had time to start.
		public (long A, long B) Pulses()
		{
			Machine.RunFor(50 * Time.Millisecond);
			Timer timer = Machine.Device<Timer>("TIM8");
			for (int channel = 0; channel < 2; channel++)
				Assert.AreEqual(20 * Time.Millisecond, timer.Pulse(channel).Period);
			return (timer.Pulse(0).High / Time.Microsecond, timer.Pulse(1).High / Time.Microsecond);
		}

		public void Reaches(string state, long limit) => Assert.IsTrue(Board.Expect($"-> {state} on", limit), $"it did not go {state}; the console has:\n{Board.Console}");
	}

	[TestMethod]
	[DataRow(NodeIds.motor1)]
	[DataRow(NodeIds.motor2)]
	public void SteersItsServos(NodeIds node)
	{
		Bench bench = new(node);
		//Both pins are TIM8's, and idle servos get no pulse.
		Assert.AreEqual(0b1010u, bench.Board.Port('C').Read(0x00) >> 12 & 0xF);
		Assert.AreEqual(0x33u, bench.Board.Port('C').Read(0x20) >> 24);
		Assert.AreEqual((0L, 0L), bench.Pulses());
		byte[][] telemetry = [.. bench.Telemetry];
		Assert.IsTrue(telemetry.Length > 0 && telemetry.All(payload => payload.AsSpan().IndexOf(Wire.Uid) >= 0), "a frame has not the chip's unique ID");

		//The sweep: 10°, -10° and 0.
		bench.Flight(test: true);
		bench.Reaches("TEST", 100 * Time.Millisecond);
		Assert.AreEqual((1611L, 1611L), bench.Pulses());
		bench.Machine.RunFor(400 * Time.Millisecond);
		Assert.AreEqual((1388L, 1388L), bench.Pulses());
		bench.Reaches("READY", Time.Second);
		Assert.AreEqual((1500L, 1500L), bench.Pulses());

		//Its own axis turns its fins opposite ways and roll both one way, and no fin goes past 15°.
		(float pitch, float yaw) = node == NodeIds.motor1 ? (9f, -3f) : (-3f, 9f);
		bench.Flight(control: true, pitch: pitch, yaw: yaw);
		bench.Reaches("ACTIVE", 100 * Time.Millisecond);
		Assert.AreEqual((1600L, 1400L), bench.Pulses());
		bench.Flight(control: true, roll: 9);
		Assert.AreEqual((1600L, 1600L), bench.Pulses());
		bench.Flight(control: true, pitch: 90, yaw: 90);
		Assert.AreEqual((1666L, 1333L), bench.Pulses());

		bench.Flight();
		Assert.AreEqual((0L, 0L), bench.Pulses());
		Assert.AreEqual(0, bench.Machine.Violations.Count, string.Join("\n", bench.Machine.Violations));
	}
}
