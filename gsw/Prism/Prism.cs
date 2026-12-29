using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using Common;
using TypeCode = Common.TypeCode;

namespace Prism;

public class Prism : App, IDisposable
{
	private static readonly long Period = Time.Hz_10;

	private static readonly int General = Services.All.ToList().IndexOf(Services.General);

	//What prism1 reports: its cycle, its console, the datagrams it hears, and the pages watching.
	private static readonly TelemetryDevice[] Devices =
	[
		new("cycle.time", TypeCode.i64),
		new("cycle.count", TypeCode.u64),
		new("cycle.skipped", TypeCode.u32),
		new("cycle.duration", TypeCode.u64),
		new("app.uptime", TypeCode.u32),
		new("console.written", TypeCode.u64),
		new("console.dropped", TypeCode.u32),
		new("rx.count", TypeCode.u32),
		new("web.clients", TypeCode.u32)
	];

	private readonly Blackboard _blackboard = new();
	private readonly BlackboardBuilder _builder;
	private readonly MulticastReceiver _receiver;
	private readonly NodeTable _table = new();
	private readonly FrameDecoder _decoder;
	private readonly CommandSender _commands;
	private readonly WebServer _web;
	private readonly TelemetrySender _sender;
	private readonly ConsoleSender _console;

	//interfaces are the ones Prism joins the vehicle's multicast on, and sends its commands out; with none, both go by this computer's routes.
	public Prism(IReadOnlyList<string> interfaces, int port) : base(Period)
	{
		//First, so all Prism prints from here on is its console too; it goes straight to its decoder, as frames off General.
		_console = new ConsoleSender((ushort)NodeIds.prism1, Own);
		_builder = new BlackboardBuilder(_blackboard);
		_receiver = new MulticastReceiver(Services.All, interfaces);
		_decoder = new FrameDecoder(_table);
		_commands = new CommandSender(interfaces);
		_web = new WebServer(port, Path.Combine(AppContext.BaseDirectory, "wwwroot"), _commands.Send);
		//Its own telemetry goes straight to its decoder, as frames off General.
		_sender = new TelemetrySender((ushort)NodeIds.prism1, Period, Devices, Own);
	}

	//A frame of Prism's own, which its page shows as it does a node's.
	private void Own(byte[] frame) => _decoder.Take(General, DateTime.UtcNow, frame);

	public override bool Init()
	{
		base.Init(_builder);
		_receiver.Init(_builder);
		_web.Init(_builder);
		_console.Init(_builder);
		_sender.Init(_builder);
		return true;
	}

	public override void Dispatch(long time)
	{
		while (_receiver.TryTake(out Datagram datagram))
			_decoder.Take(datagram.Service, DateTime.UnixEpoch.AddTicks(datagram.Arrival / 100), datagram.Data);

		_receiver.Dispatch();
		_web.Dispatch();
		_console.Dispatch(time);
		_sender.Dispatch(time);

		WsUpdate update = _table.Take();
		if (_web.Watched)
			_web.Broadcast(JsonSerializer.SerializeToUtf8Bytes(update, WsJson.Default.WsUpdate));
	}

	public void Dispose()
	{
		_receiver.Dispose();
		_web.Dispose();
		_commands.Dispose();
	}
}
