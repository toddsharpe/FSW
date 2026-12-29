#include "platform/stm32h7/UdpReceiver.h"
#include "platform/stm32h7/UdpSender.h"
#include <cstdio>

namespace
{
	void say(const char* const side, const Net::endpoint_t& endpoint)
	{
		printf("udp %s %u.%u.%u.%u:%u: no network on the M4\n", side, endpoint.addr.bytes[3], endpoint.addr.bytes[2], endpoint.addr.bytes[1], endpoint.addr.bytes[0], endpoint.port);
	}
}

bool Control::Stm32h7::UdpReceiver::Init(const Net::endpoint_t& endpoint, const size_t, const size_t)
{
	say("rx", endpoint);
	return true;
}

size_t Control::Stm32h7::UdpReceiver::Read(uint8_t* const, const size_t)
{
	return 0;
}

bool Control::Stm32h7::UdpSender::Init(const Net::endpoint_t& endpoint)
{
	say("tx", endpoint);
	return true;
}

bool Control::Stm32h7::UdpSender::Write(const uint8_t* const, const size_t)
{
	return false;
}
