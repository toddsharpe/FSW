#pragma once

#include "platform/stm32h7/mcu/Gpio.h"

namespace nighthawk::PyroPins
{
	using fire_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 9>;

	using arm_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 11>;
}
