#include "nighthawk/rocket/nodes/pyro_co/blocks/ArmLine_block.h"
#include "nodes/pyro_co/ArmBoard.h"

bool nighthawk::ArmLine::Init(const Inputs&, const Outputs&)
{
	return nighthawk::ArmBoard::Init();
}

void nighthawk::ArmLine::Run(const Inputs& in, const Outputs&)
{
	nighthawk::ArmBoard::Write(in.Arm);
}
