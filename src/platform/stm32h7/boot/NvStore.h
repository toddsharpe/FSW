#pragma once

#include <cstdint>
#include <type_traits>

namespace Boot
{
	/**
	 * "APP!" in app_request: the bootloader found the slots agree, so the next software reset goes to the application.
	 */
	static constexpr uint32_t APP_REQUEST = 0x21505041;

	/**
	 * "CHN!" in chain_request: a reset the bootloader asked for itself, so not a reason the board came up.
	 */
	static constexpr uint32_t CHAIN_REQUEST = 0x214E4843;

	/**
	 * What outlives an image: the first thing in SRAM2.
	 *
	 * No image loads or zeroes it, and each one's MPU leaves SRAM2 uncached, so every image and a warm reset see the same words.
	 */
	struct nv_store_t
	{
		/**
		 * The slot the bootrom started last, or SLOT_COUNT once it starts the app; before a software reset, the slot the bootloader asks it to try first.
		 */
		uint32_t slot_idx;

		/**
		 * APP_REQUEST when the next software reset should start the application; the bootrom spends it either way.
		 */
		uint32_t app_request;

		/**
		 * Why the chain last came up (Stm32 reset_reason_t), untouched by the hand-off reset.
		 */
		uint32_t reset_reason;

		/**
		 * Resets since power-on, counted by the bootrom, which restarts it at one after a power-on or brown-out.
		 */
		uint32_t boot_count;

		/**
		 * CHAIN_REQUEST when the bootloader asked for the reset itself; the bootrom clears it on every boot.
		 */
		uint32_t chain_request;

		/**
		 * The trust log's state as the bootrom last read it (Trust::StateOf), for the bootloader to report.
		 */
		uint32_t trust;
	};
	static_assert(
		std::is_trivially_copyable_v<nv_store_t>,
		"nothing here may need a constructor, since nothing ever runs one"
	);

	/**
	 * The store, at the start of SRAM2 (Boot/NvStore.cpp).
	 *
	 * Volatile because another image wrote it: without that, a program that never stores to it reads the zero static
	 * storage promises.
	 */
	extern volatile nv_store_t nv_store;

	/**
	 * Zeroes the store, a word at a time, after a power-on left noise in it.
	 *
	 * @param store The store.
	 */
	inline void ResetStore(volatile nv_store_t& store)
	{
		store.slot_idx = 0;
		store.app_request = 0;
		store.reset_reason = 0;
		store.boot_count = 0;
		store.chain_request = 0;
		store.trust = 0;
	}
}
