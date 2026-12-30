#include "nighthawk/blocks/Pid.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace nighthawk;

struct PidTest
{
	bool active = true;
	float setpoint = 0, measurement = 0, rate = 0;
	float command = 0, integral = 0;

	const Pid::Inputs in{ active, measurement, rate, setpoint };
	const Pid::Outputs out{ command, integral };
};

//Kd, Ki, Kp, Limit, Period
constexpr Pid::Params PD{ 0.5f, 0.0f, 2.0f, 10.0f, 10'000'000 };
constexpr Pid::Params PID{ 0.5f, 0.25f, 2.0f, 10.0f, 10'000'000 };

static bool near(const float a, const float b)
{
	return std::fabs(a - b) < 0.001f;
}

void proportional_and_rate()
{
	PidTest t{ .setpoint = 3, .measurement = 1, .rate = 2 };
	Pid::Run<PD>(t.in, t.out);
	assert(t.command == 3); //2 * (3 - 1) - 0.5 * 2
}

void integral_adds_up()
{
	PidTest t{ .setpoint = 1 };
	for (int i = 0; i < 100; i++)
		Pid::Run<PID>(t.in, t.out);
	assert(near(t.integral, 1)); //an error of 1 for 1 s
	assert(near(t.command, 2.25f)); //2 * 1 + 0.25 * 1
}

void limited_both_ways()
{
	PidTest high{ .setpoint = 100 }, low{ .setpoint = -100 };
	Pid::Run<PD>(high.in, high.out);
	Pid::Run<PD>(low.in, low.out);
	assert(high.command == 10 && low.command == -10);
}

void integral_waits_at_limit()
{
	PidTest t{ .setpoint = 20 };
	for (int i = 0; i < 1000; i++)
		Pid::Run<PID>(t.in, t.out);
	assert(t.command == 10 && t.integral == 0);
}

void integral_comes_back()
{
	PidTest t{ .setpoint = -1, .integral = 60 };
	Pid::Run<PID>(t.in, t.out);
	assert(t.command == 10 && t.integral < 60); //2 * -1 + 0.25 * 60 is still over 10
}

void inactive_clears()
{
	PidTest t{ .active = false, .command = 5, .integral = 3 };
	Pid::Run<PID>(t.in, t.out);
	assert(t.command == 0 && t.integral == 0);
}

#define TEST(name) name(); printf("ok  %s\n", #name)

int main()
{
	TEST(proportional_and_rate);
	TEST(integral_adds_up);
	TEST(limited_both_ways);
	TEST(integral_waits_at_limit);
	TEST(integral_comes_back);
	TEST(inactive_clears);
	return 0;
}
