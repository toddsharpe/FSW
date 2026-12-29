using System;
using System.Buffers.Binary;
using System.Linq;
using Common;
using TypeCode = Common.TypeCode;

namespace Synth.Tests;

//The ship's pad board, by the program that is flashed to it: pad1, alone on its M7. The line that lets the clamps go is PE13, high to release.
[TestClass]
public class PadTest
{
	[TestMethod]
	public void HoldsTheRocketUntilToldToLetGo()
	{
		Nucleo board = new() { Node = (ushort)NodeIds.pad1 };
		board.Load(Repo.Program("nighthawk/ship/pad1.elf", "make -C src/platform/stm32h7 VEHICLE=src/nighthawk/ship"), null);
		Wire wire = new(board);
		Assert.IsTrue(board.Expect("eth: link up", Time.Second), $"no link; the console has:\n{board.Console}");
		board.Machine.RunFor(300 * Time.Millisecond);
		StringAssert.Contains(board.Console, "pad1 on NUCLEO-H755ZI-Q");

		Service service = Services.Commands[NodeIds.pad1];
		ushort sequence = 0;
		bool Released(NodeIds to, bool release)
		{
			wire.Udp(service.MulticastIp.GetAddressBytes(), (ushort)service.port, CommandFrame.Encode((ushort)to, CommandFrame.Hash("cmd.release"), TypeCode.bool_, [release ? (byte)1 : (byte)0], 0, Frame.Serial, sequence++));
			board.Machine.RunFor(30 * Time.Millisecond);
			return board.Port('E').Level(13);
		}
		Assert.IsFalse(board.Port('E').Level(13));
		Assert.IsFalse(Released(NodeIds.motor1, true), "it took another node's command");
		Assert.IsTrue(Released(NodeIds.pad1, true));
		Assert.IsFalse(Released(NodeIds.pad1, false));

		byte[][] telemetry = [.. wire.Frames.Where(frame => frame[12] == 8 && frame[13] == 0 && frame.AsSpan(30, 4).SequenceEqual((byte[])[239, 1, 1, 1]) && frame[46] == 1)];
		Assert.IsTrue(telemetry.Length > 0 && telemetry.All(frame => BinaryPrimitives.ReadUInt16LittleEndian(frame.AsSpan(48)) == (ushort)NodeIds.pad1 && frame.AsSpan(106).IndexOf(Wire.Uid) >= 0), "a frame has not the node's id and the chip's");
		Assert.AreEqual(0, board.Machine.Violations.Count, string.Join("\n", board.Machine.Violations));
	}
}
