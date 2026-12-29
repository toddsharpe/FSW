#pragma once

#include "core/BitFields.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include "platform/stm32h7/mcu/Scb.h"

namespace Stm32
{
	class Cache
	{
		static constexpr uint32_t set_way(const uint32_t set, const uint32_t way) { return (set << 5) | (way << 30); }

		template <typename T_visit>
		static void each_line(const T_visit visit)
		{
			SCB->CSSELR.Set(scb_csselr_t::value_t<scb_csselr_e::LEVEL>(0), scb_csselr_t::value_t<scb_csselr_e::IND>(0));
			__DSB();

			uint32_t sets = SCB->CCSIDR.template GetItem<scb_ccsidr_e::NUMSETS>();
			do
			{
				uint32_t ways = SCB->CCSIDR.template GetItem<scb_ccsidr_e::ASSOCIATIVITY>();
				do
				{
					visit(sets, ways);
				} while (ways-- != 0);
			} while (sets-- != 0);
			__DSB();
		}

	public:
		static void Enable()
		{
			EnableInstruction();

			if (!SCB->CCR.IsSet<scb_ccr_e::DC>())
			{
				each_line([](const uint32_t set, const uint32_t way) { SCB->DCISW = set_way(set, way); });
				SCB->CCR.Set<scb_ccr_e::DC>();
				__DSB();
				__ISB();
			}
		}

		static void EnableInstruction()
		{
			if (SCB->CCR.IsSet<scb_ccr_e::IC>())
				return;

			__DSB();
			__ISB();
			SCB->ICIALLU = 0;
			__DSB();
			__ISB();

			SCB->CCR.Set<scb_ccr_e::IC>();
			__DSB();
			__ISB();
		}

		static void DisableInstruction()
		{
			__DSB();
			__ISB();
			SCB->CCR.Clear<scb_ccr_e::IC>();
			SCB->ICIALLU = 0;
			__DSB();
			__ISB();
		}

		static void InvalidateRange(const uintptr_t address, const size_t length)
		{
			constexpr uintptr_t LineSize = 32;
			__DSB();
			for (uintptr_t line = address & ~(LineSize - 1); line < address + length; line += LineSize)
				SCB->DCIMVAC = line;
			__DSB();
			__ISB();
		}
	};
}
