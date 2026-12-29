#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/mcu/Mpu.h"

Stm32::eth_mac_dma_t Control::Stm32h7::NucleoH755::mac_dma STM32_DMA_MEMORY;

extern "C" void ExitRun0Mode(void)
{
	Stm32::Pwr::SelectSupply<Control::Stm32h7::NucleoH755::RCC_CONFIG.supply>();
}
