#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"

using namespace Stm32;

DRIVER_TEST(gpio, output_drives_its_pin)
{
	using pin_t = OutputPin<gpio_port_t::F, 3>;
	pin_t::Init(true);
	CHECK((GPIOF->IDR.Get<3>() == 1));
	pin_t::Set(false);
	CHECK((GPIOF->IDR.Get<3>() == 0));
	pin_t::Set(true);
	CHECK((GPIOF->IDR.Get<3>() == 1));
}

DRIVER_TEST(gpio, active_low_output_is_inverted)
{
	using pin_t = OutputPin<gpio_port_t::F, 4, true>;
	pin_t::Init(false);
	CHECK((GPIOF->IDR.Get<4>() == 1));
	pin_t::Set(true);
	CHECK((GPIOF->IDR.Get<4>() == 0));
}

DRIVER_TEST(gpio, output_leaves_other_pins_alone)
{
	OutputPin<gpio_port_t::F, 5>::Init(true);
	OutputPin<gpio_port_t::F, 6>::Init(false);
	OutputPin<gpio_port_t::F, 6>::Set(true);
	OutputPin<gpio_port_t::F, 6>::Set(false);
	CHECK((GPIOF->IDR.Get<5>() == 1));
	CHECK((GPIOF->IDR.Get<6>() == 0));
}

DRIVER_TEST(gpio, input_follows_its_pin)
{
	using pin_t = InputPin<gpio_port_t::F, 7>;
	pin_t::Init();
	DriverTest::Signal(1);
	DriverTest::WaitForAnswer();
	CHECK(pin_t::Read());
	DriverTest::Signal(2);
	DriverTest::WaitForAnswer();
	CHECK(!pin_t::Read());
}

DRIVER_TEST(gpio, pull_up_holds_an_open_input)
{
	using pin_t = InputPin<gpio_port_t::F, 8>;
	pin_t::Init(GPIO_INPUT_PULL_UP);
	CHECK(pin_t::Read());
}

DRIVER_TEST(gpio, alternate_pin_takes_its_function)
{
	using pin_t = AlternatePin<gpio_port_t::F, 7, AF7_UART7>;
	pin_t::Init(GPIO_UART);
	DriverTest::Signal(1);
}
