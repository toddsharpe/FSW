#include "net/IPv4.h"
#include "net/Ethernet.h"
#include "net/Icmp.h"
#include "net/NetIf.h"
#include "net/Udp.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"

namespace Net::IPv4
{
	static constexpr uint16_t FRAGMENTED = 0x3FFF;

	static bool Read(NetIf& net_if, Packet& packet, ipv4_hdr_t& ip_hdr)
	{
		if (packet.Length() < IPV4_HDR_SIZE)
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		ip_hdr =
		{
			.ihl_version = deser.ReadU8(),
			.dscp = deser.ReadU8(),
			.length = deser.ReadU16(),
			.id = deser.ReadU16(),
			.fragment_flags = deser.ReadU16(),
			.ttl = deser.ReadU8(),
			.proto = deser.ReadU8(),
			.checksum = deser.ReadU16(),
			.src = FromPacked(deser.ReadU32()),
			.dst = FromPacked(deser.ReadU32()),
		};

		if (ip_hdr.ihl_version != 0x45 || !ChecksumValid(packet.Buffer(), IPV4_HDR_SIZE)
			|| ip_hdr.length < IPV4_HDR_SIZE || ip_hdr.length > packet.Length() || (ip_hdr.fragment_flags & FRAGMENTED) != 0)
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}
		packet.Trim(ip_hdr.length);

		packet.src = { ip_hdr.src, 0 };
		packet.dst = { ip_hdr.dst, 0 };

		return true;
	}

	static bool Ours(NetIf& net_if, const Packet& packet)
	{
		const bool is_broadcast = packet.dst.addr == Net::BROADCAST;
		const bool is_match = net_if.ipv4.addr == packet.dst.addr;
		const bool is_joined = net_if.ipv4.IsJoined(packet.dst.addr);
		const bool is_multicast = Net::IsMulticast(packet.dst.addr);
		const bool accept = is_multicast ? is_joined : (is_match || is_broadcast);

		if (is_broadcast)
			net_if.ipv4.rx_broadcast++;
		else if (is_multicast)
			net_if.ipv4.rx_multicast++;
		else
			net_if.ipv4.rx_unicast++;

		return accept;
	}

	static bool Header(Packet& packet)
	{
		if (packet.Headroom() < IPV4_HDR_SIZE)
			return false;
		packet.Unmask(IPV4_HDR_SIZE);

		const ipv4_hdr_t hdr =
		{
			.ihl_version = 0x45,
			.dscp = 0,
			.length = static_cast<uint16_t>(packet.Length()),
			.id = 0,
			.fragment_flags = 0,
			.ttl = 64,
			.proto = GetIpv4Proto(packet.proto),
			.checksum = 0x0000,
			.src = packet.src.addr,
			.dst = packet.dst.addr,
		};

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(hdr.ihl_version);
		ser.Write(hdr.dscp);
		ser.Write(hdr.length);
		ser.Write(hdr.id);
		ser.Write(hdr.fragment_flags);
		ser.Write(hdr.ttl);
		ser.Write(hdr.proto);
		ser.Write(hdr.checksum);
		ser.Write(hdr.src.addr);
		ser.Write(hdr.dst.addr);

		const uint16_t checksum = Net::Checksum(packet.Buffer(), sizeof(hdr));
		ser.Reset();
		ser.Skip(IPV4_HDR_CHECKSUM_OFFSET);
		ser.Write(checksum);
		return true;
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		ipv4_hdr_t ip_hdr = {};
		if (!Read(net_if, packet, ip_hdr))
			return;

		if (!Ours(net_if, packet))
		{
			net_if.ipv4.rx_not_ours++;
			return;
		}

		packet.Mask(IPV4_HDR_SIZE);

		net_if.ipv4.rx_accepted++;
		switch (ip_hdr.proto)
		{
			case IP_PROTO_ICMP:
				Icmp::Receive(net_if, packet);
				break;

			case IP_PROTO_UDP:
				Udp::Receive(net_if, packet);
				break;

			default:
				net_if.ipv4.rx_bad_proto++;
				break;
		}
	}

	bool Send(NetIf& net_if, Packet& packet)
	{
		if (!Header(packet))
			return false;

		packet.proto = proto_t::IPV4;
		return Ethernet::Send(net_if, packet);
	}

	bool Join(NetIf& net_if, const ipv4_addr_t group)
	{
		if (!IsMulticast(group))
			return false;
		if (net_if.ipv4.mc_groups.Contains({ group }))
			return true;

		if (!net_if.ipv4.mc_groups.Add({ group }))
			return false;

		if (Ethernet::Allow(net_if, MulticastMac(group)))
			return true;

		net_if.ipv4.mc_groups.Remove({ group });
		return false;
	}
}
