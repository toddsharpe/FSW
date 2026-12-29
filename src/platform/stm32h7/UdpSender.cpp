#include "platform/stm32h7/UdpSender.h"
#include "net/Net.h"
#include "net/Socket.h"
#include "platform/stm32h7/NucleoH755.h"
#include <cstdio>

using Control::Stm32h7::NucleoH755;

namespace
{
	void say(const Net::endpoint_t& endpoint, const char* const what)
	{
		printf("udp tx %u.%u.%u.%u:%u: %s\n", endpoint.addr.bytes[3], endpoint.addr.bytes[2], endpoint.addr.bytes[1], endpoint.addr.bytes[0], endpoint.port, what);
	}
}

bool Control::Stm32h7::UdpSender::Init(const Net::endpoint_t& endpoint)
{
	destination = endpoint;
	fd = Net::Socket::Create(NucleoH755::eth, Net::proto_t::UDP);
	if (fd == Net::Socket::CLOSED_FD)
	{
		say(endpoint, "no socket left");
		return false;
	}
	return Net::Socket::Bind(fd, { Net::EMPTY, Net::RandPort() });
}

bool Control::Stm32h7::UdpSender::Write(const uint8_t* const frame, const size_t length)
{
	return Net::Socket::SendTo(fd, frame, length, destination);
}
