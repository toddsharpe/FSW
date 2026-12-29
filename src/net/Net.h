#pragma once

#include "core/Error.h"
#include "core/Types.h"
#include "core/Time.h"
#include "ctrl_rt/Net.h"
#include <cstdint>
#include <span>
#include <cstring>

namespace Net
{
	struct NetIf;

	struct Packet;

	enum class proto_t
	{
		NONE,

		ARP,

		IPV4,

		UDP,

		ICMP
	};

	static constexpr size_t MTU = 1500;

	static constexpr uint16_t ETH_TYPE_IPV4 = 0x0800;

	static constexpr uint16_t ETH_TYPE_ARP = 0x0806;

	struct eth_mac_t
	{
		uint8_t bytes[6];

		constexpr eth_mac_t() : bytes()
		{

		}

		constexpr eth_mac_t(const uint8_t a0, const uint8_t a1, const uint8_t a2, const uint8_t a3, const uint8_t a4, const uint8_t a5) : bytes{a5, a4, a3, a2, a1, a0}
		{

		}

		bool operator==(const eth_mac_t& other) const
		{
			return memcmp(bytes, other.bytes, sizeof(eth_mac_t::bytes)) == 0;
		}

		bool operator!=(const eth_mac_t& other) const
		{
			return !(*this == other);
		}
	};

	static constexpr eth_mac_t ETH_BROADCAST = eth_mac_t(0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);

	struct eth_hdr_t
	{
		eth_mac_t dst;

		eth_mac_t src;

		uint16_t type;
	};

	static constexpr size_t ETH_HDR_SIZE = 14;
	static_assert(sizeof(eth_hdr_t) == ETH_HDR_SIZE);

	static constexpr size_t BUFFER_SIZE = MTU + ETH_HDR_SIZE;

	constexpr uint16_t GetEthType(const proto_t proto)
	{
		switch (proto)
		{
			case proto_t::ARP:
				return ETH_TYPE_ARP;

			case proto_t::IPV4:
				return ETH_TYPE_IPV4;

			default:
				DebugAssert(false);
				return 0;
		}
	}

	static constexpr uint8_t IP_PROTO_ICMP = 0x01;

	static constexpr uint8_t IP_PROTO_UDP = 0x11;

	constexpr uint8_t GetIpv4Proto(const proto_t proto)
	{
		switch (proto)
		{
			case proto_t::UDP:
				return IP_PROTO_UDP;

			case proto_t::ICMP:
				return IP_PROTO_ICMP;

			default:
				return 0;
		}
	}

	constexpr ipv4_addr_t EMPTY = ipv4_addr_t(0, 0, 0, 0);

	constexpr endpoint_t NO_ENDPOINT = { EMPTY, 0 };

	inline bool operator==(const ipv4_addr_t& left, const ipv4_addr_t& right)
	{
		return left.addr == right.addr;
	}

	constexpr ipv4_addr_t FromPacked(const uint32_t packed)
	{
		ipv4_addr_t address = EMPTY;
		address.addr = packed;
		return address;
	}

	struct ipv4_hdr_t
	{
		uint8_t ihl_version;

		uint8_t dscp;

		uint16_t length;

		uint16_t id;

		uint16_t fragment_flags;

		uint8_t ttl;

		uint8_t proto;

		uint16_t checksum;

		ipv4_addr_t src = EMPTY;

		ipv4_addr_t dst = EMPTY;
	};

	static constexpr size_t IPV4_HDR_CHECKSUM_OFFSET = 10;

	static constexpr size_t IPV4_HDR_SIZE = 20;

	constexpr ipv4_addr_t BROADCAST = ipv4_addr_t(0xFF, 0xFF, 0xFF, 0xFF);

	constexpr bool IsMulticast(const ipv4_addr_t address)
	{
		const uint8_t high = address.addr >> 24;
		return (high & 0xF0) == 0xE0;
	}

	inline bool operator==(const endpoint_t& left, const endpoint_t& right)
	{
		return left.addr == right.addr && left.port == right.port;
	}

	struct udp_hdr_t
	{
		uint16_t src_port;

		uint16_t dst_port;

		uint16_t length;

		uint16_t checksum;
	};

	static constexpr size_t UDP_CHECKSUM_OFFSET = 6;

	static constexpr size_t UDP_HDR_SIZE = 8;

	static constexpr uint8_t ICMP_TYPE_ECHO_REPLY = 0x00;

	static constexpr uint8_t ICMP_TYPE_DEST_UNREACHABLE = 0x03;

	static constexpr uint8_t ICMP_TYPE_ECHO_REQUEST = 0x08;

	struct icmp_hdr_t
	{
		uint8_t type;

		uint8_t code;

		uint16_t checksum;
	};

	static constexpr size_t ICMP_HDR_CHECKSUM_OFFSET = 2;

	static constexpr size_t ICMP_HDR_SIZE = 4;

	static constexpr size_t DST_UNREACHABLE_SIZE = 4;

	struct echo_hdr_t
	{
		uint16_t id;

		uint16_t seq_num;
	};

	static constexpr size_t ECHO_HDR_SIZE = 4;

	static constexpr uint16_t ARP_OP_REQUEST = 1;

	static constexpr uint16_t ARP_OP_REPLY = 2;

	struct arp_t
	{
		uint16_t hw_type;

		uint16_t proto;

		uint8_t hw_len;

		uint8_t proto_len;

		uint16_t op;

		eth_mac_t sender_hw;

		ipv4_addr_t sender_proto = EMPTY;

		eth_mac_t target_hw;

		ipv4_addr_t target_proto = EMPTY;
	};

	static constexpr size_t ARP_HDR_SIZE = 28;

	uint16_t Checksum(const void* const buffer, const size_t length);

	uint32_t ChecksumAdd(const uint32_t current, const void* const buffer, const size_t length);

	uint16_t ChecksumFinalize(const uint32_t current);

	bool ChecksumValid(const void* const buffer, const size_t length);

	uint16_t RandPort();

	const buffer_t AllocTx(const size_t bytes);

	const buffer_t AllocRx(const size_t bytes);

	void FreeTx(const buffer_t buffer);

	void FreeRx(const buffer_t buffer);

	struct stack_stats_t
	{
		uint32_t socket_rx_full;

		uint32_t socket_tx_full;

		uint32_t pool_rx_empty;

		uint32_t pool_tx_empty;
	};

	extern stack_stats_t stack_stats;

	inline uint16_t Htons(const uint16_t value)
	{
		return __builtin_bswap16(value);
	}

	constexpr eth_mac_t MulticastMac(const ipv4_addr_t group)
	{
		return eth_mac_t(0x01, 0x00, 0x5E, group.bytes[2] & 0x7F, group.bytes[1], group.bytes[0]);
	}

	void Init(NetIf& net_if, const ipv4_addr_t addr);

	void PreDispatch(NetIf& net_if, const nano_t time);
}
