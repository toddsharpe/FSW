using System;
using System.Collections.Generic;
using System.Text;

namespace Synth;

//A TFTP server, as the bench's host runs for the board's bootloader: read requests in octet mode, each answered from a port of its own, a block for each acknowledgment (RFC 1350). It loses nothing, so it sends nothing again unasked.
public sealed class Tftp(Func<string, byte[]> open)
{
	public const ushort Port = 69;

	private const int BlockSize = 512;

	private readonly Dictionary<ushort, byte[]> _transfers = [];
	private ushort _next = 50000;

	//Takes a packet sent to a port of the server's, and gives back what it answers and the port it answers from, or no packet.
	public (ushort From, byte[] Packet) Take(ushort to, ReadOnlySpan<byte> data)
	{
		if (data.Length < 4)
			return default;
		if (to == Port && data[1] == 1)
		{
			int end = data[2..].IndexOf((byte)0);
			byte[] file = end > 0 ? open(Encoding.ASCII.GetString(data.Slice(2, end))) : null;
			ushort from = _next++;
			if (file == null)
				return (from, [0, 5, 0, 1, .. "no such file"u8, 0]);
			_transfers[from] = file;
			return (from, Block(file, 1));
		}
		if (data[1] == 4 && _transfers.TryGetValue(to, out byte[] sent))
		{
			int block = (data[2] << 8 | data[3]) + 1;
			if ((block - 1) * BlockSize <= sent.Length)
				return (to, Block(sent, block));
			_transfers.Remove(to);
		}
		return default;
	}

	private static byte[] Block(byte[] file, int block)
	{
		int at = (block - 1) * BlockSize;
		return [0, 3, (byte)(block >> 8), (byte)block, .. file.AsSpan(at, Math.Min(BlockSize, file.Length - at))];
	}
}
