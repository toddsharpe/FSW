#pragma once

#include "platform/stm32h7/TripleBuffer.h"
#include "platform/stm32h7/UdpReceiver.h"
#include "platform/stm32h7/UdpSender.h"

namespace Platform
{
	using UdpRx = Control::Stm32h7::UdpReceiver;

	using UdpTx = Control::Stm32h7::UdpSender;

	template <typename T>
	using TripleBuffer = Control::Stm32h7::TripleBuffer<T>;
}
