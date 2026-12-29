using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using Common;
using TypeCode = Common.TypeCode;

namespace Prism;

//The page's commands to the vehicle: each one frame, sent to its node's commands service out every interface Prism hears the vehicle on. A command sets a field, so a node that hears it twice is no different.
public sealed class CommandSender : IDisposable
{
	private readonly IReadOnlyList<string> _interfaces;
	private readonly UdpClient[] _sockets;
	private int _sent;

	public CommandSender(IReadOnlyList<string> interfaces)
	{
		//With none named, one socket, whose commands go where this computer routes them.
		_interfaces = interfaces.Count > 0 ? interfaces : [null];
		_sockets = new UdpClient[_interfaces.Count];
		for (int at = 0; at < _sockets.Length; at++)
		{
			try
			{
				_sockets[at] = Multicast.Sender(_interfaces[at]);
			}
			catch (SocketException ex)
			{
				throw new IOException($"commands out {_interfaces[at] ?? "the route"}: {ex.Message}", ex);
			}
		}
	}

	//Sends a command, or says why it was not sent; null once it went. No node answers one: its commands.rx_valid counts those it took.
	public string Send(WsCommand command)
	{
		if (!Enum.TryParse(command.Node, out NodeIds node) || !Services.Commands.TryGetValue(node, out Service service))
			return $"{command.Node} takes no commands";
		if (string.IsNullOrEmpty(command.Command))
			return "no command named";
		if (!TypeCodes.TryParse(command.Type, out TypeCode type))
			return $"'{command.Type}' is not a type";

		byte[] value = CommandFrame.Value(type, command.Value ?? "", out string refusal);
		if (value == null)
			return $"'{command.Value}' {refusal}";

		ulong hash;
		try
		{
			hash = CommandFrame.Hash(command.Command);
		}
		catch (ArgumentException ex)
		{
			return ex.Message;
		}

		//Stamped with the host's monotonic clock, as CmdCli's are; a node checks no command's timestamp.
		long timestamp = Stopwatch.GetElapsedTime(0).Ticks * 100;
		ushort sequence = (ushort)(Interlocked.Increment(ref _sent) - 1);
		byte[] frame = CommandFrame.Encode((ushort)node, hash, type, value, timestamp, Frame.Serial, sequence);

		List<string> failed = [];
		for (int at = 0; at < _sockets.Length; at++)
		{
			try
			{
				_sockets[at].Send(frame, frame.Length, new IPEndPoint(service.MulticastIp, service.port));
			}
			catch (SocketException ex)
			{
				failed.Add($"{_interfaces[at] ?? "the route"}: {ex.Message}");
			}
		}
		return failed.Count == 0 ? null : string.Join("; ", failed);
	}

	public void Dispose()
	{
		foreach (UdpClient socket in _sockets)
			socket.Dispose();
	}
}
