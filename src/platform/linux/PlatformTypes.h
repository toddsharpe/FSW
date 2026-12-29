#pragma once

#include "platform/linux/TripleBuffer.h"
#include "platform/linux/UdpReceiver.h"
#include "platform/linux/UdpSender.h"

namespace Platform
{
	using UdpRx = Control::Linux::UdpReceiver;

	using UdpTx = Control::Linux::UdpSender;

	template <typename T>
	using TripleBuffer = Control::Linux::TripleBuffer<T>;
}
