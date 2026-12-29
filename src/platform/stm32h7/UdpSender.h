#pragma once

#include "ctrl_rt/Net.h"
#include <cstddef>
#include <cstdint>

namespace Control::Stm32h7
{
	class UdpSender
	{
	public:
		bool Init(const Net::endpoint_t& endpoint);

		bool Write(const uint8_t* const frame, const size_t length);

	private:
		int fd = 0;
		Net::endpoint_t destination = { Net::ipv4_addr_t(0, 0, 0, 0), 0 };
	};
}
