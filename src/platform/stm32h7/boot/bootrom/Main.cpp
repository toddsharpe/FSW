#include "platform/stm32h7/Rtt.h"
#include "platform/stm32h7/boot/BootLog.h"
#include "platform/stm32h7/boot/Image.h"
#include "platform/stm32h7/boot/ImageSelect.h"
#include "platform/stm32h7/boot/NvStore.h"
#include "platform/stm32h7/boot/Trust.h"
#include "platform/stm32h7/boot/TrustedKeys.h"
#include "platform/stm32h7/mcu/Cache.h"
#include "platform/stm32h7/mcu/Flash.h"
#include "platform/stm32h7/mcu/Pwr.h"
#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/Scb.h"
#include "platform/stm32h7/mcu/Watchdog.h"
#include <cstdio>
#include <cstring>

/**
 * The bootrom, the first program the M7 runs and the only judge of what runs after it.
 *
 * It starts the app when the bootloader left word to, and otherwise the bootloader in the first valid slot. Valid is signed by a key the board takes. It sets up no clocks, no data cache and no board, so it runs from the 64 MHz the chip starts on.
 */
using namespace Boot;
using namespace Boot::Trust;
using namespace Stm32;

namespace
{
	/**
	 * How long the M7's program has between pets.
	 */
	constexpr nano_t WATCHDOG_TIMEOUT = 10 * SECOND;

	/**
	 * The trust log's words, in this program's own flash bank: a write stalls the core until the word is down.
	 */
	struct TrustLog
	{
		static bool Write(const uint32_t index, const key_hash_t& key)
		{
			flash_bank1_t::Unlock();
			const bool ok = flash_bank1_t::WriteWord(TRUST_BASE - flash_bank1_t::BASE + index * TRUST_WORD_SIZE, key.bytes);
			flash_bank1_t::Lock();
			return ok;
		}
	};

	/**
	 * Stops for good: no slot holds a bootloader it may run, and only a probe can give it one.
	 */
	[[noreturn]] void halt()
	{
		__DSB();
		while (true)
		{
		}
	}

	/**
	 * Copies a valid image's programs to where they run, starts the watchdog, and starts the M7's. The M7's program starts the M4's.
	 *
	 * @param image Where the image is in flash.
	 */
	[[noreturn]] void start(const uintptr_t image)
	{
		const uintptr_t body = image + HEADER_SIZE;
		programs_t programs;
		memcpy(&programs, reinterpret_cast<const void*>(body), sizeof(programs));
		const uintptr_t m7 = body + sizeof(programs);
		memcpy(reinterpret_cast<void*>(M7_BASE), reinterpret_cast<const void*>(m7), programs.m7_length);
		memcpy(reinterpret_cast<void*>(M4_BASE), reinterpret_cast<const void*>(m7 + programs.m7_length), programs.m4_length);
		printf("Bootrom: %lu bytes for the M7, %lu for the M4\n", static_cast<unsigned long>(programs.m7_length), static_cast<unsigned long>(programs.m4_length));

		Watchdog::Init<WATCHDOG_TIMEOUT>();

		Cache::DisableInstruction();
		const uint32_t* const vectors = reinterpret_cast<const uint32_t*>(M7_BASE);
		const uint32_t sp = vectors[0];
		const uint32_t pc = vectors[1];
		SCB->VTOR = M7_BASE;
		__asm volatile ("dsb sy\n\tisb sy\n\tmsr msp, %0\n\tbx %1" :: "r"(sp), "r"(pc) : "memory");
		__builtin_unreachable();
	}

	void print_trust(const trust_t& trust)
	{
		for (uint32_t i = 0; i < trust.count; i++)
		{
			const key_hash_t& key = trust.keys[i];
			const char* const name = trust.pending && key == trust.next ? "pending" : key == TEST_KEY_HASH ? "test" : key == PROD_KEY_HASH ? "prod" : "committed";
			printf("Bootrom: takes %s %02x%02x%02x%02x%02x%02x%02x%02x\n", name, key.bytes[0], key.bytes[1], key.bytes[2], key.bytes[3], key.bytes[4], key.bytes[5], key.bytes[6], key.bytes[7]);
		}
	}
}

/**
 * What it prints goes to RTT, and waits in the boot log for the program it starts to send over the network.
 */
extern "C" int _write(int, char* const text, const int length)
{
	const ro_buffer_t bytes(reinterpret_cast<const uint8_t*>(text), static_cast<size_t>(length));
	Control::Stm32h7::Rtt::Write(bytes);
	AppendLog(boot_log, bytes.data(), bytes.size());
	return length;
}

/**
 * Chooses the supply before anything is written to RAM. The board's own programs do so again, with the same choice.
 */
extern "C" void ExitRun0Mode(void)
{
	Pwr::SelectSupply<pwr_supply_t::DIRECT_SMPS>();
}

int main()
{
	Cache::EnableInstruction();

	/*
	 * SRAM2 holds noise after a power-on or a brown-out. After any other reset it holds what the last program left there.
	 */
	const reset_reason_t reason = RccBase::GetResetReason();
	RccBase::ClearResetReason();
	const bool cold = reason == reset_reason_t::POWER_ON || reason == reset_reason_t::BROWN_OUT;
	const bool software = reason == reset_reason_t::SOFTWARE;
	if (cold)
	{
		ResetLog(boot_log);
		ResetStore(nv_store);
	}
	if (!software && reason != reset_reason_t::WATCHDOG)
		Control::Stm32h7::Rtt::Reset();
	setvbuf(stdout, nullptr, _IOLBF, 0);

	/*
	 * A reset the bootloader asked for to go on with the chain is not one the board came up by.
	 */
	const bool chain = software && nv_store.chain_request == CHAIN_REQUEST;
	nv_store.chain_request = 0;
	if (!chain)
	{
		nv_store.boot_count = nv_store.boot_count + 1;
		nv_store.reset_reason = static_cast<uint32_t>(reason);
	}
	printf("Bootrom: boot %lu, reset %d\n", static_cast<unsigned long>(nv_store.boot_count), static_cast<int>(reason));

	trust_t trust = Trust::Read<Flash>(TEST_KEY_HASH, PROD_KEY_HASH);
	const boot_choice_t choice = SelectImage<Flash>(software, reason == reset_reason_t::WATCHDOG, nv_store, trust);

	if (choice.target == boot_target_t::SLOT)
	{
		Trust::WriteSlot<Flash, TrustLog>(trust, choice.slot, TEST_KEY_HASH, PROD_KEY_HASH);
		nv_store.slot_idx = choice.slot;
	}
	nv_store.trust = StateOf(trust);
	print_trust(trust);

	switch (choice.target)
	{
		case boot_target_t::APP:
			nv_store.slot_idx = SLOT_COUNT;
			printf("Bootrom: starting the app\n");
			start(APP_BASE);

		case boot_target_t::SLOT:
			printf("Bootrom: starting slot %lu\n", static_cast<unsigned long>(choice.slot));
			start(Slot(choice.slot));

		default:
			printf("Bootrom: no valid slot, halted\n");
			halt();
	}
}
