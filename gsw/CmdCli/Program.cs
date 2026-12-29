using System;
using System.CommandLine;
using System.CommandLine.Parsing;
using System.Diagnostics;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Threading.Tasks;
using Common;
using TypeCode = Common.TypeCode;

namespace CmdCli
{
	//CmdCli --node 0 --command count_override --type bool --value true --service 239.255.60.1:47601: one command frame, sent to the node's commands service out --dst_if.
	public static class Program
	{
		public static async Task<int> Main(string[] args)
		{
			Console.WriteLine("Control: CmdCli");

			Option<string> dstIf = new("--dst_if")
			{
				Description = "The interface to send the command out, one the node joins on by its --interfaces; the loopback when left out",
				HelpName = "eth0",
				DefaultValueFactory = _ => Multicast.Loopback()
			};
			Option<IPEndPoint> service = new("--service")
			{
				Description = "The multicast group and port of the node's commands service, as its node_commands.txt lists it",
				HelpName = "group:port",
				Required = true,
				CustomParser = ParseService
			};
			Option<ushort> node = new("--node")
			{
				Description = "The node's id: its place among the members of the model's node_id enum, as node_ids.txt lists it",
				HelpName = "id",
				Required = true
			};
			Option<string> command = new("--command")
			{
				Description = "The command's name, as node_commands.txt lists it, such as count_override",
				HelpName = "name",
				Required = true
			};
			Option<TypeCode> type = new("--type")
			{
				Description = $"The command's type: {string.Join(", ", Enum.GetValues<TypeCode>().Select(TypeCodes.GetTypeName))}; an enum command is a u32, its member's ordinal",
				HelpName = "type",
				Required = true,
				CustomParser = ParseType
			};
			Option<string> value = new("--value")
			{
				Description = "The value, as its type reads it: true, 3, 0x1f, -1.5",
				Required = true
			};
			Option<uint> serial = new("--serial")
			{
				Description = "The vehicle's serial, which every frame carries",
				DefaultValueFactory = _ => Frame.Serial
			};
			Option<ushort> sequence = new("--sequence")
			{
				Description = "The frame's place among the commands its sender has sent",
				DefaultValueFactory = _ => 0
			};

			RootCommand root = new("Sends one command to a node's commands service.")
			{
				dstIf,
				service,
				node,
				command,
				type,
				value,
				serial,
				sequence
			};
			root.SetAction(parsed => Task.FromResult(Run(
				parsed.GetValue(dstIf),
				parsed.GetValue(service),
				parsed.GetValue(node),
				parsed.GetValue(command),
				parsed.GetValue(type),
				parsed.GetValue(value),
				parsed.GetValue(serial),
				parsed.GetValue(sequence))));

			//A command line the parser refuses goes to stderr with exit code 2, as every ground tool does.
			ParseResult result = root.Parse(args, new ParserConfiguration { ResponseFileTokenReplacer = null });
			if (result.Errors.Count > 0)
			{
				foreach (ParseError error in result.Errors)
					Console.Error.WriteLine($"CmdCli: {error.Message}");
				Console.Error.WriteLine("CmdCli: see CmdCli --help");
				return 2;
			}
			return await result.InvokeAsync(new InvocationConfiguration { ProcessTerminationTimeout = null });
		}

		private static int Run(string dstIf, IPEndPoint service, ushort node, string command, TypeCode type, string text, uint serial, ushort sequence)
		{
			/*
			 * Step 1: Read the value as its type.
			 */
			byte[] bytes = CommandFrame.Value(type, text, out string refusal);
			if (bytes == null)
			{
				Console.Error.WriteLine($"CmdCli: --value '{text}' {refusal}");
				return 2;
			}

			ulong hash;
			try
			{
				hash = CommandFrame.Hash(command);
			}
			catch (ArgumentException ex)
			{
				Console.Error.WriteLine($"CmdCli: --command {ex.Message}");
				return 2;
			}

			/*
			 * Step 2: Build the frame, stamped with the host's monotonic clock as command.py stamps it; a node checks no command's timestamp.
			 */
			long timestamp = Stopwatch.GetElapsedTime(0).Ticks * 100;
			byte[] frame = CommandFrame.Encode(node, hash, type, bytes, timestamp, serial, sequence);
			string what = $"{command} = {text} ({TypeCodes.GetTypeName(type)}) for node {node} to {service}";

			/*
			 * Step 3: Send it.
			 */
			try
			{
				using UdpClient sender = Multicast.Sender(dstIf);
				sender.Send(frame, frame.Length, service);
			}
			catch (Exception ex) when (ex is ArgumentException or SocketException)
			{
				Console.Error.WriteLine($"CmdCli: {what}: {ex.Message}");
				return 1;
			}

			Console.WriteLine($"CmdCli: {what}, out {dstIf}");
			return 0;
		}

		//The commands service: an IPv4 multicast group and a port, as a node joins it.
		private static IPEndPoint ParseService(ArgumentResult result)
		{
			string token = result.Tokens[0].Value;
			if (!IPEndPoint.TryParse(token, out IPEndPoint endpoint) || endpoint.AddressFamily != AddressFamily.InterNetwork || endpoint.Port == 0 || token.Split('.').Length != 4)
			{
				result.AddError($"--service '{token}' is not group:port, as 239.255.60.1:47601");
				return null;
			}
			byte first = endpoint.Address.GetAddressBytes()[0];
			if (first < 224 || first > 239)
			{
				result.AddError($"--service '{token}' is not a multicast group, 224.0.0.0 to 239.255.255.255");
				return null;
			}
			return endpoint;
		}

		//A type by the name a frame's schema gives it, bool rather than the enum's bool_.
		private static TypeCode ParseType(ArgumentResult result)
		{
			string token = result.Tokens[0].Value;
			if (TypeCodes.TryParse(token, out TypeCode code))
				return code;
			result.AddError($"--type takes {string.Join(", ", Enum.GetValues<TypeCode>().Select(TypeCodes.GetTypeName))}, not '{token}'");
			return default;
		}
	}
}
