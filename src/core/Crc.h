#pragma once

#include <cstdint>
#include <cstddef>

/**
 * The CRC-8, CRC-16 and CRC-32 checks, each named as the CRC catalog names it.
 *
 * The constants are as https://crccalc.com/ lists them.
 */
namespace Crc
{
	/**
	 * A CRC-16's parameters, as the CRC catalog gives them.
	 */
	struct Config16
	{
		/**
		 * The CRC of the ASCII string "123456789", the catalog's check value.
		 */
		uint16_t check;

		/**
		 * The generator polynomial without its x^16 term, fed MSB first.
		 */
		uint16_t poly;

		/**
		 * The remainder before the first byte.
		 */
		uint16_t init;

		/**
		 * Each input byte goes in bit-reversed.
		 */
		bool ref_in;

		/**
		 * The final remainder is bit-reversed before xor_out.
		 */
		bool ref_out;

		/**
		 * XORed into the result last.
		 */
		uint16_t xor_out;
	};

	/**
	 * CRC-16/IBM-SDLC, also known as CRC-16/X-25.
	 */
	static constexpr Config16 SDLC
	{
		.check = 0x906E,
		.poly = 0x1021,
		.init = 0xFFFF,
		.ref_in = true,
		.ref_out = true,
		.xor_out = 0xFFFF
	};

	/**
	 * A CRC-8's parameters, for one with no reflection and no final XOR, the only kind Calc8 computes.
	 */
	struct Config8
	{
		/**
		 * The CRC of the ASCII string "123456789", the catalog's check value.
		 */
		uint8_t check;

		/**
		 * The generator polynomial without its x^8 term, fed MSB first.
		 */
		uint8_t poly;

		/**
		 * The remainder before the first byte.
		 */
		uint8_t init;
	};

	/**
	 * CRC-8/NRSC-5, the CRC on each word an SHT40 sends.
	 */
	static constexpr Config8 NRSC_5
	{
		.check = 0xF7,
		.poly = 0x31,
		.init = 0xFF,
	};

	/**
	 * The CRC-16 of a buffer, or of a buffer that continues bytes already summed.
	 *
	 * A partialCrc of 0 starts afresh from init. Under SDLC that is also exactly where a prefix whose CRC is 0 leaves
	 * off, since its init and xor_out are both all ones, so resuming from such a prefix is right too.
	 *
	 * @param data The bytes.
	 * @param length How many bytes.
	 * @param config The CRC's parameters.
	 * @param partialCrc The CRC of the bytes before data, as Calculate returned it, or 0 to start afresh.
	 *
	 * @return The CRC, xor_out applied.
	 */
	uint16_t Calculate(const void *const data, const size_t length, const Config16& config, const uint16_t partialCrc = 0);

	/**
	 * The CRC-8 of a buffer.
	 *
	 * @param data The bytes.
	 * @param length How many bytes.
	 * @param config The CRC's parameters.
	 *
	 * @return The CRC.
	 */
	uint8_t Calc8(const void* const data, const size_t length, const Config8& config);

	/**
	 * The CRC-32/ISO-HDLC of a buffer.
	 *
	 * @param data The bytes.
	 * @param length How many bytes.
	 *
	 * @return The CRC.
	 */
	uint32_t Calc32(const void* const data, const size_t length);
}
