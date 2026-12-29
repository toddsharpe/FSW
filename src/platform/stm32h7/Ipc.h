#pragma once

#include <cstddef>
#include <cstdint>

namespace Control::Stm32h7::Ipc
{
	inline constexpr uintptr_t BASE = 0x38000000;

	inline constexpr size_t SIZE = 64 * 1024;

	inline constexpr size_t CONSOLE_SIZE = 4096;

	inline constexpr size_t NAME_SIZE = 64;

	inline constexpr size_t ENTRIES = 16;

	inline constexpr uint32_t MAGIC = 0x43495043;

	struct console_t
	{
		volatile uint32_t head;
		volatile uint32_t tail;
		volatile uint32_t dropped;
		char bytes[CONSOLE_SIZE];
	};

	struct entry_t
	{
		char name[NAME_SIZE];
		uint32_t offset;
		uint32_t size;
	};

	struct header_t
	{
		volatile uint32_t magic;
		console_t console;
		uint32_t count;
		uint32_t used;
		entry_t entries[ENTRIES];
	};

	inline constexpr size_t HEAP_OFFSET = (sizeof(header_t) + 31) / 32 * 32;

	inline constexpr size_t HEAP_SIZE = SIZE - HEAP_OFFSET;

	struct region_t
	{
		header_t header;
		alignas(32) uint8_t heap[HEAP_SIZE];
	};
	static_assert(sizeof(region_t) == SIZE);

	void Reset();

	bool Ready();

	void* Map(const char* const name, const size_t size, void (*const setup)(void*));

	uint8_t Exchange(volatile uint8_t& value, const uint8_t with);

	void Push(const char* const text, const size_t length);

	size_t PopLines(char* const out, const size_t size);
}
