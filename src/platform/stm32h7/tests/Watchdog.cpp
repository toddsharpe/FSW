#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/mcu/Watchdog.h"

using Control::Stm32h7::NucleoH755;

DRIVER_TEST(watchdog, resets_the_chip_unless_petted)
{
	Stm32::Watchdog::Init<Control::SECOND / 50>();
	const Control::nano_t start = NucleoH755::Now();
	while (NucleoH755::Now() - start < Control::SECOND / 10)
		Stm32::Watchdog::Pet();
	DriverTest::Signal(1);
	while (true)
	{
	}
}
