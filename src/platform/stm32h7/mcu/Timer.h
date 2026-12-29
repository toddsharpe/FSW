#pragma once

#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/svd/STM32H755_TIM.h"

namespace Stm32
{
	enum class timer_inst_t
	{
		TIMER3,

		TIMER4,

		TIMER5
	};

	enum class master_mode_t
	{
		RESET = 0b000,

		ENABLE = 0b001,

		UPDATE = 0b010,

		COMPARE_PULSE = 0b011,

		OCR1 = 0b100,

		OCR2 = 0b101,

		OCR3 = 0b110,

		OCR4 = 0b111
	};

	enum class slave_mode_t
	{
		DISABLED = 0b0000,

		ENCODER_MODE1 = 0b0001,

		ENCODER_MODE2 = 0b0010,

		ENCODER_MODE3 = 0b0011,

		RESET = 0b0100,

		GATED = 0b0101,

		TRIGGER = 0b0110,

		EXT_CLOCK = 0b0111
	};

	enum class trigger_t
	{
		ITR0 = 0b0000,

		ITR1 = 0b0001,

		ITR2 = 0b0010,

		ITR3 = 0b0011,

		TI1_EDGE = 0b0100,

		TI1FP1 = 0b0101,

		TI2FP2 = 0b0110,

		ETRF = 0b0111,

		ITR4 = 0b1000,

		ITR5 = 0b1001,

		ITR6 = 0b1010,

		ITR7 = 0b1011,

		ITR8 = 0b1100,
	};

	struct timer_config_t
	{
		master_mode_t master_mode;

		slave_mode_t slave_mode;

		trigger_t trigger;
	};

	template<timer_inst_t T_inst>
	class Timer
	{
	public:
		template <timer_config_t T_config>
		static void Init()
		{
			volatile tim_t* const inst = get_instance();

			if constexpr (T_config.master_mode != master_mode_t::RESET)
			{
				inst->CR2 = tim_cr2_t::Build(
					tim_cr2_t::value_t<tim_cr2_e::MMS>(static_cast<uint32_t>(T_config.master_mode))
				);
			}

			if constexpr (T_config.slave_mode != slave_mode_t::DISABLED || T_config.trigger != trigger_t::ITR0)
			{
				constexpr uint32_t slave_mode = static_cast<uint32_t>(T_config.slave_mode);
				constexpr uint32_t trigger = static_cast<uint32_t>(T_config.trigger);
				inst->SMCR = tim_smcr_t::Build(
					tim_smcr_t::value_t<tim_smcr_e::SMS>(slave_mode & 0b111),
					tim_smcr_t::value_t<tim_smcr_e::SMS_3>(slave_mode >> 3),
					tim_smcr_t::value_t<tim_smcr_e::TS>(trigger & 0b111),
					tim_smcr_t::value_t<tim_smcr_e::TS_4_3>(trigger >> 3)
				);
			}

			inst->CR1 = tim_cr1_t::Build<tim_cr1_e::CEN>();
		}

		static uint32_t Count()
		{
			volatile tim_t* inst = get_instance();
			return inst->CNT.Value();
		}

		template <clocks_t T_clocks>
		static constexpr uint32_t GetClk()
		{
			return T_clocks.apb1_timer_clk;
		}

	private:
		static volatile tim_t* get_instance()
		{
			if constexpr (T_inst == timer_inst_t::TIMER3) return TIM_3;
			else if constexpr (T_inst == timer_inst_t::TIMER4) return TIM_4;
			else if constexpr (T_inst == timer_inst_t::TIMER5) return TIM_5;
			else static_assert(false);
		}
	};
}
