#pragma once

#include "net/Net.h"
#include "net/Packet.h"

namespace Net::Icmp
{
	void Receive(NetIf& net_if, Packet& packet);
}
