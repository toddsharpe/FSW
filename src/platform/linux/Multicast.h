#pragma once

#include <netinet/in.h>
#include <vector>

namespace Control::Linux::Multicast
{
	bool Init(const int argc, char* const* const argv);

	const std::vector<ip_mreqn>& Interfaces();

	const ip_mreqn& DstIf();
}
