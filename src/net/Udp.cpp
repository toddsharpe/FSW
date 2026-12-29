#include "net/Udp.h"
#include "net/IPv4.h"
#include "net/NetIf.h"
#include "net/Socket.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"

namespace Net::Udp
{
	static uint32_t PseudoChecksum(const endpoint_t src, const endpoint_t dst, const uint16_t length)
	{
		uint8_t pseudo[12];
		Serializer ser(pseudo, sizeof(pseudo));
		ser.Write(src.addr.addr);
		ser.Write(dst.addr.addr);
		ser.Write(static_cast<uint8_t>(0));
		ser.Write(IP_PROTO_UDP);
		ser.Write(length);
		return ChecksumAdd(0, pseudo, sizeof(pseudo));
	}

	static bool Read(NetIf& net_if, Packet& packet)
	{
		if (packet.Length() < UDP_HDR_SIZE)
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}

		Deserializer deser(packet.Buffer(), packet.Length());
		const udp_hdr_t udp_hdr =
		{
			.src_port = deser.ReadU16(),
			.dst_port = deser.ReadU16(),
			.length = deser.ReadU16(),
			.checksum = deser.ReadU16(),
		};

		if (udp_hdr.length < UDP_HDR_SIZE || udp_hdr.length > packet.Length())
		{
			net_if.ipv4.rx_dropped++;
			return false;
		}
		packet.Trim(udp_hdr.length);
		if (udp_hdr.checksum != 0)
		{
			const uint32_t sum = ChecksumAdd(PseudoChecksum(packet.src, packet.dst, udp_hdr.length), packet.Buffer(), packet.Length());
			if (ChecksumFinalize(sum) != 0)
			{
				net_if.ipv4.rx_dropped++;
				return false;
			}
		}

		packet.Mask(UDP_HDR_SIZE);
		packet.dst.port = udp_hdr.dst_port;
		packet.src.port = udp_hdr.src_port;
		packet.proto = proto_t::UDP;
		return true;
	}

	static bool Header(Packet& packet)
	{
		if (packet.Headroom() < UDP_HDR_SIZE)
			return false;
		packet.Unmask(UDP_HDR_SIZE);

		const udp_hdr_t hdr =
		{
			.src_port = packet.src.port,
			.dst_port = packet.dst.port,
			.length = static_cast<uint16_t>(packet.Length()),
			.checksum = 0x0000
		};

		Serializer ser(packet.Buffer(), packet.Length());
		ser.Write(hdr.src_port);
		ser.Write(hdr.dst_port);
		ser.Write(hdr.length);
		ser.Write(hdr.checksum);

		const uint32_t sum = ChecksumAdd(PseudoChecksum(packet.src, packet.dst, hdr.length), packet.Buffer(), packet.Length());
		uint16_t check = ChecksumFinalize(sum);
		if (check == 0)
			check = 0xFFFF;
		ser.Reset();
		ser.Skip(UDP_CHECKSUM_OFFSET);
		ser.Write(check);
		return true;
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		if (!Read(net_if, packet))
			return;

		Socket::Receive(net_if, packet);
	}

	bool Send(NetIf& net_if, Packet& packet)
	{
		if (!Header(packet))
			return false;

		packet.proto = proto_t::UDP;
		return IPv4::Send(net_if, packet);
	}
}
