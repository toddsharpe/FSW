#pragma once

#include "core/Error.h"
#include "platform/stm32h7/svd/STM32H755_SYSCFG.h"
#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/mcu/RccClock.h"

namespace Stm32
{
	enum class syscfg_phy_t
	{
		MII = 0b000,

		RMII = 0b100
	};

	class SysCfg
	{
	public:
		static void EnableOverdrive()
		{
			enable_clock();

			get_inst()->PWRCR.Set<syscfg_pwrcr_e::ODEN>();
		}

		static void SelectPhy(const syscfg_phy_t phy)
		{
			enable_clock();

			volatile syscfg_t* const inst = get_inst();
			inst->PMCR.Set(
				syscfg_pmcr_t::value_t<syscfg_pmcr_e::EPIS>(static_cast<uint32_t>(phy))
			);

			(void)inst->PMCR.Value();
		}

		/**
		 * Has the M4 start from an address once BOOT_C2 releases it, until the next reset brings the option bytes' address back. It is BCM4_ADD0 in UR3's upper half, as ST's header has it and the chip does, though RM0399 Rev 5 draws it in the lower.
		 *
		 * @param address The vector table's address, on a 64 KB boundary.
		 */
		static void SetM4Boot(const uint32_t address)
		{
			DebugAssert((address & 0xFFFF) == 0);
			enable_clock();

			volatile syscfg_t* const inst = get_inst();
			inst->UR3.Set(
				syscfg_ur3_t::value_t<syscfg_ur3_e::BCM4_ADD0>(address >> 16)
			);

			(void)inst->UR3.Value();
		}

	private:
		static void enable_clock()
		{
			EnablePeripheralClock<rcc_apb4enr_e::SYSCFGEN>(RCC->APB4ENR);
		}

		static volatile syscfg_t* get_inst()
		{
			return SYSCFG;
		}
	};
}
