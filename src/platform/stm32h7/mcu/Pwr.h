#pragma once

#include "platform/stm32h7/svd/STM32H755_PWR.h"

namespace Stm32
{
	enum class pwr_supply_t
	{
		LDO,
		DIRECT_SMPS,
	};

	enum class pwr_vscale_t
	{
		SCALE3 = 0b01,

		SCALE2 = 0b10,

		SCALE1 = 0b11,
	};

	class Pwr
	{
	public:
		template <pwr_supply_t T_supply>
		static void SelectSupply()
		{
			volatile pwr_t* const inst = get_inst();
			if constexpr (T_supply == pwr_supply_t::LDO)
				inst->CR3.Set(
					pwr_cr3_t::value_t<pwr_cr3_e::SDEN>(0),
					pwr_cr3_t::value_t<pwr_cr3_e::LDOEN>(1)
				);
			else
				inst->CR3.Clear<pwr_cr3_e::LDOEN>();
			while (inst->CSR1.IsClear<pwr_csr1_e::ACTVOSRDY>()){}
		}

		static void SelectVoltageScale(const pwr_vscale_t scale)
		{
			volatile pwr_t* const inst = get_inst();
			inst->D3CR.Set(
				pwr_d3cr_t::value_t<pwr_d3cr_e::VOS>(static_cast<uint32_t>(scale))
			);

			while (inst->D3CR.IsClear<pwr_d3cr_e::VOSRDY>()){}
			while (inst->CSR1.IsClear<pwr_csr1_e::ACTVOSRDY>()){}
		}

		static void WaitForReady()
		{
			volatile pwr_t* const inst = get_inst();
			while (inst->CSR1.IsClear<pwr_csr1_e::ACTVOSRDY>()){}
		}

		static void WaitForScale()
		{
			volatile pwr_t* const inst = get_inst();
			while (inst->D3CR.IsClear<pwr_d3cr_e::VOSRDY>()){}
		}

	private:
		static volatile pwr_t* get_inst()
		{
			return PWR;
		}
	};
}
