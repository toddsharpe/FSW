#pragma once

#include "core/Error.h"
#include "platform/stm32h7/mcu/Scb.h"
#include "platform/stm32h7/svd/STM32H755_Flash.h"
#include <cstdint>
#include <cstring>

namespace Stm32
{
	/**
	 * The embedded flash's two banks.
	 */
	enum class flash_bank_select_t
	{
		/**
		 * Bank 1, from 0x08000000.
		 */
		BANK_1,

		/**
		 * Bank 2, from 0x08100000.
		 */
		BANK_2
	};

	/**
	 * One bank of the embedded flash, in sectors and offsets relative to it.
	 *
	 * The flash is two banks of eight 128 KB sectors, programmed a 256-bit flash word at a time and erased a sector at
	 * a time. Each bank has its own key, control, status and clear registers.
	 *
	 * Every program and erase runs at double-word parallelism, PSIZE's reset value; an erase takes PSIZE as a
	 * program does. Against word parallelism a word takes 100 us rather than 130 and a sector 1 s rather than
	 * 1.1, for 35 mA rather than 20 while it runs. It needs 1.8 V to 3.6 V where word
	 * parallelism takes 1.62 V, and the boards run at 3.3 V. Revision V's tables give the same
	 *.
	 *
	 * Reference manual: RM0399 Rev 5, chapter 4.
	 *
	 * @tparam T_bank Which bank.
	 */
	template <flash_bank_select_t T_bank>
	class FlashBank
	{
		FlashBank() = delete;

	public:
		/**
		 * The bank's first address.
		 */
		static constexpr uintptr_t BASE = T_bank == flash_bank_select_t::BANK_1 ? 0x08000000 : 0x08100000;

		/**
		 * The bank's size, 1 MB.
		 */
		static constexpr size_t SIZE = 1024 * 1024;

		/**
		 * A sector's size, 128 KB.
		 */
		static constexpr size_t SECTOR_BYTES = 128 * 1024;

		/**
		 * The sectors in the bank, eight.
		 */
		static constexpr size_t SECTOR_COUNT = SIZE / SECTOR_BYTES;

		/**
		 * The programming granule: a word is written whole, at an address aligned to it, once per erase.
		 */
		static constexpr size_t WORD_SIZE = 32;

		/**
		 * The first unlock key, 0x45670123.
		 */
		static constexpr uint32_t KEY1 = 0x45670123;

		/**
		 * The second unlock key, 0xCDEF89AB, written after KEY1.
		 */
		static constexpr uint32_t KEY2 = 0xCDEF89AB;

		/**
		 * Unlocks the bank's control register, KEY1 then KEY2 on the bank's own key register.
		 *
		 * A register already unlocked is left alone: unlocking it again would keep it locked until the next reset
		 *. A wrong sequence also locks it until reset, with a bus error.
		 */
		static void Unlock()
		{
			/*
			 * Step 1: Nothing to do when it is unlocked already.
			 */
			if (locked() == false)
				return;

			/*
			 * Step 2: Write the keys in order, and check the lock cleared.
			 */
			regs().KEYR = KEY1;
			regs().KEYR = KEY2;
			DebugAssert(locked() == false);
		}

		/**
		 * Locks the bank's control register again, by setting LOCK.
		 */
		static void Lock()
		{
			regs().CR.Set<flash_cr_e::LOCK>();
		}

		/**
		 * Starts erasing one sector without waiting the second it takes, for a loop that cannot stop for it; the bank
		 * must be unlocked.
		 *
		 * The errors are cleared, SER and SNB written, then START, as the sector erase sequence has it. Poll
		 * EraseBusy until it is false, then call EraseFinish.
		 *
		 * @param sector The sector, 0 to 7.
		 */
		[[gnu::noinline]] static void EraseStart(const uint8_t sector)
		{
			/*
			 * Step 1: Check the sector and the lock, wait out any operation, and clear the errors.
			 */
			DebugAssert(sector < SECTOR_COUNT);
			DebugAssert(locked() == false);

			wait();
			clear_errors();

			/*
			 * Step 2: Write the sector's erase request in one store, then the same with START in another.
			 */
			flash_cr_t erase = flash_cr_t::Build(
				flash_cr_t::value_t<flash_cr_e::PSIZE>(PARALLELISM_DOUBLE_WORD),
				flash_cr_t::value_t<flash_cr_e::SER>(1),
				flash_cr_t::value_t<flash_cr_e::SNB>(sector)
			);
			regs().CR = erase;
			erase.Set<flash_cr_e::START>();
			regs().CR = erase;
		}

		/**
		 * Whether the erase EraseStart began is still queued or running, by QW and BSY.
		 *
		 * @return true while either is set.
		 */
		static bool EraseBusy()
		{
			return regs().SR.IsSet<flash_sr_e::QW>() || regs().SR.IsSet<flash_sr_e::BSY>();
		}

