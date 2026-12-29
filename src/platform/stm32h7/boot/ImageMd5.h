#pragma once

#include <cstdint>
#include <cstddef>

namespace Boot
{
	/**
	 * Parses the line beside an image, as scripts/MakeImage.py writes it.
	 *
	 * The line is 32 hex digits, a space, 0x and eight hex digits, then whatever ends the line:
	 *
	 * ```
	 * AABBCCDDAABBCCDDAABBCCDDAABBCCDD 0x00200000
	 * ```
	 *
	 * @param text The line.
	 * @param length The line's length in bytes.
	 * @param[out] md5 The image's MD5, from the 32 hex digits (RFC 1321 1); partly written when parsing fails.
	 * @param[out] image_length The image's length, from the eight hex digits; untouched when parsing fails.
	 *
	 * @return false when the line is too short or a character is out of place.
	 */
	bool ParseImageMd5(const char* const text, const size_t length, uint8_t md5[16], uint32_t& image_length);
}
