#include "platform/stm32h7/boot/ImageMd5.h"

namespace
{
	/**
	 * The value of a hex digit.
	 *
	 * @param c A character.
	 *
	 * @return 0 to 15, or -1 when c is not a hex digit.
	 */
	int nibble(const char c)
	{
		if (c >= '0' && c <= '9')
			return c - '0';
		if (c >= 'a' && c <= 'f')
			return c - 'a' + 10;
		if (c >= 'A' && c <= 'F')
			return c - 'A' + 10;
		return -1;
	}
}

bool Boot::ParseImageMd5(const char* const text, const size_t length, uint8_t md5[16], uint32_t& image_length)
{
	/*
	 * Step 1: Refuse a line too short to hold the fields.
	 */
	constexpr size_t needed = 32 + 1 + 2 + 8;
	if (length < needed)
		return false;

	/*
	 * Step 2: Read the MD5 from the 32 hex digits.
	 */
	for (size_t i = 0; i < 16; i++)
	{
		const int high = nibble(text[i * 2]);
		const int low = nibble(text[i * 2 + 1]);
		if (high < 0 || low < 0)
			return false;
		md5[i] = static_cast<uint8_t>((high << 4) | low);
	}

	/*
	 * Step 3: Check the space and the 0x between the fields.
	 */
	if (text[32] != ' ' || text[33] != '0' || (text[34] != 'x' && text[34] != 'X'))
		return false;

	/*
	 * Step 4: Read the length from the eight hex digits.
	 */
	uint32_t value = 0;
	for (size_t i = 35; i < needed; i++)
	{
		const int n = nibble(text[i]);
		if (n < 0)
			return false;
		value = (value << 4) | static_cast<uint32_t>(n);
	}
	image_length = value;
	return true;
}
