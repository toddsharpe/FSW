#include "platform/stm32h7/mcu/Scb.h"
#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/svd/STM32H755_Flash.h"
#include "platform/stm32h7/svd/STM32H755_DBGMCU.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include <cstdint>

using namespace Stm32;

extern "C" uint32_t _ssram2[];
extern "C" uint32_t _esram2[];

namespace
{
	constexpr uint32_t DEFAULT_LATENCY = 7;

	constexpr uint32_t FPU_FULL_ACCESS = (3UL << (10 * 2)) | (3UL << (11 * 2));

	constexpr uint32_t CR_RUNNING = 0xEAF6ED7FU;

	constexpr uint32_t CR_NO_HSE_BYPASS = 0xFFFBFFFFU;

	constexpr uint32_t PLL_SOURCE_RESET = 0x02020200;

	constexpr uint32_t PLL_CONFIG_RESET = 0x01FF0000;

	constexpr uint32_t PLL_DIVIDERS_RESET = 0x01010280;

	constexpr uintptr_t AXI_TARG7_FN_MOD = 0x51008108;

	constexpr uint32_t REVISION_V = 0x2000;

	constexpr uintptr_t FMC_BANK1_BTCR = 0x52004000;

	constexpr uint32_t FMC_BCR1_BANK_DISABLED = 0x000030D2;

	void latency(const uint32_t wanted)
	{
		FLASH->bank1.ACR.Set(flash_acr_t::value_t<flash_acr_e::LATENCY>(wanted));
	}

	uint32_t latency()
	{
		return FLASH->bank1.ACR.GetItem<flash_acr_e::LATENCY>();
	}
}

extern "C" void SystemInit(void)
{
	SCB->CPACR |= FPU_FULL_ACCESS;

	if (DEFAULT_LATENCY > latency())
		latency(DEFAULT_LATENCY);

	RCC->CR.Set<rcc_cr_e::HSION>();
	RCC->CFGR = 0;
	RCC->CR = RCC->CR.Value() & CR_RUNNING;

	if (DEFAULT_LATENCY < latency())
		latency(DEFAULT_LATENCY);

	RCC->D1CFGR = 0;
	RCC->D2CFGR = 0;
	RCC->D3CFGR = 0;
	RCC->PLLCKSELR = PLL_SOURCE_RESET;
	RCC->PLLCFGR = PLL_CONFIG_RESET;
	RCC->PLL1DIVR = PLL_DIVIDERS_RESET;
	RCC->PLL1FRACR = 0;
	RCC->PLL2DIVR = PLL_DIVIDERS_RESET;
	RCC->PLL2FRACR = 0;
	RCC->PLL3DIVR = PLL_DIVIDERS_RESET;
	RCC->PLL3FRACR = 0;
	RCC->CR = RCC->CR.Value() & CR_NO_HSE_BYPASS;
	RCC->CIER = 0;

	if (DBGMCU->IDC.GetItem<dbgmcu_idc_e::REV_ID>() < REVISION_V)
		*reinterpret_cast<volatile uint32_t*>(AXI_TARG7_FN_MOD) = 1;

	EnablePeripheralClock<rcc_ahb2enr_e::SRAM1EN, rcc_ahb2enr_e::SRAM2EN, rcc_ahb2enr_e::SRAM3EN>(RCC->AHB2ENR);
	for (uint32_t* word = _ssram2; word < _esram2; word++)
		*word = 0;

	if (!RCC->AHB3ENR.IsSet<rcc_ahb3enr_e::FMCEN>())
	{
		EnablePeripheralClock<rcc_ahb3enr_e::FMCEN>(RCC->AHB3ENR);
		*reinterpret_cast<volatile uint32_t*>(FMC_BANK1_BTCR) = FMC_BCR1_BANK_DISABLED;
		RCC->AHB3ENR.Clear<rcc_ahb3enr_e::FMCEN>();
	}
}
