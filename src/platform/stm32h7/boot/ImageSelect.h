#pragma once

#include "platform/stm32h7/boot/Image.h"
#include "platform/stm32h7/boot/ImageValidate.h"
#include "platform/stm32h7/boot/NvStore.h"
#include "platform/stm32h7/boot/Trust.h"
#include <cstdint>
#include <cstdio>

namespace Boot
{
	/**
	 * What the bootrom runs next.
	 */
	enum class boot_target_t
	{
		/**
		 * Nothing is valid, so the bootrom halts.
		 */
		NONE,

		/**
		 * The application.
		 */
		APP,

		/**
		 * A boot slot's bootloader.
		 */
		SLOT
	};

	/**
	 * What the bootrom runs next, and from which slot.
	 */
	struct boot_choice_t
	{
		/**
		 * The application, a slot, or nothing.
		 */
		boot_target_t target;

		/**
		 * The slot, when target is SLOT.
		 */
		uint32_t slot;
	};

	/**
	 * Chooses what the bootrom runs: the application when asked for and valid, else the first valid boot slot.
	 *
	 * An image counts only when signed by a key the board takes.
	 *
	 * The app request is spent whether or not the application checks out, so a bad one cannot trap the board in a
	 * reset loop.
	 *
	 * @tparam T_flash Reads the stored images a stretch at a time, saying whether each read clean (Stm32::Flash).
	 * @param software The reset was a software reset: an image asking for the application or a slot.
	 * @param watchdog The reset was the watchdog's. When it stopped a slot's bootloader, the slots are tried backwards from the one before it.
	 * @param store The store, whose app request this spends and whose slot starts the search.
	 * @param trust The keys the board takes.
	 *
	 * @return The application, a slot, or none when nothing is valid.
	 */
	template <typename T_flash>
	boot_choice_t SelectImage(const bool software, const bool watchdog, volatile nv_store_t& store, const Trust::trust_t& trust)
	{
		/*
		 * Step 1: Run the application when a software reset asked for it and it checks out, spending the request.
		 */
		image_header_t header;
		if (software && store.app_request == APP_REQUEST)
		{
			store.app_request = 0;
			printf("Bootrom: trying the app\n");
			if (ValidateImage<T_flash>("app", APP_BASE, APP_ROOM, trust, header))
				return { boot_target_t::APP, 0 };
		}

		/*
		 * Step 2: Try each slot from the one a software reset asked for, or back from the one the watchdog stopped, else from slot 0, and none when none is valid.
		 */
		const bool back = watchdog && store.slot_idx < SLOT_COUNT;
		const uint32_t step = back ? SLOT_COUNT - 1 : 1;
		const uint32_t first = software ? store.slot_idx : back ? store.slot_idx + step : 0;
		for (uint32_t n = 0; n < SLOT_COUNT; n++)
		{
			const uint32_t slot = (first + n * step) % SLOT_COUNT;
			char what[8];
			snprintf(what, sizeof(what), "slot %lu", static_cast<unsigned long>(slot));
			printf("Bootrom: trying %s\n", what);
			if (!ValidateImage<T_flash>(what, Slot(slot), SLOT_ROOM, trust, header))
				continue;

			return { boot_target_t::SLOT, slot };
		}

		return { boot_target_t::NONE, 0 };
	}
}
