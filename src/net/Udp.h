#pragma once

#include "net/Net.h"
#include "net/Packet.h"

namespace Net::Udp
{
	void Receive(NetIf& net_if, Packet& packet);

	bool Send(NetIf& net_if, Packet& packet);
}
