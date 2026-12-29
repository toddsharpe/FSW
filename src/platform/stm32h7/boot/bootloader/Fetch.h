#pragma once

#include "core/Md5.h"
#include "core/Time.h"
#include "net/Net.h"
#include "net/Tftp.h"
#include "net/TftpClient.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/boot/ImageMd5.h"
#include "platform/stm32h7/boot/Layout.h"
#include "platform/stm32h7/mcu/Cache.h"
#include "platform/stm32h7/mcu/Flash.h"
#include <cstdio>
#include <cstring>

/**
 * The bootloader's two uses of TFTP, each taken a step at a time: an image's md5 line, held against what is in flash, and an image itself, written into flash.
 */
namespace Boot
{
	inline constexpr Net::endpoint_t SERVER = { Control::Stm32h7::NucleoH755::GROUND, Net::Tftp::SERVER_PORT };

	enum class progress_t
	{
		RUNNING,
		DONE,
		FAILED
	};

	/**
	 * Asks the ground which image a place in flash should hold: the file <image>.md5, an MD5 and a length.
	 */
	class Check
	{
	public:
		/**
		 * How long the ground has to answer before the board goes on without it. Kept short, since a board that restarts in flight waits this out.
		 */
		static constexpr nano_t PATIENCE = 3 * SECOND;

		/**
		 * Starts fetching the line, or goes on with it.
		 *
		 * @param image The image's file name.
		 * @param now The time now.
		 *
		 * @return DONE once the line is read, FAILED when there is none to be had.
		 */
		progress_t Step(const char* const image, const nano_t now)
		{
			if (!_started)
			{
				_started = true;
				_deadline = now + PATIENCE;
				snprintf(_name, sizeof(_name), "%s.md5", image);
				printf("Bootloader: Fetching %s\n", _name);
				if (!_client.Init(Control::Stm32h7::NucleoH755::eth) || !_client.Start(SERVER, _name, Line::Write))
					return progress_t::FAILED;
			}
			_client.Dispatch(now);
			if (_client.Finished())
			{
				if (ParseImageMd5(Line::text, _client.Bytes(), _md5, _length))
				{
					printf("Bootloader: - Hash: %s Length: 0x%08lX\n", Hex(_md5).text, static_cast<unsigned long>(_length));
					return progress_t::DONE;
				}
				printf("Bootloader: %s is not an md5 and a length\n", _name);
				return progress_t::FAILED;
			}
			if (_client.Failed() || (now >= _deadline && _client.Bytes() == 0))
			{
				printf("Bootloader: No %s from the ground\n", _name);
				return progress_t::FAILED;
			}
			return progress_t::RUNNING;
		}

		/**
		 * Whether a place in flash holds the image the line names, by hashing as many bytes there as the line gives, and says so on the console. The bootrom judges its signature.
		 *
		 * @param place What the console calls the place.
		 * @param base The place's first byte.
		 * @param size The place's size.
		 *
		 * @return true when it does.
		 */
		bool Matches(const char* const place, const uintptr_t base, const size_t size) const
		{
			uint8_t actual[Md5::DIGEST_SIZE] = {};
			bool hashed = false;
			if (_length != 0 && _length <= size)
			{
				Stm32::Cache::InvalidateRange(base, _length);
				hashed = Stm32::Flash::Scan(base, _length, [&](const uint8_t* const bytes) { Md5::Compute(bytes, _length, actual); });
			}
			const bool same = hashed && memcmp(actual, _md5, sizeof(actual)) == 0;
			printf("Bootloader: %s Hash: %s - %s\n", place, hashed ? Hex(actual).text : "none", same ? "Updated" : "Needs update");
			return same;
		}

		/**
		 * The image's length, header and all, as the line gives it; 0 until one is read.
		 */
		uint32_t Length() const
		{
			return _length;
		}

	private:
		/**
		 * An MD5 as the line writes it.
		 */
		struct Hex
		{
			char text[2 * Md5::DIGEST_SIZE + 1];

			explicit Hex(const uint8_t (&md5)[Md5::DIGEST_SIZE])
			{
				for (size_t i = 0; i < Md5::DIGEST_SIZE; i++)
					snprintf(&text[2 * i], 3, "%02X", md5[i]);
			}
		};

