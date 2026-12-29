#pragma once

#include "platform/stm32h7/svd/STM32H755_ETH.h"
#include <cstdint>

/**
 * The management bus to the PHY's registers. A read or a write takes 33 µs, and waits for its end.
 */
namespace Mdio
{
	using namespace Stm32;

	static constexpr uint8_t GOC_WRITE = 0b01;

	static constexpr uint8_t GOC_READ = 0b11;

	inline void Run(const uint32_t phyAddr, const uint32_t regAddr, const uint8_t operation)
	{
		ETHERNET_MAC->MACMDIOAR.Set(
			ethernet_macmdioar_t::value_t<ethernet_macmdioar_e::MB>(1),
			ethernet_macmdioar_t::value_t<ethernet_macmdioar_e::GOC>(operation),
			ethernet_macmdioar_t::value_t<ethernet_macmdioar_e::PA>(phyAddr),
			ethernet_macmdioar_t::value_t<ethernet_macmdioar_e::RDA>(regAddr)
		);
		while (ETHERNET_MAC->MACMDIOAR.IsSet<ethernet_macmdioar_e::MB>()) {}
	}

	inline uint16_t Read(const uint32_t phyAddr, const uint32_t regAddr)
	{
		Run(phyAddr, regAddr, GOC_READ);
		return static_cast<uint16_t>(ETHERNET_MAC->MACMDIODR.GetItem<ethernet_macmdiodr_e::MD>());
	}

	inline void Write(const uint32_t phyAddr, const uint32_t regAddr, const uint16_t data)
	{
		ETHERNET_MAC->MACMDIODR = ethernet_macmdiodr_t::Build(
			ethernet_macmdiodr_t::value_t<ethernet_macmdiodr_e::MD>(data)
		);
		Run(phyAddr, regAddr, GOC_WRITE);
	}
}
