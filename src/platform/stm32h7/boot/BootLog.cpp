#include "platform/stm32h7/boot/BootLog.h"

void Boot::ResetLog(volatile boot_log_t& log)
{
	log.head = 0;
	log.sent = 0;
}

/**
 * A word's first byte starts it afresh, so a word never written since power-on, whose ECC is noise, is never read.
 */
void Boot::AppendLog(volatile boot_log_t& log, const uint8_t* const data, const size_t size)
{
	/*
	 * Step 1: Write each byte into its word, the word's first byte starting it afresh.
	 */
	uint32_t head = log.head;
	for (size_t i = 0; i < size; i++)
	{
		const uint32_t index = head % BOOT_LOG_SIZE;
		const uint32_t shift = 8 * (index % 4);
		const uint32_t word = index % 4 == 0 ? 0 : log.words[index / 4];
		log.words[index / 4] = (word & ~(0xFFu << shift)) | (static_cast<uint32_t>(data[i]) << shift);
		head++;
	}

	/*
	 * Step 2: Count the bytes written.
	 */
	log.head = head;
}
