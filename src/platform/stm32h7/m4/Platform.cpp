#include "ctrl_rt/Platform.h"
#include "platform/stm32h7/Cycle.h"
#include "platform/stm32h7/Ipc.h"
#include "platform/stm32h7/NucleoH755.h"
#include <cstdlib>

using Control::Stm32h7::NucleoH755;

extern "C" int _write(int, char* const text, const int length)
{
	Control::Stm32h7::Ipc::Push(text, static_cast<size_t>(length));
	return length;
}

extern "C" [[noreturn]] void _exit(int)
{
	NucleoH755::Fail();
	while (true)
	{
	}
}

void Platform::Init()
{
	if (!Control::Stm32h7::Ipc::Ready())
		_exit(EXIT_FAILURE);
}

Control::nano_t Platform::GetTime()
{
	return NucleoH755::Now();
}

void Platform::SleepUntil(const Control::nano_t desired)
{
	while (GetTime() < desired)
	{
	}
}

void Platform::SpinUntil(const Control::nano_t desired)
{
	while (GetTime() < desired)
	{
	}
}

bool Platform::Stopping()
{
	return false;
}

void Platform::PreCycle()
{
}

void Platform::PostCycle()
{
	const Control::nano_t now = GetTime();
	NucleoH755::yellow_t::Set(now % (Control::SECOND / 2) < Control::SECOND / 4);
}
