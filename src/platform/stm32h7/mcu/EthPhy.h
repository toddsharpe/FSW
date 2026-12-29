#pragma once

#include "platform/stm32h7/mcu/Mdio.h"
#include <cstdint>

/**
 * The board's PHY, a LAN8742 at address 0, by the registers every PHY has. The chip's reset line resets it too.
 */
namespace EthPhy
{
	static constexpr uint32_t ADDRESS = 0;

	static constexpr uint32_t BASIC_CONTROL = 0;

	static constexpr uint16_t AUTO_NEG_ENABLE = 1 << 12;

	static constexpr uint16_t RESTART_AUTO_NEG = 1 << 9;

	static constexpr uint32_t BASIC_STATUS = 1;

	static constexpr uint16_t AUTO_NEG_COMPLETE = 1 << 5;

	static constexpr uint16_t LINK_STATUS = 1 << 2;

	static constexpr uint32_t ADVERTISEMENT = 4;

	static constexpr uint16_t FULL_100_TX = 1 << 8;

	static constexpr uint16_t IEEE_802_3 = 1;

	/**
	 * Offers 100 Mb/s full duplex alone, so a link that comes up is that.
	 */
	inline void Init()
	{
		Mdio::Write(ADDRESS, ADVERTISEMENT, FULL_100_TX | IEEE_802_3);
		Mdio::Write(ADDRESS, BASIC_CONTROL, AUTO_NEG_ENABLE | RESTART_AUTO_NEG);
	}

	inline bool LinkUp()
	{
		constexpr uint16_t up = AUTO_NEG_COMPLETE | LINK_STATUS;
		return (Mdio::Read(ADDRESS, BASIC_STATUS) & up) == up;
	}
}
