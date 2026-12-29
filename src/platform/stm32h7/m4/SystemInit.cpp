#include "platform/stm32h7/mcu/Scb.h"
#include <cstdint>

extern "C" uint32_t g_pfnVectors[];

extern "C" void ExitRun0Mode(void)
{
}

extern "C" void SystemInit(void)
{
	Stm32::SCB->CPACR |= (3UL << (10 * 2)) | (3UL << (11 * 2));
	Stm32::SCB->VTOR = reinterpret_cast<uint32_t>(g_pfnVectors);
}
