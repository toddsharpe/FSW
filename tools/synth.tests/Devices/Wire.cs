using System;
using System.Collections.Generic;
using System.Linq;

namespace Synth.Tests;

//The other end of the board's Ethernet: a station at 10.248.0.1, as the bench's host is.
public sealed class Wire
{
	public static readonly byte[] Broadcast = [0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF];
	public static readonly byte[] Board = [10, 248, 0, 2];
	public static readonly byte[] Own = [10, 248, 0, 1];

	//The unique ID of Synth's chip, as its telemetry carries it.
	public static readonly byte[] Uid = [.. "A\0C\0\aQ845127"u8];

	private static readonly byte[] OwnMac = [0x02, 0, 0, 0, 0, 1];

	private readonly Nucleo _board;

	//Every frame the board sent.
	public List<byte[]> Frames { get; } = [];

	public Wire(Nucleo board)
	{
		_board = board;
		board.Ethernet.Sent += (frame, _) => Frames.Add(frame);
	}

	public void Send(byte[] to, ushort type, byte[] payload) => _board.Ethernet.Receive([.. to, .. OwnMac, (byte)(type >> 8), (byte)type, .. payload]);

	public byte[] Expect(Func<byte[], bool> wanted, long limit = 20 * Time.Millisecond)
	{
		byte[] found = null;
		int from = Frames.Count;
		if (!_board.Machine.RunUntil(() => (found = Frames.Skip(from).FirstOrDefault(wanted)) != null, limit))
			Assert.Fail($"no answer from the board, after {Frames.Count - from} other frames");
		return found;
	}

	//Asks who has an address, by ARP, and returns the MAC that answers.
	public byte[] Resolve(byte[] address)
	{
		Send(Broadcast, 0x0806, [0, 1, 8, 0, 6, 4, 0, 1, .. OwnMac, .. Own, 0, 0, 0, 0, 0, 0, .. address]);
		return Expect(frame => frame[12] == 8 && frame[13] == 6 && frame[21] == 2 && frame.AsSpan(28, 4).SequenceEqual(address))[22..28];
	}

	//Pings an address and returns what came back.
	public byte[] Ping(byte[] mac, byte[] address, ushort sequence, byte[] data)
	{
		byte[] echo = [8, 0, 0, 0, 0, 7, (byte)(sequence >> 8), (byte)sequence, .. data];
		Checksum(echo).CopyTo(echo, 2);
		Send(mac, 0x0800, Ip(1, address, echo));
		byte[] answer = Expect(frame => frame[12] == 8 && frame[13] == 0 && frame[23] == 1 && frame[34] == 0 && frame[40] == (byte)(sequence >> 8) && frame[41] == (byte)sequence);
		CollectionAssert.AreEqual(OwnMac, answer[..6]);
		int length = (answer[16] << 8 | answer[17]) - 28;
		CollectionAssert.AreEqual(new byte[] { 0, 0 }, Checksum(answer[34..(42 + length)]), "the answer's checksum");
		return answer[42..(42 + length)];
	}

	//A UDP datagram to a multicast group.
	public void Udp(byte[] group, ushort port, byte[] data) =>
		Send([0x01, 0, 0x5E, (byte)(group[1] & 0x7F), group[2], group[3]], 0x0800, Ip(17, group, [0x40, 0, (byte)(port >> 8), (byte)port, (byte)(data.Length + 8 >> 8), (byte)(data.Length + 8), 0, 0, .. data]));

	//Has the station answer for its address and serve files by TFTP, as the bench's host does.
	public void Serve(IReadOnlyDictionary<string, byte[]> files)
	{
		Tftp server = new(name => files.GetValueOrDefault(name));
		_board.Ethernet.Sent += (frame, _) => _board.Machine.Schedule(_board.Machine.Now + 50 * Time.Microsecond, () =>
		{
			byte[] mac = frame[6..12];
			if (frame[12] == 8 && frame[13] == 6 && frame[21] == 1 && frame.AsSpan(38, 4).SequenceEqual(Own))
			{
				Send(mac, 0x0806, [0, 1, 8, 0, 6, 4, 0, 2, .. OwnMac, .. Own, .. mac, .. Board]);
				return;
			}
			if (frame[12] != 8 || frame[13] != 0 || frame[23] != 17 || !frame.AsSpan(30, 4).SequenceEqual(Own))
				return;
			(ushort from, byte[] packet) = server.Take((ushort)(frame[36] << 8 | frame[37]), frame.AsSpan(42, (frame[38] << 8 | frame[39]) - 8));
			if (packet != null)
				Send(mac, 0x0800, Ip(17, Board, [(byte)(from >> 8), (byte)from, frame[34], frame[35], (byte)(packet.Length + 8 >> 8), (byte)(packet.Length + 8), 0, 0, .. packet]));
		});
	}

	private static byte[] Ip(byte protocol, byte[] to, byte[] payload)
	{
		int length = 20 + payload.Length;
		byte[] header = [0x45, 0, (byte)(length >> 8), (byte)length, 0, 0, 0, 0, 64, protocol, 0, 0, .. Own, .. to];
		Checksum(header).CopyTo(header, 10);
		return [.. header, .. payload];
	}

	private static byte[] Checksum(byte[] data)
	{
		uint sum = 0;
		for (int i = 0; i < data.Length; i++)
			sum += (uint)data[i] << (i % 2 == 0 ? 8 : 0);
		while (sum >> 16 != 0)
			sum = (sum & 0xFFFF) + (sum >> 16);
		return [(byte)(~sum >> 8), (byte)~sum];
	}
}