		/**
		 * Ends the erase EraseStart began by writing CR back to CR_IDLE.
		 *
		 * @return false when the erase is still running or raised an error.
		 */
		static bool EraseFinish()
		{
			RET_IF(EraseBusy(), false);
			regs().CR = CR_IDLE;
			return errors() == false;
		}

		/**
		 * Programs one word at an offset aligned to it, as eight consecutive 32-bit stores; the bank must be unlocked.
		 *
		 * PG must be set before the stores, which fill the bank's write buffer; the word programs once whole, and QW
		 * clears when it is done. The buffer takes 8-, 16-, 32- or 64-bit stores; PSIZE is the memory's
		 * parallelism behind it, not the stores' width.
		 *
		 * PG's store goes to a register and the data's to flash memory, and nothing orders the two, so a DSB and an
		 * ISB come between them. Without that the data can reach the bank first, and PGSERR is set.
		 *
		 * @param offset The word's offset in the bank, a multiple of WORD_SIZE.
		 * @param word The WORD_SIZE bytes to write.
		 *
		 * @return false when the offset is not a word's in the bank, the bank is locked, or the write raised an error.
		 */
		static bool WriteWord(const size_t offset, const void* const word)
		{
			/*
			 * Step 1: Check the offset and the lock, wait out any operation, clear the errors, and enable programming.
			 */
			RET_IF_NOT(offset % WORD_SIZE == 0, false);
			RET_IF_NOT(offset + WORD_SIZE <= SIZE, false);
			RET_IF(locked(), false);

			wait();
			clear_errors();
			regs().CR = CR_PROGRAM;
			__asm volatile ("dsb\n\tisb" ::: "memory");

			/*
			 * Step 2: Store the word as eight 32-bit writes.
			 */
			volatile uint32_t* const to = reinterpret_cast<volatile uint32_t*>(BASE + offset);
			uint32_t from[WORD_SIZE / sizeof(uint32_t)];
			memcpy(from, word, WORD_SIZE);
			for (size_t i = 0; i < WORD_SIZE / sizeof(uint32_t); i++)
				to[i] = from[i];

			/*
			 * Step 3: Let the stores land, wait for the word to program, and end programming.
			 */
			__asm volatile ("dsb" ::: "memory");
			wait();
			regs().CR = CR_IDLE;

			return errors() == false;
		}

		/**
		 * Writes whole words from an aligned offset, the last one padded with the erased value.
		 *
		 * The bank must be unlocked.
		 *
		 * @param offset Where to start in the bank, a multiple of WORD_SIZE.
		 * @param data The bytes.
		 * @param length How many bytes.
		 *
		 * @return false when the bytes do not fit the bank from that offset, or when a word's write failed, the words
		 *   before it written.
		 */
		[[gnu::noinline]] static bool Write(const size_t offset, const void* const data, const size_t length)
		{
			RET_IF_NOT(offset % WORD_SIZE == 0, false);
			RET_IF_NOT(offset + length <= SIZE, false);

			const uint8_t* from = static_cast<const uint8_t*>(data);
			size_t at = offset;
			size_t left = length;
			while (left > 0)
			{
				uint8_t word[WORD_SIZE];
				memset(word, 0xFF, sizeof(word));
				const size_t take = left < WORD_SIZE ? left : WORD_SIZE;
				memcpy(word, from, take);

				if (WriteWord(at, word) == false)
					return false;

				from += take;
				at += WORD_SIZE;
				left -= take;
			}

			return true;
		}

	private:
		/**
		 * PSIZE 0b11, double-word parallelism: at most 64 bits written to 0 in one shot, in a program or an erase
		 *.
		 */
		static constexpr uint32_t PARALLELISM_DOUBLE_WORD = 0b11;

		/**
		 * CR between operations: double-word parallelism and nothing requested, LOCK 0 as an unlocked CR's is; only the
		 * keys clear LOCK, and only a 1 sets it.
		 */
		static constexpr uint32_t CR_IDLE = flash_cr_t::Build(
			flash_cr_t::value_t<flash_cr_e::PSIZE>(PARALLELISM_DOUBLE_WORD)
		);

		/**
		 * CR while a word is programmed: CR_IDLE with PG, which enables the write buffer.
		 */
		static constexpr uint32_t CR_PROGRAM = flash_cr_t::Build(
			flash_cr_t::value_t<flash_cr_e::PSIZE>(PARALLELISM_DOUBLE_WORD),
			flash_cr_t::value_t<flash_cr_e::PG>(1)
		);

		/**
		 * SR's error flags for a program or an erase: WRPERR, PGSERR, STRBERR, INCERR and OPERR.
		 */
		static constexpr uint32_t SR_ERRORS = flash_sr_t::Build<
			flash_sr_e::WRPERR,
			flash_sr_e::PGSERR,
			flash_sr_e::STRBERR,
			flash_sr_e::INCERR,
			flash_sr_e::OPERR
		>();

