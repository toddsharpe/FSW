using System;
using System.Collections.Generic;
using System.CommandLine;
using System.CommandLine.Parsing;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net.Sockets;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using Common;

namespace Synth;

//Runs a board's programs on Synth, as they are flashed to it, with what they print on this terminal and its Ethernet on this computer's network.
public static class Program
{
	//How long the chip runs before this computer's clock and network are looked at.
	private const long Turn = Time.Millisecond;

	public static int Main(string[] args)
	{
		Argument<string> m7 = new("m7") { Description = "The Cortex-M7's program, an ELF as the board's Makefile links it, or none with --boot", Arity = ArgumentArity.ZeroOrOne };
		Argument<string> m4 = new("m4") { Description = "The Cortex-M4's program, or none to leave it held", Arity = ArgumentArity.ZeroOrOne };
		Option<string> boot = new("--boot") { Description = "Run the boot chain, from the folder the board's Makefile leaves it in: the bootrom, the bootloader in its three slots, and the app", HelpName = "dir" };
		Option<string> tftp = new("--tftp") { Description = "The folder the bootloader is served images from, --boot's when left out", HelpName = "dir" };
		Option<string> chip = new("--chip") { Description = "The chip: stm32h755, stm32h743 or stm32h753", HelpName = "name", DefaultValueFactory = _ => "stm32h755" };
		chip.AcceptOnlyFromAmong([.. Stm32H7.All.Select(i => i.Name.ToLowerInvariant())]);
		Option<NodeIds> node = new("--node") { Description = "The node the M7 is, set on the board's id pins: a name or 0 to 15, pyro1 when left out", HelpName = "node", CustomParser = Node };
		Option<double> time = new("--time") { Description = "Stop after this many seconds of the chip's time, and not only at Ctrl-C", HelpName = "seconds" };
		Option<bool> fast = new("--fast") { Description = "Run as fast as this computer can, and not at the chip's pace" };
		Option<bool> noNet = new("--no-net") { Description = "Leave the board's cable out" };
		Option<string[]> interfaces = Interfaces("--interfaces", "The interfaces to hear the vehicle's multicast on");
		Option<string[]> dstIf = Interfaces("--dst_if", "The interfaces to send the board's multicast out");
		Option<string> gen = new("--gen") { Description = "ctrlgen's folder for the vehicle, or for several, whose services give the groups to join", HelpName = "dir", DefaultValueFactory = _ => Generated() };
		Option<bool> skipWaits = new("--skip_waits") { Description = "Skip through the programs' waits, and not run every turn of them" };
		Option<bool> interpret = new("--interpret") { Description = "Interpret the programs, and not translate them to this computer's instructions: the same, and slower" };

		RootCommand root = new("Runs STM32H7 programs without the board.") { m7, m4, boot, tftp, chip, node, time, fast, noNet, interfaces, dstIf, gen, skipWaits, interpret };
		root.SetAction(parsed => Run(Stm32H7.All.First(i => i.Name.Equals(parsed.GetValue(chip), StringComparison.OrdinalIgnoreCase)), parsed.GetValue(m7), parsed.GetValue(m4), parsed.GetValue(boot), parsed.GetValue(tftp), parsed.GetValue(node), parsed.GetValue(time), parsed.GetValue(fast), parsed.GetValue(noNet) ? null : (parsed.GetValue(interfaces), parsed.GetValue(dstIf), parsed.GetValue(gen)), parsed.GetValue(skipWaits), parsed.GetValue(interpret)));

		root.Validators.Add(parsed =>
		{
			if ((parsed.GetValue(m7) == null) == (parsed.GetValue(boot) == null))
				parsed.AddError("give the M7's program, or --boot and a folder");
		});

		ParseResult result = root.Parse(args, new ParserConfiguration { ResponseFileTokenReplacer = null });
		if (result.Errors.Count == 0)
			return result.Invoke(new InvocationConfiguration { ProcessTerminationTimeout = null });
		foreach (ParseError error in result.Errors)
			Console.Error.WriteLine($"synth: {error.Message}");
		Console.Error.WriteLine("synth: see synth --help");
		return 2;
	}

	//Every nighthawk vehicle's, in the build folder this program is in, wherever it is run from.
	private static string Generated()
	{
		const string nighthawk = "gen/nighthawk";
		for (DirectoryInfo at = new(AppContext.BaseDirectory); at != null; at = at.Parent)
			if (Directory.Exists(Path.Combine(at.FullName, nighthawk)))
				return Path.Combine(at.FullName, nighthawk);
		return $"build/{nighthawk}";
	}

