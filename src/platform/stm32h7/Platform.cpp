#include "ctrl_rt/Platform.h"
#include "net/Net.h"
#include "net/Socket.h"
#include "platform/NetConsole.h"
#include "platform/stm32h7/Cycle.h"
#include "platform/stm32h7/Ipc.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/Rtt.h"
#include "platform/stm32h7/boot/BootLog.h"
#include "platform/stm32h7/mcu/Watchdog.h"

using Control::Stm32h7::NucleoH755;

extern "C" int _write(int, char* const text, const int length)
{
	Control::Stm32h7::Rtt::Write({ reinterpret_cast<const uint8_t*>(text), static_cast<size_t>(length) });
	Platform::NetConsole::Push(text, static_cast<size_t>(length));
	return length;
}

namespace
{
	void print_m4()
	{
		char lines[256];
		const size_t length = Control::Stm32h7::Ipc::PopLines(lines, sizeof(lines));
		if (length > 0)
			_write(1, lines, static_cast<int>(length));
	}

	void idle()
	{
		print_m4();
		Net::PreDispatch(NucleoH755::eth, Platform::GetTime());
	}
}

/**
 * Stops the node, by an exit or a fault, until the watchdog restarts the board. Once its console is open, the network goes on with that alone, so the ground reads why.
 */
extern "C" [[noreturn]] void _exit(int)
{
	NucleoH755::Fail();
	while (true)
	{
		if (!Platform::NetConsole::open)
			continue;

		const Control::nano_t now = Platform::GetTime();
		print_m4();
		Net::PreDispatch(NucleoH755::eth, now);
		Platform::NetConsole::Send(Platform::GetNodeId(), now);
		Net::Socket::Dispatch();
	}
}

void Platform::Init()
{
	NucleoH755::Init();
	Control::Stm32h7::Ipc::Reset();
	Boot::DrainLog(Boot::boot_log, [](const uint8_t* const text, const size_t length) { Platform::NetConsole::Push(reinterpret_cast<const char*>(text), length); });
#if defined(CONTROL_M4)
	NucleoH755::StartM4();
#endif

	NucleoH755::StartEthernet();
	Net::Init(NucleoH755::eth, NucleoH755::ADDRESS);
}

Control::nano_t Platform::GetTime()
{
	return NucleoH755::Now();
}

void Platform::SleepUntil(const Control::nano_t desired)
{
	while (GetTime() < desired)
		idle();
}

void Platform::SpinUntil(const Control::nano_t desired)
{
	while (GetTime() < desired)
		idle();
}

bool Platform::Stopping()
{
	return false;
}

void Platform::PreCycle()
{
	Net::PreDispatch(NucleoH755::eth, GetTime());
}

void Platform::PostCycle()
{
	const Control::nano_t now = GetTime();
	Net::Socket::Dispatch();
	NucleoH755::Heartbeat(now);
	print_m4();
	Stm32::Watchdog::Pet();
}
