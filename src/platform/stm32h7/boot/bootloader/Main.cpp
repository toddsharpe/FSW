#include "imports/node_id_enum.h"
#include "svc/general_svc.h"
#include "ctrl_rt/Platform.h"
#include "platform/NetConsole.h"
#include "platform/stm32h7/Cycle.h"
#include "platform/stm32h7/boot/Layout.h"
#include "platform/stm32h7/boot/NvStore.h"
#include "platform/stm32h7/boot/bootloader/Fetch.h"
#include "platform/stm32h7/mcu/Scb.h"
#include <cstdio>

/**
 * The bootloader, which keeps the board's images as the ground has them and then has the bootrom start the app.
 *
 * It does the same in every slot. It holds the three slots against the ground's bootloader, and when any differs it writes the next slot and resets into it, until all three agree. Then it does the same for the app, the image named for the node the board's id says. A ground that does not answer leaves the board with what it has.
 *
 * It checks no signature: it only writes flash and asks for a reset, and the bootrom refuses what is not signed.
 */
using namespace Boot;

namespace
{
	constexpr nano_t CYCLE = SECOND / 1000;

	enum class state_t
	{
		CHECK_SLOTS,
		UPDATE_SLOT,
		CHECK_APP,
		UPDATE_APP
	};

	state_t state = state_t::CHECK_SLOTS;
	Check slots;
	Check app;
	Update<Stm32::flash_bank1_t> slot_update;
	Update<Stm32::flash_bank2_t> app_update;

	/**
	 * The app's image on the ground, named for the node the board is, as pyro1.img. Empty when its id is no node's.
	 */
	char app_image[Net::Tftp::MAX_FILENAME - sizeof(".md5")];

	/**
	 * Runs the platform and sends the console, as the end of a node's cycle does.
	 */
	void end_cycle(const nano_t now)
	{
		Platform::NetConsole::Send(Platform::GetNodeId(), now);
		Platform::PostCycle();
		Platform::SleepUntil(now + CYCLE);
	}

	/**
	 * Leaves for the bootrom, which reads the note after the reset.
	 *
	 * @param slot The slot to start, or to go back to when the app is not valid.
	 * @param request APP_REQUEST to start the app, or 0.
	 */
	[[noreturn]] void leave(const uint32_t slot, const uint32_t request)
	{
		printf("Bootloader: Rebooting.\n");
		const nano_t end = Platform::GetTime() + SECOND / 20;
		while (Platform::GetTime() < end)
		{
			Platform::PreCycle();
			end_cycle(Platform::GetTime());
		}
		nv_store.slot_idx = slot;
		nv_store.app_request = request;
		nv_store.chain_request = CHAIN_REQUEST;
		Stm32::Scb::SystemReset();
	}

	[[noreturn]] void launch()
	{
		leave(nv_store.slot_idx, APP_REQUEST);
	}

	void step(const nano_t now)
	{
		const uint32_t slot = nv_store.slot_idx;
		const uint32_t next = (slot + 1) % SLOT_COUNT;
		switch (state)
		{
			case state_t::CHECK_SLOTS:
				switch (slots.Step(BOOTLOADER_IMAGE, now))
				{
					case progress_t::DONE:
						state = state_t::CHECK_APP;
						for (uint32_t i = 0; i < SLOT_COUNT; i++)
						{
							char place[8];
							snprintf(place, sizeof(place), "Slot%lu", static_cast<unsigned long>(i));
							if (!slots.Matches(place, Slot(i), SLOT_SIZE))
								state = state_t::UPDATE_SLOT;
						}
						return;

					case progress_t::FAILED:
						launch();

					default:
						return;
				}

			case state_t::UPDATE_SLOT:
				switch (slot_update.Step(BOOTLOADER_IMAGE, Slot(next), SLOT_SIZE, slots.Length(), now))
				{
					case progress_t::DONE:
						leave(next, 0);

					case progress_t::FAILED:
						leave(0, 0);

					default:
						return;
				}

			case state_t::CHECK_APP:
				if (app_image[0] == '\0')
				{
					printf("Bootloader: No node has id %u\n", Platform::GetNodeId());
					launch();
				}
				switch (app.Step(app_image, now))
				{
					case progress_t::DONE:
						if (app.Matches("App", APP_BASE, APP_SIZE))
							launch();
						state = state_t::UPDATE_APP;
						return;

					case progress_t::FAILED:
						launch();

					default:
						return;
				}

			case state_t::UPDATE_APP:
				switch (app_update.Step(app_image, APP_BASE, APP_SIZE, app.Length(), now))
				{
					case progress_t::DONE:
						launch();

					case progress_t::FAILED:
						leave(0, 0);

					default:
						return;
				}
		}
	}
}

int main()
{
	Platform::Init();
	printf("Bootloader: Boot slot %lu\n", static_cast<unsigned long>(nv_store.slot_idx));
	const CONTROL_NODE_ID_T node = static_cast<CONTROL_NODE_ID_T>(Platform::GetNodeId());
	if (is_valid(node))
		snprintf(app_image, sizeof(app_image), "%s.img", to_str(node).data());
	if (!Platform::NetConsole::Init(CONTROL_CONSOLE))
		printf("Bootloader: No console on the network\n");

	while (true)
	{
		Platform::PreCycle();
		const nano_t now = Platform::GetTime();
		step(now);
		end_cycle(now);
	}
}
