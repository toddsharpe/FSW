#pragma once

#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include "platform/stm32h7/svd/STM32H755_TIM_ADV.h"
#include <cstdint>

namespace Stm32
{
	/**
	 * TIM8's channels 1 and 2 as pulses, one every T_period microseconds. It counts microseconds, so a channel's compare is its pulse's width; a new one starts with the next period, and 0 is no pulse.
	 */
	template <clocks_t T_clocks, uint32_t T_period>
	class Pwm
	{
		Pwm() = delete;

	public:
		static void Init()
		{
			EnablePeripheralClock<rcc_apb2enr_e::TIM8EN>(RCC->APB2ENR);

			TIM_8->PSC = T_clocks.apb2_timer_clk / TICK_HZ - 1;
			TIM_8->ARR = T_period - 1;
			TIM_8->CCMR1 = tim_adv_ccmr1_output_t::Build(
				tim_adv_ccmr1_output_t::value_t<tim_adv_ccmr1_output_e::OC1M>(PWM_MODE_1),
				tim_adv_ccmr1_output_t::value_t<tim_adv_ccmr1_output_e::OC1PE>(1),
				tim_adv_ccmr1_output_t::value_t<tim_adv_ccmr1_output_e::OC2M>(PWM_MODE_1),
				tim_adv_ccmr1_output_t::value_t<tim_adv_ccmr1_output_e::OC2PE>(1)
			);
			TIM_8->CCER = tim_adv_ccer_t::Build<tim_adv_ccer_e::CC1E, tim_adv_ccer_e::CC2E>();
			// An update loads the prescaler and the compares.
			TIM_8->EGR.Set<tim_adv_egr_e::UG>();
			TIM_8->BDTR.Set<tim_adv_bdtr_e::MOE>();
			TIM_8->CR1 = tim_adv_cr1_t::Build<tim_adv_cr1_e::ARPE, tim_adv_cr1_e::CEN>();
		}

		static void Set(const uint32_t channel1, const uint32_t channel2)
		{
			TIM_8->CCR1 = channel1;
			TIM_8->CCR2 = channel2;
		}

	private:
		static constexpr uint32_t TICK_HZ = 1'000'000;
		static_assert(T_clocks.apb2_timer_clk % TICK_HZ == 0, "TIM8's clock is a whole number of MHz");
		static_assert(T_period > 0 && T_period <= 0x10000, "TIM8 counts 16 bits");

		static constexpr uint32_t PWM_MODE_1 = 0b110;
	};
}
