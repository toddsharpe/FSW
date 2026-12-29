#include "Program.h"
#include "imports/node_id_enum.h"
#include "svc/general_svc.h"
#include "platform/NetConsole.h"
#include "platform/linux/Multicast.h"
#include "platform/linux/Node.h"
#include "ctrl_rt/Platform.h"
#include <tuple>

const char* Control::Linux::NodeName()
{
	return CONTROL_NODE_NAME;
}

Control::node_id_t Platform::GetNodeId()
{
	return static_cast<Control::node_id_t>(CONTROL_NODE_ID);
}

int main(const int argc, char** const argv)
{
	if (!Control::Linux::Multicast::Init(argc, argv))
		return 2;
	Platform::Init();

	if (!Platform::NetConsole::Init(CONTROL_CONSOLE))
		return 1;
	if (!CONTROL_NODE::Node::Init())
		return 1;
	if (!std::apply([](auto... task) { return (task.Init() && ...); }, CONTROL_NODE::tasks_t()))
		return 1;

	while (!Platform::Stopping())
	{
		CONTROL_NODE::Node::Dispatch();
		Platform::NetConsole::Send(Platform::GetNodeId(), CONTROL_NODE::Node::state.cycle.time);
		std::apply([](auto... task) { (task.Dispatch(), ...); }, CONTROL_NODE::tasks_t());
	}
	return 0;
}
