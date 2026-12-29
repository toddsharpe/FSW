#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"

using Control::Stm32h7::NucleoH755;

DRIVER_TEST(clock, time_never_goes_back)
{
	const Control::nano_t start = NucleoH755::Now();
	Control::nano_t last = start;
	while (last - start < 2 * Control::SECOND / 1000)
	{
		const Control::nano_t now = NucleoH755::Now();
		CHECK(now >= last);
		CHECK(now - last < Control::SECOND / 100000);
		last = now;
	}
}

DRIVER_TEST(clock, keeps_time)
{
	const Control::nano_t start = NucleoH755::Now();
	DriverTest::Signal(1);
	while (NucleoH755::Now() - start < Control::SECOND / 200)
	{
	}
	DriverTest::Signal(2);
}

DRIVER_TEST(clock, unique_id_is_read)
{
	uint8_t id[Stm32::Uid::SIZE];
	Stm32::Uid::Read(id);
	bool any = false;
	for (const uint8_t byte : id)
		any |= byte != 0;
	CHECK(any);
}
