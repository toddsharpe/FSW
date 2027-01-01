#pragma once

#include "platform/stm32h7/Ipc.h"
#include "platform/stm32h7/mcu/Cache.h"
#include "platform/stm32h7/mcu/Mpu.h"
#include "platform/stm32h7/mcu/Scb.h"
#include <cstdint>

extern "C" uint32_t g_pfnVectors[];

namespace Stm32
{
	template <typename T_rcc>
	inline void StartCore()
	{
		SCB->VTOR = reinterpret_cast<uint32_t>(g_pfnVectors);

		MpuRegion<DMA_MEMORY_BASE, DMA_MEMORY_SIZE>::MarkUncached();
		MpuRegion<Control::Stm32h7::Ipc::BASE, Control::Stm32h7::Ipc::SIZE, 1>::MarkUncached();
		MpuRegion<SYSTEM_MEMORY_BASE, SYSTEM_MEMORY_SIZE, 2>::MarkUnspeculated();
		Mpu::Enable();
		Cache::Enable();

		T_rcc::Init();
	}
}
