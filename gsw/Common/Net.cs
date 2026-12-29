using System;
using System.Collections.Generic;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;

namespace Common;

//Multicast on the interfaces named: --interfaces are the ones a listener joins on, and --dst_if the one a sender sends out, as the Linux platform takes them.
public static class Multicast
{
	//The interface when none is named: what goes out the loopback stays on this computer.
	public static string Loopback()
	{
		foreach (NetworkInterface nic in NetworkInterface.GetAllNetworkInterfaces())
			if (nic.NetworkInterfaceType == NetworkInterfaceType.Loopback)
				return nic.Name;
		throw new ArgumentException("this computer has no loopback interface");
	}

	//A name the OS does not list is an error at start, not a silent miss.
	private static IPInterfaceProperties Named(string name)
	{
		foreach (NetworkInterface nic in NetworkInterface.GetAllNetworkInterfaces())
			if (nic.Name == name)
				return nic.GetIPProperties();
		throw new ArgumentException($"no interface named '{name}'");
	}

	//An interface's first IPv4 address, or 0.0.0.0 when it has none.
	private static IPAddress AddressOf(IPInterfaceProperties at)
	{
		foreach (UnicastIPAddressInformation unicast in at.UnicastAddresses)
			if (unicast.Address.AddressFamily == AddressFamily.InterNetwork)
				return unicast.Address;
		return IPAddress.Any;
	}

	//A socket on the group's port, sharing it, that hears the group only from the interfaces named, or, with none, from the one this computer routes it to.
	public static UdpClient Listener(IPAddress group, int port, IReadOnlyList<string> interfaces)
	{
		UdpClient socket = new UdpClient();
		socket.ExclusiveAddressUse = false;
		socket.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
		//On Linux .NET sets SO_REUSEPORT with it, and the kernel then shares a port's multicast between the sockets by hash instead of giving each what it joined: two Prisms would each hear half the bus.
		if (OperatingSystem.IsLinux())
			socket.Client.SetRawSocketOption(SolSocket, SoReusePort, new byte[4]);
		socket.Client.Bind(new IPEndPoint(IPAddress.Any, port));
		if (interfaces.Count == 0)
			socket.JoinMulticastGroup(group);
		foreach (string name in interfaces)
		{
			IPInterfaceProperties at = Named(name);
			if (OperatingSystem.IsLinux())
				socket.Client.SetRawSocketOption(IpProtoIp, IpAddMembership, Mreqn(group, at));
			else
				socket.JoinMulticastGroup(group, AddressOf(at));
		}
		//Linux hands a socket a group's traffic from every interface unless told otherwise.
		if (OperatingSystem.IsLinux())
			socket.Client.SetRawSocketOption(IpProtoIp, IpMulticastAll, new byte[4]);
		return socket;
	}

	//A socket whose multicast leaves by the interface named, or, with none, by the one this computer routes each group to, at one hop, as every sender on the bus, and looped back, so a listener on this computer that joined on that interface hears it too.
	public static UdpClient Sender(string name)
	{
		IPInterfaceProperties at = name == null ? null : Named(name);
		UdpClient client = new UdpClient();
		try
		{
			//Linux takes the index, so an interface with no IPv4 address of its own carries it too, and the address to send from, without which the loopback's frames would carry another interface's.
			if (at != null && OperatingSystem.IsLinux())
				client.Client.SetRawSocketOption(IpProtoIp, IpMulticastIf, Mreqn(IPAddress.Any, at));
			else if (at != null)
				client.Client.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.MulticastInterface, AddressOf(at).GetAddressBytes());
			client.Client.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.MulticastTimeToLive, 1);
			client.Client.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.MulticastLoopback, true);
			return client;
		}
		catch
		{
			client.Dispose();
			throw;
		}
	}

	//SOL_SOCKET, SO_REUSEPORT, IPPROTO_IP, IP_MULTICAST_IF, IP_ADD_MEMBERSHIP and IP_MULTICAST_ALL from the Linux headers, which .NET does not name or does not pass through whole.
	private const int SolSocket = 1;
	private const int SoReusePort = 15;
	private const int IpProtoIp = 0;
	private const int IpMulticastIf = 32;
	private const int IpAddMembership = 35;
	private const int IpMulticastAll = 49;

	//struct ip_mreqn: the group, the interface's address, and its index, which is what Linux goes by.
	private static byte[] Mreqn(IPAddress group, IPInterfaceProperties at)
	{
		byte[] request = new byte[12];
		group.GetAddressBytes().CopyTo(request, 0);
		AddressOf(at).GetAddressBytes().CopyTo(request, 4);
		BitConverter.GetBytes(at.GetIPv4Properties().Index).CopyTo(request, 8);
		return request;
	}
}
