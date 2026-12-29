#pragma once

#include "net/Net.h"
#include "net/Packet.h"

namespace Net::IPv4
{
	void Receive(NetIf& net_if, Packet& packet);

	bool Send(NetIf& net_if, Packet& packet);

	bool Join(NetIf& net_if, const ipv4_addr_t group);
}
