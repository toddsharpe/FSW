#pragma once

#include "net/Net.h"
#include "core/Time.h"
#include "net/Packet.h"
#include "net/NetDriver.h"
#include "core/StaticVector.h"

namespace Net
{
	struct eth_data_t
	{
		constexpr eth_data_t() :
			addr(),
			filters(),
			pending_tx(),
			arp_pending(),
			arp_deadline(),
			rx_dropped(),
			tx_dropped()
		{

		}

		eth_mac_t addr;

		StaticVector<eth_mac_t, 16> filters;

		Packet pending_tx;

		bool arp_pending;

		nano_t arp_deadline;

		uint32_t rx_dropped;

		uint32_t tx_dropped;
	};

	struct ipv4_mc_group_t
	{
		ipv4_addr_t addr = EMPTY;

		bool operator==(const ipv4_mc_group_t& other) const
		{
			return addr == other.addr;
		}
	};

	struct ipv4_data_t
	{
		constexpr ipv4_data_t() :
			mc_groups(),
			addr(EMPTY),
			rx_dropped(),
			rx_accepted(),
			rx_unicast(),
			rx_multicast(),
			rx_broadcast(),
			rx_not_ours(),
			rx_bad_proto(),
			tx_failed()
		{
		}

		bool IsJoined(const ipv4_addr_t mc_group) const
		{
			return mc_groups.Contains({ mc_group });
		}

		StaticVector<ipv4_mc_group_t, 16> mc_groups;

		ipv4_addr_t addr;

		uint32_t rx_dropped;

		uint32_t rx_accepted;

		uint32_t rx_unicast;

		uint32_t rx_multicast;

		uint32_t rx_broadcast;

		uint32_t rx_not_ours;

		uint32_t rx_bad_proto;

		uint32_t tx_failed;
	};

	struct NetIf
	{
		constexpr NetIf(const NetDriver driver) :
			driver(driver),
			cycle_time(),
			ipv4(),
			ethernet()
		{

		}

		NetDriver driver;

		nano_t cycle_time;

		ipv4_data_t ipv4;

		eth_data_t ethernet;
	};
}
