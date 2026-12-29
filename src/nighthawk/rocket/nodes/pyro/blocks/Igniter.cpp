#include "nighthawk/rocket/nodes/pyro/blocks/Igniter_block.h"
#include "nodes/pyro/PyroBoard.h"
#include <cstdio>

bool nighthawk::Igniter::Init(const Inputs&, const Outputs&)
{
	return nighthawk::PyroBoard::Init();
}

void nighthawk::Igniter::Run(const Inputs& in, const Outputs& out)
{
	nighthawk::PyroBoard::Write({ in.Arm, in.Fire });

	nighthawk::PyroBoard::Inputs read = { out.igniter.continuity, out.supply.voltage };
	nighthawk::PyroBoard::Read(read);

	if (in.Arm && in.Fire && out.igniter.continuity && !read.continuity && !out.igniter.fired)
	{
		out.igniter.fired = true;
		printf("igniter fired\n");
	}
	out.igniter.continuity = read.continuity;
	out.supply.voltage = read.voltage;
}