		struct Line
		{
			static inline char text[128];

			static bool Write(const size_t offset, const void* const data, const size_t length)
			{
				if (offset + length > sizeof(text))
					return false;
				memcpy(&text[offset], data, length);
				return true;
			}
		};

		Net::TftpClient _client;
		char _name[Net::Tftp::MAX_FILENAME] = {};
		uint8_t _md5[Md5::DIGEST_SIZE] = {};
		uint32_t _length = 0;
		nano_t _deadline = 0;
		bool _started = false;
	};

	/**
	 * Fetches an image into a bank of flash: erases the sectors it needs, one after another, then writes the file into them as it comes.
	 *
	 * @tparam T_bank The bank, Stm32::flash_bank1_t or flash_bank2_t.
	 */
	template <typename T_bank>
	class Update
	{
	public:
		/**
		 * How many times a fetch is tried, each from a fresh erase.
		 */
		static constexpr uint32_t TRIES = 3;

		/**
		 * Starts the update, or goes on with it.
		 *
		 * @param image The image's file name, which must outlive the update.
		 * @param base Where it goes, on a sector's boundary in the bank.
		 * @param size The place's size, whole sectors.
		 * @param length The image's length, or 0 when it is not known, which erases the whole place.
		 * @param now The time now.
		 *
		 * @return DONE once the image is in flash, FAILED once it is given up.
		 */
		progress_t Step(const char* const image, const uintptr_t base, const size_t size, const uint32_t length, const nano_t now)
		{
			switch (_state)
			{
				case state_t::START:
				{
					const size_t span = length == 0 || length > size ? size : length;
					_first = static_cast<uint8_t>((base - T_bank::BASE) / SECTOR_SIZE);
					_last = static_cast<uint8_t>(_first + (span + SECTOR_SIZE - 1) / SECTOR_SIZE - 1);
					Place::base = base;
					Place::size = (_last - _first + 1) * SECTOR_SIZE;
					printf("Bootloader: Fetching %s\n", image);
					T_bank::Unlock();
					erase();
					return progress_t::RUNNING;
				}

				case state_t::ERASE:
					if (T_bank::EraseBusy())
						return progress_t::RUNNING;
					if (!T_bank::EraseFinish())
					{
						printf("Bootloader: Sector %u does not erase\n", _sector);
						return stop(progress_t::FAILED);
					}
					if (_sector < _last)
					{
						T_bank::EraseStart(++_sector);
						return progress_t::RUNNING;
					}
					if (!_client.Init(Control::Stm32h7::NucleoH755::eth) || !_client.Start(SERVER, image, Place::Write))
						return stop(progress_t::FAILED);
					_state = state_t::FETCH;
					return progress_t::RUNNING;

				default:
					_client.Dispatch(now);
					if (_client.Finished())
						return stop(progress_t::DONE);
					if (!_client.Failed())
						return progress_t::RUNNING;
					printf("Bootloader: Fetching %s failed, try %lu of %lu\n", image, static_cast<unsigned long>(++_tries), static_cast<unsigned long>(TRIES));
					if (_tries == TRIES)
						return stop(progress_t::FAILED);
					erase();
					return progress_t::RUNNING;
			}
		}

	private:
		enum class state_t
		{
			START,
			ERASE,
			FETCH
		};

		/**
		 * The file's bytes, in the sectors erased for them. Every block but the last is 512 bytes, so each starts a flash word.
		 */
		struct Place
		{
			static inline uintptr_t base = 0;
			static inline size_t size = 0;

			static bool Write(const size_t offset, const void* const data, const size_t length)
			{
				return offset + length <= size && T_bank::Write(base - T_bank::BASE + offset, data, length);
			}
		};

		void erase()
		{
			_state = state_t::ERASE;
			_sector = _first;
			T_bank::EraseStart(_sector);
		}

		static progress_t stop(const progress_t with)
		{
			T_bank::Lock();
			return with;
		}

		Net::TftpClient _client;
		state_t _state = state_t::START;
		uint8_t _first = 0;
		uint8_t _last = 0;
		uint8_t _sector = 0;
		uint32_t _tries = 0;
	};
}
