using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using Common;

namespace Synth;

//Puts the board's Ethernet on this computer's network, for the rocket's multicast: a datagram the board sends to a group leaves by a socket here, and one sent to a group of the vehicle's here goes to the board as a frame. It answers ARP for the address of the bench's host, and at that address serves a folder by TFTP, which is where the bootloader looks for images; nothing else crosses.
public sealed partial class HostNetwork : IDisposable
{
	private const ushort Ipv4 = 0x0800;
	private const ushort Arp = 0x0806;

	private static readonly byte[] Mac = [0x02, 0, 0, 0, 0, 1];
	private static readonly byte[] Address = [10, 248, 0, 1];

	private readonly Ethernet _ethernet;
	private readonly UdpClient[] _senders;
	private readonly List<UdpClient> _listeners = [];
	private readonly HashSet<IPEndPoint> _own = [];
	private readonly ConcurrentQueue<byte[]> _arrived = new();
	private readonly CancellationTokenSource _closed = new();
	private readonly Tftp _files;

	//Datagrams that went to the network, that came from it, and those of the board's that had nowhere to go.
	public long Sent { get; private set; }
	public long Received { get; private set; }
	public long Unsent { get; private set; }

	public int Groups => _listeners.Count;

	//interfaces are the ones to hear the vehicle's groups on, and dstIf the ones to send out; gen is what ctrlgen made for the vehicle, or for several, whose services say what the groups are; and files is the folder to serve, or null.
	public HostNetwork(Ethernet ethernet, IReadOnlyList<string> interfaces, IReadOnlyList<string> dstIf, string gen, string files = null)
	{
		_ethernet = ethernet;
		if (files != null)
			_files = new Tftp(name => Path.GetFileName(name) == name && File.Exists(Path.Combine(files, name)) ? File.ReadAllBytes(Path.Combine(files, name)) : null);
		_senders = [.. dstIf.Select(Multicast.Sender)];
		foreach (UdpClient sender in _senders)
		{
			sender.Client.Bind(new IPEndPoint(IPAddress.Any, 0));
			_own.Add(new IPEndPoint(IPAddress.Any, ((IPEndPoint)sender.Client.LocalEndPoint).Port));
		}
		foreach ((IPAddress group, int port) in ServicesOf(gen))
		{
			UdpClient listener = Multicast.Listener(group, port, interfaces);
			_listeners.Add(listener);
			_ = Listen(listener, group, port);
		}
		ethernet.Sent += Take;
	}

	[GeneratedRegex(@"ipv4_addr_t\((\d+), (\d+), (\d+), (\d+)\), (\d+)")]
	private static partial Regex Endpoint();

	//Each once, though every vehicle has a copy of those of its company.
	private static IEnumerable<(IPAddress, int)> ServicesOf(string gen) => Directory.EnumerateFiles(gen, "*_svc.h", SearchOption.AllDirectories)
		.SelectMany(path => Endpoint().Matches(File.ReadAllText(path)))
		.Select(match => (IPAddress.Parse($"{match.Groups[1]}.{match.Groups[2]}.{match.Groups[3]}.{match.Groups[4]}"), int.Parse(match.Groups[5].Value))).Distinct();

	private async Task Listen(UdpClient listener, IPAddress group, int port)
	{
		byte[] to = group.GetAddressBytes();
		while (!_closed.IsCancellationRequested)
		{
			UdpReceiveResult datagram;
			try
			{
				datagram = await listener.ReceiveAsync(_closed.Token);
			}
			catch (Exception stop) when (stop is OperationCanceledException or ObjectDisposedException)
			{
				return;
			}
			catch (SocketException)
			{
				continue;
			}
			//What the board sent comes back to this computer's own listeners.
			if (_own.Contains(new IPEndPoint(IPAddress.Any, datagram.RemoteEndPoint.Port)))
				continue;
			_arrived.Enqueue(Frame([0x01, 0, 0x5E, (byte)(to[1] & 0x7F), to[2], to[3]], to, (ushort)datagram.RemoteEndPoint.Port, (ushort)port, datagram.Buffer));
		}
	}

	//Gives the board what came since the last time. The machine is not for more than one thread, so its own loop calls this.
	public void Deliver()
	{
		while (_arrived.TryDequeue(out byte[] frame))
		{
			_ethernet.Receive(frame);
			Received++;
		}
	}

	private void Take(byte[] frame, long time)
	{
		int type = frame[12] << 8 | frame[13];
		if (type == Arp && frame[21] == 1 && frame.AsSpan(38, 4).SequenceEqual(Address))
		{
			byte[] sender = frame[22..32];
			_ethernet.Receive([.. frame[6..12], .. Mac, 0x08, 0x06, 0, 1, 8, 0, 6, 4, 0, 2, .. Mac, .. Address, .. sender]);
			return;
		}
		if (_files != null && type == Ipv4 && frame[23] == 17 && frame.AsSpan(30, 4).SequenceEqual(Address))
		{
			int udp = 14 + (frame[14] & 15) * 4;
			(ushort from, byte[] packet) = _files.Take((ushort)(frame[udp + 2] << 8 | frame[udp + 3]), frame.AsSpan(udp + 8, (frame[udp + 4] << 8 | frame[udp + 5]) - 8));
			if (packet != null)
				_ethernet.Receive(Frame(frame[6..12], frame[26..30], from, (ushort)(frame[udp] << 8 | frame[udp + 1]), packet));
			return;
		}
		if (type != Ipv4 || frame[23] != 17 || (frame[30] & 0xF0) != 0xE0)
		{
			if (type == Ipv4)
				Unsent++;
			return;
		}
		int header = 14 + (frame[14] & 15) * 4;
		int length = (frame[header + 4] << 8 | frame[header + 5]) - 8;
		IPEndPoint to = new(new IPAddress(frame.AsSpan(30, 4)), frame[header + 2] << 8 | frame[header + 3]);
		foreach (UdpClient sender in _senders)
			try
			{
				sender.Send(frame.AsSpan(header + 8, length), to);
				Sent++;
			}
			catch (SocketException)
			{
				Unsent++;
			}
	}

	private static byte[] Frame(byte[] mac, byte[] address, ushort from, ushort port, byte[] data)
	{
		int length = 28 + data.Length;
		byte[] ip = [0x45, 0, (byte)(length >> 8), (byte)length, 0, 0, 0, 0, 1, 17, 0, 0, .. Address, .. address];
		uint sum = 0;
		for (int i = 0; i < ip.Length; i += 2)
			sum += (uint)(ip[i] << 8 | ip[i + 1]);
		while (sum >> 16 != 0)
			sum = (sum & 0xFFFF) + (sum >> 16);
		ip[10] = (byte)(~sum >> 8);
		ip[11] = (byte)~sum;
		int udp = data.Length + 8;
		return
		[
			.. mac, .. Mac, 0x08, 0x00, .. ip,
			(byte)(from >> 8), (byte)from, (byte)(port >> 8), (byte)port, (byte)(udp >> 8), (byte)udp, 0, 0, .. data
		];
	}

	public void Dispose()
	{
		_closed.Cancel();
		_ethernet.Sent -= Take;
		foreach (UdpClient listener in _listeners)
			listener.Dispose();
		foreach (UdpClient sender in _senders)
			sender.Dispose();
		_closed.Dispose();
	}
}