	private static NodeIds Node(ArgumentResult parsed)
	{
		if (Enum.TryParse(parsed.Tokens[0].Value, true, out NodeIds node) && (ushort)node < 16)
			return node;
		parsed.AddError($"--node takes {string.Join(", ", Enum.GetNames<NodeIds>())}, or 0 to 15");
		return default;
	}

	private static Option<string[]> Interfaces(string name, string description) => new(name)
	{
		Description = description + ", the loopback when left out",
		HelpName = "names",
		AllowMultipleArgumentsPerToken = true,
		DefaultValueFactory = _ => [Multicast.Loopback()]
	};

	private static int Run(Chip chip, string m7, string m4, string boot, string tftp, NodeIds node, double time, bool fast, (string[] Interfaces, string[] DstIf, string Gen)? net, bool skipWaits, bool interpret)
	{
		Nucleo board = new(chip) { Node = (ushort)node };
		Machine machine = board.Machine;
		StringBuilder line = new();
		board.Printed += text =>
		{
			line.Append(text);
			if (text[^1] != '\n')
				return;
			Console.Write(line);
			line.Clear();
		};
		machine.Violated += violation => Console.WriteLine($"synth: {violation}");
		machine.ChipReset += cause => Console.WriteLine($"synth: {cause} reset the chip at {Time.Format(machine.Now)}");
		machine.Faulted += (core, fault) => Console.WriteLine($"synth: {core.Name} at {Time.Format(machine.Now)}, {core.Where}: {fault.Message}");

		HostNetwork network = null;
		try
		{
			if (boot != null)
				board.Boot(boot);
			else
				board.Load(new Image(m7), m4 == null ? null : new Image(m4), skipWaits);
			if (interpret)
				machine.Interpret();
			board.Phy.Plugged = net != null;
			if (net is { } on)
			{
				network = new HostNetwork(board.Ethernet, on.Interfaces, on.DstIf, on.Gen, tftp ?? boot);
				Console.WriteLine($"synth: {machine.Chip.Name}, its Ethernet on {string.Join(", ", on.DstIf)} with {network.Groups} of the vehicle's groups");
			}
		}
		catch (Exception wrong) when (wrong is IOException or InvalidDataException or ArgumentException or SocketException or UnauthorizedAccessException)
		{
			Console.Error.WriteLine($"synth: {wrong.Message}");
			return 1;
		}

		using CancellationTokenSource stop = new();
		void Stop(PosixSignalContext signal)
		{
			signal.Cancel = true;
			stop.Cancel();
		}
		using PosixSignalRegistration interrupt = PosixSignalRegistration.Create(PosixSignal.SIGINT, Stop);
		using PosixSignalRegistration terminate = PosixSignalRegistration.Create(PosixSignal.SIGTERM, Stop);

		using (network)
			return Turns(machine, network, time > 0 ? (long)(time * Time.Second) : long.MaxValue, fast, stop.Token);
	}

	private static int Turns(Machine machine, HostNetwork network, long end, bool fast, CancellationToken stop)
	{
		Stopwatch watch = Stopwatch.StartNew();
		//How far this computer's clock is taken to be ahead: what it could not keep up with is let go.
		long lost = 0;
		int code = 0;
		try
		{
			while (machine.Now < end && !stop.IsCancellationRequested)
			{
				network?.Deliver();
				machine.Run(Math.Min(end, machine.Now + Turn));
				if (fast)
					continue;
				long ahead = machine.Now + lost - watch.Elapsed.Ticks * (Time.Second / TimeSpan.TicksPerSecond);
				if (ahead > Turn)
					Thread.Sleep((int)(ahead / Time.Millisecond));
				else if (ahead < -100 * Time.Millisecond)
				{
					if (lost == 0)
						Console.WriteLine($"synth: at {Time.Format(machine.Now)} this computer fell behind the chip's pace, and the chip runs slow from here");
					lost -= ahead;
				}
			}
		}
		catch (NotModeled what)
		{
			Console.WriteLine($"synth: stopped at {Time.Format(machine.Now)}: {what.Message}");
			foreach (Core core in machine.Cores)
				if (core.On)
					Console.WriteLine($"synth: {core.Name} is at {core.Where}");
			code = 1;
		}
		double took = watch.Elapsed.TotalSeconds;
		Console.WriteLine($"synth: ran {Time.Format(machine.Now)} in {took:0.00} s, with {machine.Violations.Count} of the chip's rules broken");
		if (lost > 0)
			Console.WriteLine($"synth: it fell {Time.Format(lost)} behind the chip's pace in all");
		if (network != null)
			Console.WriteLine($"synth: {network.Sent} datagrams out, {network.Received} in");
		return code;
	}
}
