#pragma once

#include "ctrl_rt/Net.h"
#include <cstddef>
#include <cstdint>

namespace Control::Stm32h7
{
	class UdpReceiver
	{
	public:
		bool Init(const Net::endpoint_t& endpoint, const size_t frames, const size_t size);

		size_t Read(uint8_t* const buffer, const size_t length);

	private:
		int fd = 0;
	};
}
