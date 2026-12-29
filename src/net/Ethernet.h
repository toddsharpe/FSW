#pragma once

#include "net/Net.h"
#include "net/Packet.h"

namespace Net::Ethernet
{
	void Receive(NetIf& net_if, Packet& packet);

	bool Send(NetIf& net_if, Packet& packet);

	void Dispatch(NetIf& net_if);

	bool Allow(NetIf& net_if, const eth_mac_t& mac);
}
