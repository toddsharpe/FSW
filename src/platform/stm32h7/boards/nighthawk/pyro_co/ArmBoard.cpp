#include "nodes/pyro_co/ArmBoard.h"
#include "platform/stm32h7/boards/nighthawk/PyroPins.h"

bool nighthawk::ArmBoard::Init()
{
	return true;
}

bool nighthawk::ArmBoard::Write(const bool arm)
{
	PyroPins::arm_t::Set(arm);
	return true;
}
