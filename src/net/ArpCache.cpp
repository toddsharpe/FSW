#include "net/ArpCache.h"
#include "net/Net.h"
#include "core/StaticVector.h"

namespace
{
	struct entry_t
	{
		Net::ipv4_addr_t ip_addr = Net::EMPTY;

		Net::eth_mac_t eth_addr;
	};

	StaticVector<entry_t, 4> cache;
}

namespace Net::ArpCache
{
	bool Contains(const Net::ipv4_addr_t& ip_addr)
	{
		Net::eth_mac_t eth_addr;
		return Lookup(ip_addr, eth_addr);
	}

	bool Refresh(const Net::ipv4_addr_t& ip_addr, const Net::eth_mac_t& eth_addr)
	{
		if (ip_addr == Net::EMPTY)
			return false;

		for (entry_t& entry : cache)
		{
			if (entry.ip_addr != ip_addr)
				continue;

			entry.eth_addr = eth_addr;
			return true;
		}

		return false;
	}

	bool Update(const Net::ipv4_addr_t& ip_addr, const Net::eth_mac_t& eth_addr)
	{
		if (Refresh(ip_addr, eth_addr))
			return true;

		if (ip_addr == Net::EMPTY)
			return false;

		return cache.Add({ ip_addr, eth_addr });
	}

	bool Lookup(const Net::ipv4_addr_t& ip_addr, Net::eth_mac_t& eth_addr)
	{
		if (ip_addr == Net::BROADCAST)
		{
			eth_addr = Net::ETH_BROADCAST;
			return true;
		}
		else if (Net::IsMulticast(ip_addr))
		{
			eth_addr =
			{
				0x01,
				0x00,
				0x5E,
				(uint8_t)(0x7F & ip_addr.bytes[2]),
				ip_addr.bytes[1],
				ip_addr.bytes[0],
			};
			return true;
		}
		else if (ip_addr == Net::EMPTY)
		{
			return false;
		}

		for (const entry_t& entry : cache)
		{
			if (entry.ip_addr == ip_addr)
			{
				eth_addr = entry.eth_addr;
				return true;
			}
		}

		return false;
	}
}
