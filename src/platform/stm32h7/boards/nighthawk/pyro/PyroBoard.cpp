#include "nodes/pyro/PyroBoard.h"
#include "platform/stm32h7/boards/nighthawk/PyroPins.h"

namespace
{
	bool burnt = false;
}

bool nighthawk::PyroBoard::Init()
{
	PyroPins::fire_t::Init(false);
	PyroPins::arm_t::Init(false);
	return true;
}

bool nighthawk::PyroBoard::Read(Inputs& in)
{
	in.continuity = !burnt;
	in.voltage = 12.0f;
	return true;
}

bool nighthawk::PyroBoard::Write(const Outputs& out)
{
	PyroPins::fire_t::Set(out.fire);
	if (out.arm && out.fire)
		burnt = true;
	return true;
}
