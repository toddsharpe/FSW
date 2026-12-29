#include "core/Crc.h"
#include <cstdint>
#include <limits.h>
#include <cstdio>

namespace
{
	/**
	 * A byte with its bits in reverse order.
	 *
	 * Swaps the nibbles, then each pair of bits, then each bit.
	 *
	 * @param data The byte.
	 *
	 * @return The byte, bit 7 first.
	 */
	uint8_t reflect(const uint8_t data)
	{
		uint8_t _data = data;
		_data = (_data & 0xF0) >> 4 | (_data & 0x0F) << 4;
		_data = (_data & 0xCC) >> 2 | (_data & 0x33) << 2;
		_data = (_data & 0xAA) >> 1 | (_data & 0x55) << 1;
		return _data;
	}

	/**
	 * A 16-bit word with its bits in reverse order: each byte reversed, and the two bytes swapped.
	 *
	 * @param data The word.
	 *
	 * @return The word, bit 15 first.
	 */
	uint16_t reflect(uint16_t data)
	{
		const uint8_t high = reflect((uint8_t)(data >> 8));
		const uint8_t low = reflect((uint8_t)data);
		return (uint16_t)(low << 8) | high;
	}
}

/**
 * Bit by bit, after Barr Group's CRC code: https://barrgroup.com/downloads/code-crc-c
 *
 * A partial CRC is undone back to the remainder it came from: xor_out taken off, then ref_out's reflection.
 */
uint16_t Crc::Calculate(const void *const data, const size_t length, const Crc::Config16 &config, const uint16_t partialCrc)
{
	/*
	 * Step 1: Start from init, or from the remainder a partial CRC came from.
	 */
	uint16_t remainder = config.init;
	if (partialCrc != 0)
	{
		const uint16_t undone = partialCrc ^ config.xor_out;
		remainder = config.ref_out ? reflect(undone) : undone;
	}

	/*
	 * Step 2: Feed each byte through the polynomial MSB first, bit-reversed first when ref_in.
	 */
	const uint8_t *const bytes = (uint8_t *)data;
	for (size_t i = 0; i < length; i++)
	{
		remainder ^= (config.ref_in ? reflect(bytes[i]) : bytes[i]) << 8;
		for (size_t j = 0; j < CHAR_BIT; j++)
		{
			if (remainder & 0x8000)
				remainder = (remainder << 1) ^ config.poly;
			else
				remainder = (remainder << 1);
		}
	}

	/*
	 * Step 3: Take the final remainder as the CRC, bit-reversed when ref_out, then apply xor_out.
	 */
	const uint16_t out = config.ref_out ? reflect(remainder) : remainder;
	return (out ^ config.xor_out);
}

/**
 * Bit by bit, MSB first, with no reflection and no final XOR.
 */
uint8_t Crc::Calc8(const void* const data, const size_t length, const Config8& config)
{
	uint8_t crc = config.init;
	const uint8_t* const bytes = reinterpret_cast<const uint8_t*>(data);

	for (size_t index = 0; index < length; index++)
	{
		crc ^= bytes[index];
		for (uint8_t crc_bit = 8U; crc_bit > 0U; crc_bit--)
		{
			crc = ((crc & 0x80U) != 0U) ? ((crc << 1) ^ config.poly) : (crc << 1);
		}
	}

	return crc;
}

/**
 * Bit by bit, LSB first with the polynomial reflected as 0xEDB88320, after Hacker's Delight's crc.c:
 * https://web.archive.org/web/20190108202303/http://www.hackersdelight.org/hdcodetxt/crc.c.txt
 *
 * The remainder starts at all ones and is inverted at the end.
 */
uint32_t Crc::Calc32(const void *const data, const size_t length)
{
	unsigned int byte, crc, mask;

	crc = 0xFFFFFFFF;

	const uint8_t* bytes = reinterpret_cast<const uint8_t*>(data);
	for (size_t i = 0; i < length; i++)
	{
		byte = bytes[i];
		crc = crc ^ byte;
		for (int j = 7; j >= 0; j--)
		{
			mask = -(crc & 1);
			crc = (crc >> 1) ^ (0xEDB88320 & mask);
		}
	}
	return ~crc;
}
