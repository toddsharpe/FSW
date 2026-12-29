#include "nighthawk/ship/nodes/pad/blocks/Clamps_block.h"
#include "nodes/pad/PadBoard.h"

bool nighthawk::Clamps::Init(const Inputs&, const Outputs&)
{
	return nighthawk::PadBoard::Init();
}

void nighthawk::Clamps::Run(const Inputs& in, const Outputs& out)
{
	nighthawk::PadBoard::Write({ in.Release });

	nighthawk::PadBoard::Inputs read = { out.clamps.closed };
	nighthawk::PadBoard::Read(read);
	out.clamps.closed = read.closed;
}
