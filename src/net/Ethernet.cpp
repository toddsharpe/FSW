#include "net/Ethernet.h"
#include "net/Arp.h"
#include "net/ArpCache.h"
#include "net/IPv4.h"
#include "net/NetIf.h"
#include "core/Error.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"

namespace Net::Ethernet
{
	static constexpr nano_t ARP_TIMEOUT = SECOND;

	static bool Accept(const NetIf& net_if, const eth_mac_t& dst)
	{
		if (ETH_BROADCAST == dst)
			return true;

		if (net_if.ethernet.addr == dst)
			return true;

		for (const eth_mac_t& filter : net_if.ethernet.filters)
		{
			if (filter == dst)
				return true;
		}

		return false;
	}

	bool Allow(NetIf& net_if, const eth_mac_t& mac)
	{
		if (net_if.ethernet.filters.Contains(mac))
			return true;
		if (!net_if.ethernet.filters.Add(mac))
			return false;

		net_if.driver.Filter(std::span<const eth_mac_t>(net_if.ethernet.filters.begin(), net_if.ethernet.filters.Count()));
		return true;
	}

	static bool Read(NetIf& net_if, Packet& packet, eth_hdr_t& hdr)
	{
		if (packet.Length() < ETH_HDR_SIZE)
		{
			net_if.ethernet.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		eth_mac_t dst = {};
		deser.Read(dst.bytes);
		eth_mac_t src = {};
		deser.Read(src.bytes);

		hdr =
		{
			.dst = dst,
			.src = src,
			.type = deser.ReadU16(),
		};
		packet.Mask(ETH_HDR_SIZE);
		return true;
	}

	static bool Ask(const Packet& packet, Packet& arp)
	{
		const buffer_t buffer = AllocTx(BUFFER_SIZE);
		if (buffer.empty())
			return false;

		arp = Packet(buffer);
		arp.Mask(ETH_HDR_SIZE);
		arp.Mask(ARP_HDR_SIZE);
		arp.dst.addr = packet.dst.addr;
		return true;
	}

	static void Park(NetIf& net_if, const Packet& packet)
	{
		net_if.ethernet.arp_pending = true;
		net_if.ethernet.pending_tx = packet;
		net_if.ethernet.arp_deadline = net_if.cycle_time + ARP_TIMEOUT;
	}

	static bool Frame(const NetIf& net_if, Packet& packet)
	{
		eth_mac_t dst_mac = {};
		RET_IF_NOT(ArpCache::Lookup(packet.dst.addr, dst_mac), false);

		const eth_hdr_t hdr =
		{
			.dst = dst_mac,
			.src = net_if.ethernet.addr,
			.type = GetEthType(packet.proto)
		};
		packet.Unmask(ETH_HDR_SIZE);

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(hdr.dst.bytes);
		ser.Write(hdr.src.bytes);
		ser.Write(hdr.type);
		return true;
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		eth_hdr_t hdr = {};
		if (!Read(net_if, packet, hdr) || !Accept(net_if, hdr.dst))
			return;

		switch (hdr.type)
		{
			case ETH_TYPE_IPV4:
				IPv4::Receive(net_if, packet);
				break;

			case ETH_TYPE_ARP:
				Arp::Receive(net_if, packet);
				break;

			default:
				break;
		}
	}

	bool Send(NetIf& net_if, Packet& packet)
	{
		if (packet.Headroom() < ETH_HDR_SIZE)
			return false;

		if (ArpCache::Contains(packet.dst.addr))
			return Frame(net_if, packet) && net_if.driver.Send(packet);

		if (net_if.ethernet.arp_pending)
			return false;

		Packet arp;
		if (!Ask(packet, arp))
			return false;

		if (!Arp::Send(net_if, arp))
		{
			FreeTx(arp.backing);
			return false;
		}

		Park(net_if, packet);
		return true;
	}

	void Dispatch(NetIf& net_if)
	{
		if (!net_if.ethernet.arp_pending)
			return;

		const bool resolved = ArpCache::Contains(net_if.ethernet.pending_tx.dst.addr);
		if (!resolved && net_if.cycle_time < net_if.ethernet.arp_deadline)
			return;

		if (!resolved || !Send(net_if, net_if.ethernet.pending_tx))
		{
			net_if.ethernet.tx_dropped++;
			FreeTx(net_if.ethernet.pending_tx.backing);
		}

		net_if.ethernet.pending_tx = Packet();
		net_if.ethernet.arp_pending = false;
	}
}
