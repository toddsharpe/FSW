#include "platform/stm32h7/Rtt.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Control::Stm32h7::Rtt
{
	static constexpr uint32_t SIZE = 1024;

	/**
	 * The ID backwards, so a host that searches memory does not find it in the program.
	 */
	static constexpr char REVERSED_ID[] = "TTR REGGES";

	static constexpr size_t ID_LENGTH = sizeof(REVERSED_ID) - 1;

	struct ring_t
	{
		const char* name;
		uint8_t* buffer;
		uint32_t size;
		volatile uint32_t write;
		volatile uint32_t read;
		uint32_t flags;
	};

	/**
	 * SEGGER's control block, then what it points to, which the next program finds here too.
	 */
	struct terminal_t
	{
		volatile char id[16];
		int32_t up_count;
		int32_t down_count;
		ring_t up;
		ring_t down;
		char name[12];
		uint8_t buffer[SIZE];
	};
	static_assert(sizeof(ring_t) == 24);
	static_assert(offsetof(terminal_t, up) == 24 && offsetof(terminal_t, down) == 48);
}

/**
 * The name hosts look for in an ELF.
 */
extern "C"
{
	Control::Stm32h7::Rtt::terminal_t _SEGGER_RTT __attribute__((section(".rtt")));
}

namespace Control::Stm32h7::Rtt
{
	static bool Valid()
	{
		for (size_t i = 0; i < ID_LENGTH; i++)
		{
			if (_SEGGER_RTT.id[i] != REVERSED_ID[ID_LENGTH - 1 - i])
				return false;
		}
		const ring_t& up = _SEGGER_RTT.up;
		return up.buffer == _SEGGER_RTT.buffer && up.size == SIZE && up.write < SIZE && up.read < SIZE;
	}

	/**
	 * Clears it a word at a time, since a narrower write reads the word first, and after a power-on that is noise. The ID goes in last, once the rest is there for a host to read.
	 */
	void Reset()
	{
		volatile uint32_t* const words = reinterpret_cast<volatile uint32_t*>(&_SEGGER_RTT);
		for (size_t i = 0; i < sizeof(_SEGGER_RTT) / sizeof(uint32_t); i++)
			words[i] = 0;

		_SEGGER_RTT.up_count = 1;
		_SEGGER_RTT.down_count = 1;
		strcpy(_SEGGER_RTT.name, "Terminal");
		_SEGGER_RTT.up.name = _SEGGER_RTT.name;
		_SEGGER_RTT.up.buffer = _SEGGER_RTT.buffer;
		_SEGGER_RTT.up.size = SIZE;

		__DMB();
		for (size_t i = 0; i < ID_LENGTH; i++)
			_SEGGER_RTT.id[i] = REVERSED_ID[ID_LENGTH - 1 - i];
		__DMB();
	}

	void Write(const ro_buffer_t text)
	{
		uint32_t primask;
		__asm volatile ("mrs %0, primask\n\tcpsid i" : "=r"(primask) :: "memory");

		if (!Valid())
			Reset();

		ring_t& up = _SEGGER_RTT.up;
		const uint32_t write = up.write;
		const uint32_t read = up.read;
		const uint32_t free = (read <= write ? SIZE : 0) + read - write - 1;
		if (text.size() <= free)
		{
			const size_t first = std::min<size_t>(text.size(), SIZE - write);
			memcpy(_SEGGER_RTT.buffer + write, text.data(), first);
			memcpy(_SEGGER_RTT.buffer, text.data() + first, text.size() - first);
			__DMB();
			up.write = (write + text.size()) % SIZE;
		}

		__asm volatile ("msr primask, %0" :: "r"(primask) : "memory");
	}
}
