#include "net/Net.h"
#include <cstdlib>

namespace Net
{
	uint16_t Checksum(const void* const buffer, const size_t length)
	{
		const uint32_t current = ChecksumAdd(0, buffer, length);
		return ChecksumFinalize(current);
	}

	uint32_t ChecksumAdd(const uint32_t current, const void* const buffer, const size_t length)
	{
		uint32_t sum = current;

		const uint16_t* ptr = reinterpret_cast<const uint16_t*>(buffer);
		size_t count = length;

		while (count > 1) {
			sum += Htons(*ptr++);
			count -= 2;
		}

		if (count > 0)
			sum += static_cast<uint32_t>(*reinterpret_cast<const uint8_t*>(ptr)) << 8;

		return sum;
	}

	uint16_t ChecksumFinalize(const uint32_t current)
	{
		uint32_t sum = current;

		while (sum >> 16)
			sum = (sum & 0xffff) + (sum >> 16);

		return static_cast<uint16_t>(~sum);
	}

	bool ChecksumValid(const void* const buffer, const size_t length)
	{
		const uint16_t check = Checksum(buffer, length);
		return check == 0;
	}
}
