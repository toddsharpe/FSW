#include "nodes/pad/PadBoard.h"

namespace
{
	bool closed = true;
}

bool nighthawk::PadBoard::Init()
{
	return true;
}

bool nighthawk::PadBoard::Read(Inputs& in)
{
	in.closed = closed;
	return true;
}

bool nighthawk::PadBoard::Write(const Outputs& out)
{
	closed = !out.release;
	return true;
}
