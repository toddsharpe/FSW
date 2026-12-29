#pragma once

#include <cstddef>
#include <cstdint>

/**
 * Where the boot chain lives in flash, and where its images run in RAM:
 *
 * Sector  Address     Size    Holds
 * 0       0x08000000  127 KB  the bootrom
 *         0x0801FC00  1 KB    the trust log
 * 1       0x08020000  128 KB  the config: reserved, and nothing reads it yet
 * 2-3     0x08040000  256 KB  boot slot 0: a bootloader
 * 4-5     0x08080000  256 KB  boot slot 1: the same bootloader
 * 6-7     0x080C0000  256 KB  boot slot 2: the same bootloader
 * 8-15    0x08100000  1 MB    bank 2: the app, the M7's program and the M4's in one image
 *
 * The bootrom runs where it lies. A slot's image and the app's each start with a signed header, boot/Image.h's, and the bootrom copies the programs of the one it starts into RAM: the M7's to M7_BASE in the AXI SRAM, the M4's to M4_BASE in SRAM1. So neither program reads a flash bank that is being erased or written.
 *
 * The Makefile and flash.sh repeat these addresses; the asserts at the end hold the table and the constants to one another.
 */
namespace Boot
{
	inline constexpr uintptr_t FLASH_BASE = 0x08000000;

	inline constexpr size_t SECTOR_SIZE = 128 * 1024;

	inline constexpr uint32_t BANK_SECTORS = 8;

	constexpr uintptr_t Sector(const uint32_t sector)
	{
		return FLASH_BASE + sector * SECTOR_SIZE;
	}

	inline constexpr uintptr_t BOOTROM_BASE = Sector(0);

	/**
	 * The trust log, the last of the bootrom's sector: pairs of flash words that each hold a key's hash, see boot/Trust.h.
	 */
	inline constexpr size_t TRUST_SIZE = 1024;
	inline constexpr size_t TRUST_WORD_SIZE = 32;
	inline constexpr uint32_t TRUST_PAIRS = TRUST_SIZE / (2 * TRUST_WORD_SIZE);
	inline constexpr uintptr_t TRUST_BASE = BOOTROM_BASE + SECTOR_SIZE - TRUST_SIZE;

	inline constexpr size_t BOOTROM_SIZE = TRUST_BASE - BOOTROM_BASE;

	inline constexpr uintptr_t CONFIG_BASE = Sector(1);
	inline constexpr size_t CONFIG_SIZE = SECTOR_SIZE;

	inline constexpr uint32_t SLOT_SECTOR = 2;
	inline constexpr uint32_t SLOT_SECTORS = 2;
	inline constexpr uint32_t SLOT_COUNT = 3;
	inline constexpr size_t SLOT_SIZE = SLOT_SECTORS * SECTOR_SIZE;

	constexpr uintptr_t Slot(const uint32_t slot)
	{
		return Sector(SLOT_SECTOR + slot * SLOT_SECTORS);
	}

	inline constexpr uint32_t APP_SECTOR = SLOT_SECTOR + SLOT_COUNT * SLOT_SECTORS;
	inline constexpr uint32_t APP_SECTORS = BANK_SECTORS;
	inline constexpr uintptr_t APP_BASE = Sector(APP_SECTOR);
	inline constexpr size_t APP_SIZE = APP_SECTORS * SECTOR_SIZE;

	/**
	 * An image's header, padded; what follows it, the body, is what its hash is of.
	 */
	inline constexpr size_t HEADER_SIZE = 2048;

	inline constexpr size_t SLOT_ROOM = SLOT_SIZE - HEADER_SIZE;
	inline constexpr size_t APP_ROOM = APP_SIZE - HEADER_SIZE;

	/**
	 * Where an M7 program runs, the whole of the AXI SRAM; its data is in the DTCM.
	 */
	inline constexpr uintptr_t M7_BASE = 0x24000000;
	inline constexpr size_t M7_SIZE = 512 * 1024;

	/**
	 * Where an M4 program runs: the first half of SRAM1, with its data in the other half. The M7 sees it at M4_BASE, and the M4 fetches it at M4_ALIAS.
	 */
	inline constexpr uintptr_t M4_BASE = 0x30000000;
	inline constexpr uintptr_t M4_ALIAS = 0x10000000;
	inline constexpr size_t M4_SIZE = 64 * 1024;

	static_assert(TRUST_BASE == 0x0801FC00 && CONFIG_BASE == 0x08020000 && Slot(0) == 0x08040000 && Slot(1) == 0x08080000 && Slot(2) == 0x080C0000 && APP_BASE == 0x08100000, "the table above, the Makefile and flash.sh");
	static_assert(CONFIG_BASE + CONFIG_SIZE == Slot(0) && Slot(SLOT_COUNT) == APP_BASE && APP_BASE == Sector(BANK_SECTORS), "the slots end bank 1, so the app has all of bank 2");
	static_assert(TRUST_BASE % TRUST_WORD_SIZE == 0 && TRUST_PAIRS * 2 * TRUST_WORD_SIZE == TRUST_SIZE, "the log is whole flash words to its sector's end");
	static_assert(BOOTROM_SIZE == 127 * 1024, "the length the Makefile links the bootrom to");
}