		/**
		 * The bank's registers.
		 *
		 * @return FLASH's bank 1 or bank 2 block.
		 */
		static volatile flash_bank_t& regs()
		{
			if constexpr (T_bank == flash_bank_select_t::BANK_1)
				return FLASH->bank1;
			else
				return FLASH->bank2;
		}

		/**
		 * Whether the bank's control register is locked.
		 *
		 * @return true while LOCK is set.
		 */
		static bool locked()
		{
			return regs().CR.IsSet<flash_cr_e::LOCK>();
		}

		/**
		 * Waits for the bank to finish: QW while an operation is queued, BSY while one runs.
		 *
		 * QW stays set until the operation is complete and supersedes BSY; both clear when it is done.
		 */
		static void wait()
		{
			while (regs().SR.IsSet<flash_sr_e::QW>()) { }
			while (regs().SR.IsSet<flash_sr_e::BSY>()) { }
		}

		/**
		 * Whether the last operation raised one of SR_ERRORS, from one read of SR.
		 *
		 * @return true when any is set.
		 */
		static bool errors()
		{
			return (regs().SR.Value() & SR_ERRORS) != 0;
		}

		/**
		 * Clears EOP and the five error flags, by one store of their bits to the bank's write-only clear register
		 *.
		 *
		 * PGSERR and INCERR must be clear before a write is attempted.
		 */
		static void clear_errors()
		{
			regs().CCR.Set<
				flash_ccr_e::CLR_EOP,
				flash_ccr_e::CLR_WRPERR,
				flash_ccr_e::CLR_PGSERR,
				flash_ccr_e::CLR_STRBERR,
				flash_ccr_e::CLR_INCERR,
				flash_ccr_e::CLR_OPERR
			>();
		}
	};

	/**
	 * Bank 1.
	 */
	using flash_bank1_t = FlashBank<flash_bank_select_t::BANK_1>;

	/**
	 * Bank 2.
	 */
	using flash_bank2_t = FlashBank<flash_bank_select_t::BANK_2>;

	/**
	 * The embedded flash read by address, as the boot chain's image and trust checks read it (Boot/ImageValidate.h,
	 * Boot/Trust.h).
	 *
	 * Reference manual: RM0399 Rev 5, chapter 4.
	 */
	class Flash
	{
		Flash() = delete;

	public:
		/**
		 * Reads flash with precise bus faults ignored, so a word torn by a reset reports rather than faults.
		 *
		 * A word torn by a reset mid-write can read as a double ECC error, which raises DBECCERR and a bus error
		 *. `read` gets the bytes with precise data faults ignored, BFHFNMIGN set at FAULTMASK,
		 * and false means it met one. CFSR's precise bus fault flags are cleared after, so a later fault report reads
		 * only its own.
		 *
		 * `read` runs at FAULTMASK, so never call this from a fault handler; the MPU stands aside there (HFNMIENA
		 * clear), so `read` may use the stack but touch no SRAM2 and print nothing.
		 *
		 * @tparam T_read Called once with a pointer to the bytes.
		 * @param address The first byte.
		 * @param length How many bytes, all in the bank the first is in.
		 * @param read Reads the bytes.
		 *
		 * @return false when the read met a double ECC error, or the bytes are not all in one bank and nothing was read.
		 */
		template <typename T_read>
		static bool Scan(const uintptr_t address, const size_t length, T_read&& read)
		{
			/*
			 * Step 1: Clear DBECCERR, and ignore precise data faults at FAULTMASK.
			 */
			const bool second = address >= flash_bank2_t::BASE;
			const uintptr_t base = second ? flash_bank2_t::BASE : flash_bank1_t::BASE;
			RET_IF_NOT(address >= base && address - base + length <= flash_bank1_t::SIZE, false);
			volatile flash_bank_t& bank = second ? FLASH->bank2 : FLASH->bank1;

			bank.CCR.Set<flash_ccr_e::CLR_DBECCERR>();
			__asm volatile ("cpsid f" ::: "memory");
			SCB->CCR.Set<scb_ccr_e::BFHFNMIGN>();
			__DSB();
			__ISB();

			/*
			 * Step 2: Read.
			 */
			read(reinterpret_cast<const uint8_t*>(address));

			/*
			 * Step 3: Take faults again, clear the bus fault status, and report a double ECC error.
			 */
			__DSB();
			SCB->CCR.Clear<scb_ccr_e::BFHFNMIGN>();
			__asm volatile ("cpsie f" ::: "memory");
			SCB->CFSR = CFSR_PRECISE_ERR | CFSR_BFAR_VALID;
			return !bank.SR.IsSet<flash_sr_e::DBECCERR>();
		}

	private:
		/**
		 * CFSR's PRECISERR, bit 9: a precise data bus error.
		 */
		static constexpr uint32_t CFSR_PRECISE_ERR = 1u << 9;

		/**
		 * CFSR's BFARVALID, bit 15: BFAR holds the faulting address.
		 */
		static constexpr uint32_t CFSR_BFAR_VALID = 1u << 15;
	};
}
