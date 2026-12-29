#include "nodes/motor/FinBoard.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/mcu/Pwm.h"
#include <algorithm>
#include <cmath>

// Two hobby servos: 1.5 ms every 20 ms is straight ahead, and 1 and 2 ms are 45° either way. They report nothing back, so a fin's position is what it was last told, and its current 0.
namespace
{
	using pwm_t = Stm32::Pwm<Control::Stm32h7::NucleoH755::CLOCKS, 20'000>;

	using servo_a_t = Stm32::AlternatePin<Stm32::gpio_port_t::C, 6, Stm32::AF3_TIM8>;

	using servo_b_t = Stm32::AlternatePin<Stm32::gpio_port_t::C, 7, Stm32::AF3_TIM8>;

	constexpr float CENTER = 1500.0f;

	constexpr float TRAVEL = 500.0f;

	constexpr float PER_DEGREE = TRAVEL / 45.0f;

	float position[2] = {};

	uint32_t pulse(const float degrees)
	{
		const float width = CENTER + std::clamp(degrees * PER_DEGREE, -TRAVEL, TRAVEL);
		return std::isnan(width) ? 0 : static_cast<uint32_t>(width);
	}
}

bool nighthawk::FinBoard::Init()
{
	pwm_t::Init();
	servo_a_t::Init(Stm32::GPIO_PWM);
	servo_b_t::Init(Stm32::GPIO_PWM);
	return true;
}

bool nighthawk::FinBoard::Read(Inputs& in)
{
	std::copy(std::begin(position), std::end(position), in.position);
	std::fill(std::begin(in.current), std::end(in.current), 0.0f);
	return true;
}

bool nighthawk::FinBoard::Write(const Outputs& out)
{
	if (!out.powered)
	{
		pwm_t::Set(0, 0);
		return true;
	}

	pwm_t::Set(pulse(out.target[0]), pulse(out.target[1]));
	std::copy(std::begin(out.target), std::end(out.target), position);
	return true;
}
