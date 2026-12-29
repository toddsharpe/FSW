using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Net.Sockets;
using System.Threading;
using Common;

namespace Prism;

//A datagram off the bus: the service it came on, by its place in Services.All, and when Prism heard it, nanoseconds since the Unix epoch.
public sealed record Datagram(int Service, long Arrival, byte[] Data);

//What Prism hears of the vehicle: every service's multicast, joined on the interfaces named, or where this computer routes it. A thread per service stamps each datagram as it comes, and the cycle takes them in the order they came.
public sealed class MulticastReceiver : IDisposable
{
	private const int MaxDatagram = 65507;

	private readonly IReadOnlyList<Service> _services;
	private readonly UdpClient[] _sockets;
	private readonly ConcurrentQueue<Datagram> _received = new();
	private readonly CancellationTokenSource _closing = new();
	private long _count;

	private Token<uint> _countToken;
	private BlackboardView _view;

	public MulticastReceiver(IReadOnlyList<Service> services, IReadOnlyList<string> interfaces)
	{
		_services = services;
		_sockets = new UdpClient[services.Count];
		for (int at = 0; at < services.Count; at++)
		{
			Service service = services[at];
			try
			{
				_sockets[at] = Multicast.Listener(service.MulticastIp, service.port, interfaces);
			}
			catch (SocketException ex)
			{
				throw new IOException($"{service.Name} at {service.MulticastIp}:{service.port}: {ex.Message}", ex);
			}
		}
	}

	public void Init(BlackboardBuilder blackboard)
	{
		_countToken = blackboard.Add<uint>("rx.count");
		_view = blackboard.View();

		for (int at = 0; at < _sockets.Length; at++)
		{
			int service = at;
			new Thread(() => Listen(service)) { IsBackground = true, Name = $"Rx {_services[service].Name}" }.Start();
		}
	}

	public void Dispatch()
	{
		_view.Set(_countToken, (uint)Interlocked.Read(ref _count));
	}

	public bool TryTake(out Datagram datagram) => _received.TryDequeue(out datagram);

	private void Listen(int service)
	{
		Socket socket = _sockets[service].Client;
		byte[] buffer = new byte[MaxDatagram];
		while (true)
		{
			int length;
			try
			{
				length = socket.Receive(buffer);
			}
			catch (Exception) when (_closing.IsCancellationRequested)
			{
				return;
			}
			_received.Enqueue(new Datagram(service, Time.Now(), buffer.AsSpan(0, length).ToArray()));
			Interlocked.Increment(ref _count);
		}
	}

	public void Dispose()
	{
		_closing.Cancel();
		foreach (UdpClient socket in _sockets)
			socket.Dispose();
	}
}
