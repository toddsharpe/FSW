#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"
#include "ctrl_rt/Platform.h"

using Control::Stm32h7::NucleoH755;

extern "C" const DriverTest::test_t __start_driver_tests[];
extern "C" const DriverTest::test_t __stop_driver_tests[];

extern "C" volatile DriverTest::mailbox_t driver_test_mailbox;
volatile DriverTest::mailbox_t driver_test_mailbox;

namespace
{
	constexpr uint32_t RUN_M4 = 0xFFFFFFFF;

	[[noreturn]] void stay()
	{
		while (true)
		{
		}
	}
}

void DriverTest::Fail(const char* const expression, const char* const file, const uint32_t line)
{
	driver_test_mailbox.expression = expression;
	driver_test_mailbox.file = file;
	driver_test_mailbox.line = line;
	driver_test_mailbox.state = state_t::FAILED;
	stay();
}

void DriverTest::Signal(const uint32_t value)
{
	driver_test_mailbox.signal = value;
}

uint32_t DriverTest::WaitForAnswer()
{
	while (driver_test_mailbox.answer == 0)
	{
	}
	const uint32_t answer = driver_test_mailbox.answer;
	driver_test_mailbox.answer = 0;
	return answer;
}

bool DriverTest::Answered()
{
	return driver_test_mailbox.answer != 0;
}

extern "C" [[noreturn]] void _exit(int)
{
	DriverTest::Fail("the program exited", __FILE__, __LINE__);
}

Control::nano_t Platform::GetTime()
{
	return NucleoH755::Now();
}

extern "C" int _write(int, char* const text, const int length)
{
	uint32_t at = driver_test_mailbox.text_length;
	for (int i = 0; i < length && at < sizeof(driver_test_mailbox.text); i++)
		driver_test_mailbox.text[at++] = text[i];
	driver_test_mailbox.text_length = at;
	return length;
}

int main()
{
#if defined(CONTROL_CORE_M7)
	NucleoH755::Init();
	NucleoH755::uart_t::Init<NucleoH755::CLOCKS>(Stm32::UART_DEFAULT);
#endif
	setvbuf(stdout, nullptr, _IONBF, 0);
	driver_test_mailbox.state = DriverTest::state_t::READY;
	while (driver_test_mailbox.select == 0)
	{
	}
#if defined(CONTROL_CORE_M7)
	if (driver_test_mailbox.select == RUN_M4)
	{
		NucleoH755::StartM4();
		stay();
	}
#endif
	const DriverTest::test_t* const test = __start_driver_tests + (driver_test_mailbox.select - 1);
	if (test >= __stop_driver_tests)
		DriverTest::Fail("select names a test", __FILE__, __LINE__);

	driver_test_mailbox.state = DriverTest::state_t::RUNNING;
	test->run();
	driver_test_mailbox.state = DriverTest::state_t::PASSED;
	stay();
}
