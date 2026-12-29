using System.Collections.Generic;
using System.Net;

namespace Common;

public sealed record Service(string Name, IPAddress MulticastIp, int port);

public static class Services
{
	//The services Prism hears, as src/nighthawk/svc/general_svc.yaml states them: general carries every node's telemetry and console, whatever its vehicle.
	public static readonly Service General = new("General", IPAddress.Parse("239.1.1.1"), 9000);

	public static readonly IReadOnlyList<Service> All = [General];

	//Where each node takes its commands: a copy of the cmd_ services in each vehicle's src/nighthawk/<vehicle>/svc/services_svc.yaml, to be changed with them. Nodes of one kind share a service, and a frame's node id says which it is for.
	public static readonly IReadOnlyDictionary<NodeIds, Service> Commands = new Dictionary<NodeIds, Service>
	{
		[NodeIds.pyro1] = new("cmd_pyro", IPAddress.Parse("239.255.60.1"), 47601),
		[NodeIds.pyro_co1] = new("cmd_pyro_co", IPAddress.Parse("239.255.60.2"), 47602),
		[NodeIds.fc1] = new("cmd_fc", IPAddress.Parse("239.255.60.4"), 47604),
		[NodeIds.fc_gnc1] = new("cmd_fc_gnc", IPAddress.Parse("239.255.60.5"), 47605),
		[NodeIds.motor1] = new("cmd_motor", IPAddress.Parse("239.255.60.6"), 47606),
		[NodeIds.motor2] = new("cmd_motor", IPAddress.Parse("239.255.60.6"), 47606),
		[NodeIds.pad1] = new("cmd_pad", IPAddress.Parse("239.255.60.7"), 47607)
	};
}
