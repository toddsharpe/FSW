#pragma once

#include "net/Net.h"
#include "net/Packet.h"

namespace Net::Arp
{
	void Receive(NetIf& net_if, Packet& packet);

	bool Send(NetIf& net_if, Packet& packet);
}
