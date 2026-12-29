#pragma once

#include <cstddef>
#include <cstdint>

namespace Boot
{
	/**
	 * The ring's size in bytes, a power of two.
	 */
	static constexpr size_t BOOT_LOG_SIZE = 2048;

	/**
	 * The bootrom's console, kept for the images it starts.
	 *
	 * The bootrom has no network, so the bootloader and the app each send on what it wrote since one of them last did.
	 *
	 * words holds the ring as whole little-endian words: SRAM2 holds back a narrower write, which a reset loses
	 *.
	 */
	struct boot_log_t
	{
		/**
		 * Bytes ever written, counting on past the ring's size.
		 */
		uint32_t head;

		/**
		 * Bytes ever sent, counting on past the ring's size, so head - sent is what waits.
		 */
		uint32_t sent;

		/**
		 * The ring as whole little-endian words.
		 */
		uint32_t words[BOOT_LOG_SIZE / 4];
	};
	static_assert(sizeof(boot_log_t) == 2056, "the linker script gives it 2056 bytes after nv_store");
	static_assert(
		(BOOT_LOG_SIZE & (BOOT_LOG_SIZE - 1)) == 0,
		"a power of two, so the ring stays whole when the counts wrap"
	);

	/**
	 * The log, right after nv_store in SRAM2 (Boot/NvStore.cpp).
	 *
	 * Volatile for nv_store's reason: another image wrote it.
	 */
	extern volatile boot_log_t boot_log;

	/**
	 * The byte the ring holds at a count.
	 *
	 * @param log The log.
	 * @param at A count of bytes written, which may run past the ring's size.
	 *
	 * @return The byte at that count, modulo the ring's size.
	 */
	inline uint8_t LogByte(const volatile boot_log_t& log, const uint32_t at)
	{
		const uint32_t index = at % BOOT_LOG_SIZE;
		return static_cast<uint8_t>(log.words[index / 4] >> (8 * (index % 4)));
	}

	/**
	 * Empties the log.
	 *
	 * After a power-on SRAM holds noise, so neither count means anything.
	 *
	 * @param log The log.
	 */
	void ResetLog(volatile boot_log_t& log);

	/**
	 * Appends bytes, a whole word at a time, over the oldest bytes once the ring is full.
	 *
	 * DrainLog sends only what the ring still holds.
	 *
	 * @param log The log.
	 * @param data The bytes.
	 * @param size How many bytes.
	 */
	void AppendLog(volatile boot_log_t& log, const uint8_t* data, size_t size);

	/**
	 * Hands each waiting stretch to send, oldest first, a chunk at a time, then counts all of it sent.
	 *
	 * Counts too far apart, noise from before a reset, send the ring once.
	 *
	 * @tparam T_send Takes `(const uint8_t* data, size_t count)`, a chunk of at most 64 bytes.
	 * @param log The log.
	 * @param send Where the bytes go.
	 */
	template <typename T_send>
	void DrainLog(volatile boot_log_t& log, T_send&& send)
	{
		/*
		 * Step 1: Start at the oldest byte waiting, or at the ring's oldest when the counts are too far apart.
		 */
		const uint32_t head = log.head;
		uint32_t from = head - log.sent > BOOT_LOG_SIZE ? head - static_cast<uint32_t>(BOOT_LOG_SIZE) : log.sent;

		/*
		 * Step 2: Send the waiting bytes a chunk at a time.
		 */
		uint8_t chunk[64];
		while (from != head)
		{
			size_t count = 0;
			while (count < sizeof(chunk) && from != head)
				chunk[count++] = LogByte(log, from++);
			send(chunk, count);
		}

		/*
		 * Step 3: Count all of it sent.
		 */
		log.sent = head;
	}
}
