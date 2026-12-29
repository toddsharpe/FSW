using System;
using System.CommandLine;
using System.CommandLine.Parsing;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using Common;

namespace Prism
{
	public static class Program
	{
		//The port the page and its websocket are served on.
		private const int Port = 8060;

		public static async Task<int> Main(string[] args)
		{
			Console.WriteLine("Control: Prism");

			Option<string[]> interfaces = new("--interfaces")
			{
				Description = "The interfaces to join the nodes' multicast on and send them commands out, with commas or spaces between; the one this computer routes multicast to when left out",
				HelpName = "eth0,wlan0",
				AllowMultipleArgumentsPerToken = true
			};

			RootCommand root = new($"Shows the vehicle's devices and consoles, heard off its multicast, and commands its nodes, on http://localhost:{Port}/.")
			{
				interfaces
			};
			root.SetAction(parsed => Task.FromResult(Run(parsed.GetValue(interfaces) ?? [])));
			return await Invoke(root, args);
		}

		private static async Task<int> Invoke(RootCommand root, string[] args)
		{
			ParseResult parsed = root.Parse(args, new ParserConfiguration { ResponseFileTokenReplacer = null });
			if (parsed.Errors.Count > 0)
			{
				foreach (ParseError error in parsed.Errors)
					Console.Error.WriteLine($"Prism: {error.Message}");
				Console.Error.WriteLine("Prism: see Prism --help");
				return 2;
			}
			return await parsed.InvokeAsync(new InvocationConfiguration { ProcessTerminationTimeout = null });
		}

		private static int Run(string[] named)
		{
			string[] interfaces;
			Prism app;
			try
			{
				interfaces = [.. named.SelectMany(i => i.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)).Distinct()];
				if (named.Length > 0 && interfaces.Length == 0)
					throw new ArgumentException($"'{string.Join(" ", named)}' names no interface");
				app = new Prism(interfaces, Port);
			}
			catch (Exception ex) when (ex is ArgumentException or IOException)
			{
				Console.Error.WriteLine($"Prism: {ex.Message}");
				return 1;
			}

			using (app)
			{
				Console.CancelKeyPress += (_, e) => { e.Cancel = true; app.Stop(); };
				using PosixSignalRegistration term = PosixSignalRegistration.Create(PosixSignal.SIGTERM, ctx => { ctx.Cancel = true; app.Stop(); });

				foreach (Service service in Services.All)
					Console.WriteLine($"Prism: hearing {service.Name}, {service.MulticastIp}:{service.port}, {(interfaces.Length > 0 ? $"on {string.Join(", ", interfaces)}" : $"where this computer routes it: ip route get {service.MulticastIp}")}");
				Console.WriteLine($"Prism: serving http://localhost:{Port}/");
				Console.WriteLine($"Prism: its own telemetry shows as {NodeIds.prism1}, node {(ushort)NodeIds.prism1}");

				app.Init();
				app.Run();
			}
			return 0;
		}
	}
}
