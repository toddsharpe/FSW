#include "Program.h"
#if defined(CONTROL_CORE_M7)
#include "svc/general_svc.h"
#include "platform/NetConsole.h"
#endif
#include "platform/stm32h7/Cycle.h"
#include "platform/stm32h7/NucleoH755.h"
#include "ctrl_rt/Platform.h"
#include <cstdio>
#include <cstdlib>
#include <tuple>

using Control::Stm32h7::NucleoH755;

namespace
{
	[[noreturn]] void halt(const char* const why)
	{
		printf("%s: %s\n", CONTROL_NODE_NAME, why);
		std::exit(EXIT_FAILURE);
	}
}

int main()
{
	Platform::Init();
#if defined(CONTROL_CORE_M4)
	printf("%s on %s, M4 at %lu MHz\n", CONTROL_NODE_NAME, NucleoH755::NAME, static_cast<unsigned long>(NucleoH755::CLOCKS.hbp_clk / 1'000'000));
#else
	printf("%s on %s, M7 at %lu MHz\n", CONTROL_NODE_NAME, NucleoH755::NAME, static_cast<unsigned long>(NucleoH755::CLOCKS.sys_clk / 1'000'000));
#endif

#if defined(CONTROL_CORE_M7)
	if (!Platform::NetConsole::Init(CONTROL_CONSOLE))
		halt("console init failed");
#endif
	if (!CONTROL_NODE::Node::Init())
		halt("node init failed");
	if (!std::apply([](auto... task) { return (task.Init() && ...); }, CONTROL_NODE::tasks_t()))
		halt("task init failed");

	while (!Platform::Stopping())
	{
		Platform::PreCycle();
		CONTROL_NODE::Node::Dispatch();
#if defined(CONTROL_CORE_M7)
		Platform::NetConsole::Send(Platform::GetNodeId(), CONTROL_NODE::Node::state.cycle.time);
#endif
		Platform::PostCycle();
		std::apply([](auto... task) { (task.Dispatch(), ...); }, CONTROL_NODE::tasks_t());
	}
	halt("stopped");
}
