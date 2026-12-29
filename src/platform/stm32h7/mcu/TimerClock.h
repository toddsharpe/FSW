#pragma once

#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include "platform/stm32h7/mcu/Timer.h"
#include "ctrl_rt/Time.h"
#include <numeric>

namespace Stm32
{
	template <clocks_t T_clocks>
	class TimerClock
	{
	public:
		using master_t = Timer<timer_inst_t::TIMER3>;

		using slave0_t = Timer<timer_inst_t::TIMER4>;

		using slave1_t = Timer<timer_inst_t::TIMER5>;

		void Init()
		{
			static_assert(master_t::GetClk<T_clocks>() == slave0_t::GetClk<T_clocks>());
			static_assert(slave1_t::GetClk<T_clocks>() == slave0_t::GetClk<T_clocks>());

			EnablePeripheralClock<rcc_apb1lenr_e::TIM3EN, rcc_apb1lenr_e::TIM4EN, rcc_apb1lenr_e::TIM5EN>(
				RCC->APB1LENR
			);

			slave1_t::Init<SLAVE1_CONFIG>();
			slave0_t::Init<SLAVE0_CONFIG>();

			master_t::Init<MASTER_CONFIG>();
		}

		Control::nano_t GetTime() const
		{
			uint16_t low = 0;
			uint16_t med = 0;
			uint32_t high = 0;

			do
			{
				high = slave1_t::Count();
				med = slave0_t::Count();
				low = master_t::Count();
			} while(high != slave1_t::Count() || med != slave0_t::Count());

			const uint64_t time = static_cast<uint64_t>(high) << 32 | static_cast<uint64_t>(med) << 16 | static_cast<uint64_t>(low);
			return time * NS_MUL / NS_DIV;
		}

	private:
		static constexpr timer_config_t MASTER_CONFIG =
		{
			.master_mode = master_mode_t::UPDATE,
			.slave_mode = slave_mode_t::DISABLED,
			.trigger = trigger_t::ITR0
		};

		static constexpr timer_config_t SLAVE0_CONFIG =
		{
			.master_mode = master_mode_t::UPDATE,
			.slave_mode = slave_mode_t::EXT_CLOCK,
			.trigger = trigger_t::ITR2
		};

		static constexpr timer_config_t SLAVE1_CONFIG =
		{
			.master_mode = master_mode_t::RESET,
			.slave_mode = slave_mode_t::EXT_CLOCK,
			.trigger = trigger_t::ITR3
		};

		static constexpr uint32_t FREQ_HZ = master_t::GetClk<T_clocks>();
		static_assert(FREQ_HZ % 1'000'000 == 0);

		static constexpr uint32_t FREQ_MHZ = master_t::GetClk<T_clocks>() / 1'000'000;

		static constexpr uint32_t NS_GCD = std::gcd(static_cast<uint32_t>(1000), FREQ_MHZ);

		static constexpr uint32_t NS_MUL = 1000 / NS_GCD;

		static constexpr uint32_t NS_DIV = FREQ_MHZ / NS_GCD;
	};
}
