#include "nodes/pad/PadBoard.h"
#include "platform/stm32h7/mcu/Gpio.h"

// One line lets the clamps go while it is high. They report nothing back, so they are taken to be as they were last told.
namespace
{
	using release_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 13>;

	bool closed = true;
}

bool nighthawk::PadBoard::Init()
{
	release_t::Init(false);
	return true;
}

bool nighthawk::PadBoard::Read(Inputs& in)
{
	in.closed = closed;
	return true;
}

bool nighthawk::PadBoard::Write(const Outputs& out)
{
	release_t::Set(out.release);
	closed = !out.release;
	return true;
}
