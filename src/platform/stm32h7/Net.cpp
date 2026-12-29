#include "net/Net.h"
#include "core/BlockAllocator.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include "platform/stm32h7/mcu/Mpu.h"

namespace Net
{
	static constexpr size_t TX_RES = 32 * 1024;

	STM32_DMA_MEMORY DMA_ALIGN uint8_t tx_buffer[TX_RES] = {};

	BlockAllocator tx_allocator(tx_buffer);

	static constexpr size_t RX_RES = 32 * 1024;

	STM32_DMA_MEMORY DMA_ALIGN uint8_t rx_buffer[RX_RES] = {};

	BlockAllocator rx_allocator(rx_buffer);

	const buffer_t AllocTx(const size_t bytes)
	{
		const buffer_t buffer = tx_allocator.Alloc(bytes);
		if (buffer.empty())
			stack_stats.pool_tx_empty++;
		return buffer;
	}

	const buffer_t AllocRx(const size_t bytes)
	{
		const buffer_t buffer = rx_allocator.Alloc(bytes);
		if (buffer.empty())
			stack_stats.pool_rx_empty++;
		return buffer;
	}

	void FreeTx(const buffer_t buffer)
	{
		tx_allocator.Free(buffer);
	}

	void FreeRx(const buffer_t buffer)
	{
		rx_allocator.Free(buffer);
	}
}
