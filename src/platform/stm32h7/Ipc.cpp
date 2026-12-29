#include "platform/stm32h7/Ipc.h"
#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include <cstring>

namespace
{
	constexpr uintptr_t HSEM = 0x58026400;

	constexpr uint32_t LOCK = 1u << 31;

#if defined(CONTROL_CORE_M4)
	constexpr uint32_t CORE_ID = 1;
#else
	constexpr uint32_t CORE_ID = 3;
#endif

	constexpr uint32_t DIRECTORY = 0;

	constexpr uint32_t SWAP = 1;

	volatile uint32_t& release_register(const uint32_t semaphore)
	{
		return *reinterpret_cast<volatile uint32_t*>(HSEM + 4 * semaphore);
	}

	volatile uint32_t& lock_register(const uint32_t semaphore)
	{
		return *reinterpret_cast<volatile uint32_t*>(HSEM + 0x80 + 4 * semaphore);
	}

	void lock(const uint32_t semaphore)
	{
		while (lock_register(semaphore) != (LOCK | (CORE_ID << 8)))
		{
		}
		__DMB();
	}

	void unlock(const uint32_t semaphore)
	{
		__DMB();
		release_register(semaphore) = CORE_ID << 8;
	}

	Control::Stm32h7::Ipc::region_t region __attribute__((section(".ipc")));
}

void Control::Stm32h7::Ipc::Reset()
{
	Stm32::EnablePeripheralClock<Stm32::rcc_ahb4enr_e::HSEMEN>(Stm32::RCC->AHB4ENR);
	memset(static_cast<void*>(&region), 0, sizeof(region));
	__DMB();
	region.header.magic = MAGIC;
	__DSB();
}

bool Control::Stm32h7::Ipc::Ready()
{
	if (region.header.magic != MAGIC)
		return false;
	Stm32::EnablePeripheralClock<Stm32::rcc_ahb4enr_e::HSEMEN>(Stm32::RCC->AHB4ENR);
	return true;
}

void* Control::Stm32h7::Ipc::Map(const char* const name, const size_t size, void (*const setup)(void*))
{
	if (strnlen(name, NAME_SIZE) == NAME_SIZE)
		return nullptr;

	header_t& header = region.header;
	lock(DIRECTORY);
	for (uint32_t i = 0; i < header.count; i++)
	{
		const entry_t& entry = header.entries[i];
		if (strcmp(entry.name, name) != 0)
			continue;
		void* const found = entry.size == size ? &region.heap[entry.offset] : nullptr;
		unlock(DIRECTORY);
		return found;
	}

	const size_t rounded = (size + 31) / 32 * 32;
	if (header.count == ENTRIES || header.used + rounded > HEAP_SIZE)
	{
		unlock(DIRECTORY);
		return nullptr;
	}

	entry_t& entry = header.entries[header.count];
	strcpy(entry.name, name);
	entry.offset = header.used;
	entry.size = static_cast<uint32_t>(size);
	void* const block = &region.heap[entry.offset];
	memset(block, 0, rounded);
	setup(block);
	header.used += static_cast<uint32_t>(rounded);
	header.count++;
	unlock(DIRECTORY);
	return block;
}

uint8_t Control::Stm32h7::Ipc::Exchange(volatile uint8_t& value, const uint8_t with)
{
	lock(SWAP);
	const uint8_t was = value;
	value = with;
	unlock(SWAP);
	return was;
}

void Control::Stm32h7::Ipc::Push(const char* const text, const size_t length)
{
	console_t& console = region.header.console;
	uint32_t head = console.head;
	for (size_t i = 0; i < length; i++)
	{
		if (head - console.tail == CONSOLE_SIZE)
		{
			console.dropped = console.dropped + static_cast<uint32_t>(length - i);
			break;
		}
		console.bytes[head % CONSOLE_SIZE] = text[i];
		head++;
	}
	__DMB();
	console.head = head;
}

size_t Control::Stm32h7::Ipc::PopLines(char* const out, const size_t size)
{
	console_t& console = region.header.console;
	const uint32_t head = console.head;
	__DMB();
	const uint32_t tail = console.tail;

	uint32_t end = tail;
	for (uint32_t i = tail; i != head && i - tail < size; i++)
	{
		if (console.bytes[i % CONSOLE_SIZE] == '\n')
			end = i + 1;
	}
	if (end == tail && head - tail >= (size < CONSOLE_SIZE ? size : CONSOLE_SIZE))
		end = tail + static_cast<uint32_t>(size < head - tail ? size : head - tail);

	for (uint32_t i = tail; i != end; i++)
		out[i - tail] = console.bytes[i % CONSOLE_SIZE];
	__DMB();
	console.tail = end;
	return end - tail;
}
