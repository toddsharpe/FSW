#include "nodes/fc/FcBoard.h"

// The flight computer has no IMU, barometer or parachute yet, so there is nothing to read or drive.

bool nighthawk::FcBoard::Init()
{
	return true;
}

bool nighthawk::FcBoard::Read(Inputs&)
{
	return false;
}

bool nighthawk::FcBoard::Write(const Outputs&)
{
	return false;
}
