#pragma once

#include "net/Net.h"
#include "core/Crc.h"
#include <cstdint>
#include <span>

namespace Net::MacHash
{
	struct table_t
	{
		uint32_t low;

		uint32_t high;
	};

	constexpr uint8_t Octet(const eth_mac_t& mac, const size_t index)
	{
		return mac.bytes[sizeof(mac.bytes) - 1 - index];
	}

	inline uint32_t Dwc(const eth_mac_t& mac)
	{
		uint8_t wire[sizeof(mac.bytes)];
		for (size_t i = 0; i < sizeof(wire); i++)
			wire[i] = Octet(mac, i);

		const uint32_t crc = Crc::Calc32(wire, sizeof(wire));
		uint32_t index = 0;
		for (uint32_t i = 0; i < 6; i++)
			index |= ((crc >> i) & 1) << (5 - i);
		return index;
	}

	inline table_t Table(const std::span<const eth_mac_t> macs)
	{
		table_t table = {};
		for (const eth_mac_t& mac : macs)
		{
			const uint32_t index = Dwc(mac);
			(index < 32 ? table.low : table.high) |= 1u << (index % 32);
		}
		return table;
	}
}
