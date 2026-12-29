#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/Ipc.h"
#include <cstring>

using namespace Control::Stm32h7;

namespace
{
	struct block_t
	{
		uint8_t swapped;
	};

	void setup(void* const block)
	{
		static_cast<block_t*>(block)->swapped = 1;
	}
}

DRIVER_TEST(ipc, map_finds_the_same_block_again)
{
	Ipc::Reset();
	void* const first = Ipc::Map("one", sizeof(block_t), setup);
	void* const second = Ipc::Map("two", sizeof(block_t), setup);
	CHECK(first != nullptr);
	CHECK(second != nullptr);
	CHECK(first != second);
	CHECK(Ipc::Map("one", sizeof(block_t), setup) == first);
	CHECK(Ipc::Map("one", sizeof(block_t) + 1, setup) == nullptr);
}

DRIVER_TEST(ipc, exchange_waits_for_the_other_core)
{
	Ipc::Reset();
	block_t* const block = static_cast<block_t*>(Ipc::Map("one", sizeof(block_t), setup));
	CHECK(block != nullptr);
	CHECK(Ipc::Exchange(block->swapped, 2) == 1);
	DriverTest::Signal(1);
	DriverTest::WaitForAnswer();
	DriverTest::Signal(2);
	CHECK(Ipc::Exchange(block->swapped, 3) == 2);
	DriverTest::Signal(3);
	CHECK(block->swapped == 3);
}

DRIVER_TEST(ipc, console_pops_whole_lines)
{
	Ipc::Reset();
	char lines[32];
	Ipc::Push("half", 4);
	CHECK(Ipc::PopLines(lines, sizeof(lines)) == 0);
	Ipc::Push(" done\nmore", 10);
	CHECK(Ipc::PopLines(lines, sizeof(lines)) == 10);
	CHECK(memcmp(lines, "half done\n", 10) == 0);
	CHECK(Ipc::PopLines(lines, sizeof(lines)) == 0);
	Ipc::Push("\n", 1);
	CHECK(Ipc::PopLines(lines, sizeof(lines)) == 5);
	CHECK(Ipc::PopLines(lines, sizeof(lines)) == 0);
}
