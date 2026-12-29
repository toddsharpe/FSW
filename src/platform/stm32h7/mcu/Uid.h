#pragma once

#include <cstdint>
#include <cstddef>

namespace Stm32
{
	struct uid_t
	{
		uint32_t COORD;

		uint32_t LOT_LOW;

		uint32_t LOT_HIGH;
	};
	static_assert(sizeof(uid_t) == 12, "the ID is three words");

	static constexpr uintptr_t _UID = 0x1FF1E800ULL;

	static volatile uid_t* const UID = reinterpret_cast<volatile uid_t*>(_UID);

	class Uid
	{
		Uid() = delete;

	public:
		static constexpr size_t SIZE = sizeof(uid_t);

		static void Read(uint8_t out[SIZE])
		{
			const uint32_t words[3] = { UID->COORD, UID->LOT_LOW, UID->LOT_HIGH };
			for (size_t i = 0; i < 3; i++)
				for (size_t j = 0; j < sizeof(uint32_t); j++)
					out[i * sizeof(uint32_t) + j] = static_cast<uint8_t>(words[i] >> (8 * j));
		}
	};
}
