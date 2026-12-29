#include "net/Icmp.h"
#include "net/IPv4.h"
#include "net/NetIf.h"
#include "net/Socket.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"

namespace Net::Icmp
{
	static bool Echo(NetIf& net_if, Packet& packet, Packet& reply)
	{
		Deserializer deser(packet.Buffer(), packet.Length());
		const echo_hdr_t hdr =
		{
			.id = deser.ReadU16(),
			.seq_num = deser.ReadU16(),
		};
		packet.Mask(ECHO_HDR_SIZE);

		const buffer_t buffer = AllocTx(BUFFER_SIZE);
		if (buffer.empty())
		{
			net_if.ipv4.tx_failed++;
			return false;
		}

		reply = Packet(buffer);
		reply.Mask(ETH_HDR_SIZE);
		reply.Mask(IPV4_HDR_SIZE);
		reply.Mask(ICMP_HDR_SIZE);
		if (reply.Length() < packet.Length() + ECHO_HDR_SIZE)
		{
			net_if.ipv4.tx_failed++;
			FreeTx(buffer);
			return false;
		}

		Serializer ser(reply.Buffer(), reply.Length());
		ser.Write(hdr.id);
		ser.Write(hdr.seq_num);
		ser.WriteBytes(deser.Peek(), deser.Remaining());
		reply.Trim(ser.Bytes());
		return true;
	}

	static bool ReadUnreachable(NetIf& net_if, Packet& packet, endpoint_t& local, endpoint_t& peer)
	{
		if (packet.Length() < DST_UNREACHABLE_SIZE + IPV4_HDR_SIZE + UDP_HDR_SIZE)
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		deser.Skip(DST_UNREACHABLE_SIZE);
		const uint8_t ihl_version = deser.ReadU8();
		deser.Skip(8);
		const uint8_t proto = deser.ReadU8();
		deser.Skip(2);
		const ipv4_addr_t src = FromPacked(deser.ReadU32());
		const ipv4_addr_t dst = FromPacked(deser.ReadU32());
		if (proto != IP_PROTO_UDP || (ihl_version & 0x0F) != 5)
			return false;

		const uint16_t src_port = deser.ReadU16();
		const uint16_t dst_port = deser.ReadU16();
		local = { src, src_port };
		peer = { dst, dst_port };
		return true;
	}

	static bool Read(NetIf& net_if, Packet& packet, icmp_hdr_t& hdr)
	{
		if (packet.Length() < ICMP_HDR_SIZE + ECHO_HDR_SIZE || !ChecksumValid(packet.Buffer(), packet.Length()))
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		hdr =
		{
			.type = deser.ReadU8(),
			.code = deser.ReadU8(),
			.checksum = deser.ReadU16(),
		};
		packet.Mask(ICMP_HDR_SIZE);
		return true;
	}

	static bool Header(Packet& packet)
	{
		if (packet.Headroom() < ICMP_HDR_SIZE)
			return false;
		packet.Unmask(ICMP_HDR_SIZE);

		const icmp_hdr_t hdr =
		{
			.type = ICMP_TYPE_ECHO_REPLY,
			.code = 0,
			.checksum = 0
		};

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(hdr.type);
		ser.Write(hdr.code);
		ser.Write(hdr.checksum);

		const uint16_t expected_checksum = Net::Checksum(packet.Buffer(), packet.Length());
		ser.Reset();
		ser.Skip(ICMP_HDR_CHECKSUM_OFFSET);
		ser.Write(expected_checksum);
		return true;
	}

	static bool Send(NetIf& net_if, Packet& packet)
	{
		if (!Header(packet))
			return false;

		packet.proto = proto_t::ICMP;
		return IPv4::Send(net_if, packet);
	}

	static void ReceiveEchoRequest(NetIf& net_if, Packet& packet)
	{
		Packet reply;
		if (!Echo(net_if, packet, reply))
			return;

		const bool specific = packet.dst.addr != Net::BROADCAST && !Net::IsMulticast(packet.dst.addr);
		reply.dst = packet.src;
		reply.src = packet.dst;
		if (!specific)
			reply.src.addr = net_if.ipv4.addr;
		if (!Send(net_if, reply))
		{
			net_if.ipv4.tx_failed++;
			FreeTx(reply.backing);
		}
	}

	static void ReceiveDestUnreachable(NetIf& net_if, Packet& packet)
	{
		endpoint_t local = NO_ENDPOINT;
		endpoint_t peer = NO_ENDPOINT;
		if (!ReadUnreachable(net_if, packet, local, peer))
			return;

		Socket::Unreachable(net_if, local, peer);
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		icmp_hdr_t hdr = {};
		if (!Read(net_if, packet, hdr))
			return;

		switch (hdr.type)
		{
			case ICMP_TYPE_DEST_UNREACHABLE:
				ReceiveDestUnreachable(net_if, packet);
				break;

			case ICMP_TYPE_ECHO_REQUEST:
				ReceiveEchoRequest(net_if, packet);
				break;

			default:
				net_if.ipv4.rx_bad_proto++;
				break;
		}
	}
}
