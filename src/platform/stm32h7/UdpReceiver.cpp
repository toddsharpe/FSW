#include "platform/stm32h7/UdpReceiver.h"
#include "net/Net.h"
#include "net/IPv4.h"
#include "net/Socket.h"
#include "platform/stm32h7/NucleoH755.h"
#include <cstdio>

using Control::Stm32h7::NucleoH755;

namespace
{
	void say(const Net::endpoint_t& endpoint, const char* const what)
	{
		printf("udp rx %u.%u.%u.%u:%u: %s\n", endpoint.addr.bytes[3], endpoint.addr.bytes[2], endpoint.addr.bytes[1], endpoint.addr.bytes[0], endpoint.port, what);
	}
}

bool Control::Stm32h7::UdpReceiver::Init(const Net::endpoint_t& endpoint, const size_t frames, const size_t)
{
	if (frames > Net::Socket::SOCKET_RX_ENTRIES)
		say(endpoint, "holds fewer frames than asked for");

	fd = Net::Socket::Create(NucleoH755::eth, Net::proto_t::UDP);
	if (fd == Net::Socket::CLOSED_FD)
	{
		say(endpoint, "no socket left");
		return false;
	}

	const bool group = Net::IsMulticast(endpoint.addr);
	if (!Net::Socket::Bind(fd, { group ? endpoint.addr : Net::EMPTY, endpoint.port }))
		return false;

	if (group && !Net::IPv4::Join(NucleoH755::eth, endpoint.addr))
	{
		say(endpoint, "could not join the group");
		return false;
	}
	return true;
}

size_t Control::Stm32h7::UdpReceiver::Read(uint8_t* const buffer, const size_t length)
{
	size_t read = 0;
	return Net::Socket::Recv(fd, buffer, length, read, nullptr) ? read : 0;
}
