#pragma once

#include "core/Time.h"
#include "platform/stm32h7/svd/STM32H755_DBGMCU.h"
#include "platform/stm32h7/svd/STM32H755_IWDG.h"
#include <cstdint>

namespace Stm32
{
	/**
	 * The M7's independent watchdog, IWDG1: once started, it resets the chip, both cores of it, unless Pet comes in time. Only a reset stops it. It runs on the LSI, so nothing a program does to the clocks holds it up, and it waits while its core is halted by a debugger.
	 */
	class Watchdog
	{
		Watchdog() = delete;

	public:
		/**
		 * The LSI's nominal rate. It may be 29.76 to 33.6 kHz, and the timeout goes with it.
		 */
		static constexpr uint32_t LSI_HZ = 32'000;

		template <nano_t T_timeout>
		static void Init()
		{
			constexpr uint64_t ticks = static_cast<uint64_t>(T_timeout) * LSI_HZ / SECOND;
			constexpr uint32_t divider = prescaler(ticks);
			constexpr uint64_t count = ticks >> (divider + 2);
			static_assert(count >= 1 && count <= MAX_COUNT, "a watchdog's timeout is at most 32 s");

			DBGMCU->APB4FZ1.Set<dbgmcu_apb4fz1_e::DBG_WDGLSD1>();

			IWDG_1->KR = KEY_START;
			IWDG_1->KR = KEY_UNLOCK;
			IWDG_1->PR = divider;
			IWDG_1->RLR = static_cast<uint32_t>(count - 1);
			while (IWDG_1->SR.Value() != 0)
			{
			}
			IWDG_1->KR = KEY_RELOAD;
		}

		static void Pet()
		{
			IWDG_1->KR = KEY_RELOAD;
		}

	private:
		static constexpr uint32_t KEY_RELOAD = 0xAAAA;

		static constexpr uint32_t KEY_UNLOCK = 0x5555;

		static constexpr uint32_t KEY_START = 0xCCCC;

		static constexpr uint32_t MAX_COUNT = 4096;

		static constexpr uint32_t MAX_PRESCALER = 6;

		/**
		 * The smallest prescaler the count fits under; it divides the LSI by 4 << prescaler.
		 */
		static constexpr uint32_t prescaler(const uint64_t ticks)
		{
			uint32_t at = 0;
			while (at < MAX_PRESCALER && (ticks >> (at + 2)) > MAX_COUNT)
				at++;
			return at;
		}
	};
}
