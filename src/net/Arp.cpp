#include "net/Arp.h"
#include "net/ArpCache.h"
#include "net/Ethernet.h"
#include "net/NetIf.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"
#include <cstring>

namespace Net::Arp
{
	static constexpr uint16_t HTYPE_ETHERNET = 1;

	static constexpr uint16_t HW_LEN = 6;
	static_assert(HW_LEN == sizeof(eth_mac_t));

	static constexpr uint16_t PROTO_LEN = 4;
	static_assert(PROTO_LEN == sizeof(ipv4_addr_t));

	static void Merge(const NetIf& net_if, const arp_t& arp)
	{
		const bool merged = ArpCache::Refresh(arp.sender_proto, arp.sender_hw);

		if (!merged && arp.target_proto == net_if.ipv4.addr)
			ArpCache::Update(arp.sender_proto, arp.sender_hw);
	}

	static bool Read(NetIf& net_if, Packet& packet, arp_t& hdr)
	{
		if (packet.Length() < ARP_HDR_SIZE)
		{
			net_if.ethernet.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		hdr =
		{
			.hw_type = deser.ReadU16(),
			.proto = deser.ReadU16(),
			.hw_len = deser.ReadU8(),
			.proto_len = deser.ReadU8(),
			.op = deser.ReadU16(),
			.sender_hw = {},
			.sender_proto = EMPTY,
			.target_hw = {},
			.target_proto = EMPTY,
		};
		if (hdr.hw_type != HTYPE_ETHERNET || hdr.proto != ETH_TYPE_IPV4 || hdr.hw_len != HW_LEN || hdr.proto_len != PROTO_LEN
			|| (hdr.op != ARP_OP_REQUEST && hdr.op != ARP_OP_REPLY))
		{
			net_if.ethernet.rx_dropped++;
			return false;
		}

		uint8_t sender_proto[PROTO_LEN] = {};
		uint8_t target_proto[PROTO_LEN] = {};

		deser.Read(hdr.sender_hw.bytes);
		deser.Read(sender_proto);
		deser.Read(hdr.target_hw.bytes);
		deser.Read(target_proto);

		memcpy(hdr.sender_proto.bytes, sender_proto, sizeof(sender_proto));
		memcpy(hdr.target_proto.bytes, target_proto, sizeof(target_proto));

		Merge(net_if, hdr);
		return true;
	}

	static bool Answer(NetIf& net_if, const arp_t& request, Packet& packet)
	{
		if (request.target_proto != net_if.ipv4.addr)
			return false;

		const arp_t reply =
		{
			.hw_type = request.hw_type,
			.proto = request.proto,
			.hw_len = request.hw_len,
			.proto_len = request.proto_len,
			.op = ARP_OP_REPLY,
			.sender_hw = net_if.ethernet.addr,
			.sender_proto = net_if.ipv4.addr,
			.target_hw = request.sender_hw,
			.target_proto = request.sender_proto,
		};

		const buffer_t buffer = AllocTx(BUFFER_SIZE);
		if (buffer.empty())
		{
			net_if.ethernet.tx_dropped++;
			return false;
		}

		packet = Packet(buffer);
		packet.Mask(ETH_HDR_SIZE);

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(reply.hw_type);
		ser.Write(reply.proto);
		ser.Write(reply.hw_len);
		ser.Write(reply.proto_len);
		ser.Write(reply.op);
		ser.Write(reply.sender_hw.bytes);
		ser.Write(reply.sender_proto.bytes);
		ser.Write(reply.target_hw.bytes);
		ser.Write(reply.target_proto.bytes);
		packet.Trim(ser.Bytes());
		return true;
	}

	static bool Request(const NetIf& net_if, Packet& packet)
	{
		if (packet.Headroom() < ARP_HDR_SIZE)
			return false;
		packet.Unmask(ARP_HDR_SIZE);

		const arp_t arp =
		{
			.hw_type = HTYPE_ETHERNET,
			.proto = ETH_TYPE_IPV4,
			.hw_len = HW_LEN,
			.proto_len = PROTO_LEN,
			.op = ARP_OP_REQUEST,
			.sender_hw = net_if.ethernet.addr,
			.sender_proto = net_if.ipv4.addr,
			.target_hw = {},
			.target_proto = packet.dst.addr
		};

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(arp.hw_type);
		ser.Write(arp.proto);
		ser.Write(arp.hw_len);
		ser.Write(arp.proto_len);
		ser.Write(arp.op);
		ser.Write(arp.sender_hw.bytes);
		ser.Write(arp.sender_proto.bytes);
		ser.Write(arp.target_hw.bytes);
		ser.Write(arp.target_proto.bytes);
		packet.Trim(ser.Bytes());
		return true;
	}

	static void RequestReceive(NetIf& net_if, const arp_t& request)
	{
		Packet packet;
		if (!Answer(net_if, request, packet))
			return;

		packet.proto = proto_t::ARP;
		packet.dst.addr = ArpCache::Contains(request.sender_proto) ? request.sender_proto : Net::BROADCAST;
		if (!Ethernet::Send(net_if, packet))
		{
			net_if.ethernet.tx_dropped++;
			FreeTx(packet.backing);
		}
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		arp_t hdr = {};
		if (!Read(net_if, packet, hdr))
			return;

		if (hdr.op == ARP_OP_REQUEST)
			RequestReceive(net_if, hdr);
	}

	bool Send(NetIf& net_if, Packet& packet)
	{
		if (!Request(net_if, packet))
			return false;

		packet.proto = proto_t::ARP;
		packet.dst.addr = Net::BROADCAST;

		return Ethernet::Send(net_if, packet);
	}
}
