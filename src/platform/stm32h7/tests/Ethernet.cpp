#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"
#include "net/IPv4.h"
#include "net/Net.h"
#include "net/PtpClient.h"
#include "net/Socket.h"
#include <cstdio>
#include <cstdlib>

#if defined(CONTROL_CORE_M7)

using Control::Stm32h7::NucleoH755;

namespace
{
	void turn()
	{
		Net::PreDispatch(NucleoH755::eth, NucleoH755::Now());
		Net::Socket::Dispatch();
	}

	void start()
	{
		NucleoH755::StartEthernet();
		Net::Init(NucleoH755::eth, NucleoH755::ADDRESS);
	}

	constexpr Net::endpoint_t GROUP = { Net::ipv4_addr_t(239, 1, 1, 1), 9000 };

	int join()
	{
		const int fd = Net::Socket::Create(NucleoH755::eth, Net::proto_t::UDP);
		CHECK(Net::Socket::Bind(fd, GROUP));
		CHECK(Net::IPv4::Join(NucleoH755::eth, GROUP.addr));
		return fd;
	}
}

DRIVER_TEST(ethernet, answers_until_told_to_stop)
{
	start();
	DriverTest::Signal(1);
	while (!DriverTest::Answered())
		turn();
}

DRIVER_TEST(ethernet, takes_a_burst_longer_than_its_ring)
{
	start();
	const int fd = join();
	DriverTest::Signal(1);
	DriverTest::WaitForAnswer();
	for (int i = 0; i < 1000; i++)
		turn();

	int taken = 0;
	uint8_t data[100];
	size_t length = 0;
	nano_t last = 0;
	nano_t received = 0;
	while (Net::Socket::Recv(fd, data, sizeof(data), length, nullptr, &received))
	{
		CHECK(received > last);
		last = received;
		taken++;
	}
	CHECK(taken == 12);
}

DRIVER_TEST(ethernet, stamps_frames_as_they_pass_the_wire)
{
	start();
	const int fd = join();
	const int other = Net::Socket::Create(NucleoH755::eth, Net::proto_t::UDP);
	nano_t before = NucleoH755::Now();
	DriverTest::Signal(1);
	DriverTest::WaitForAnswer();
	for (int i = 0; i < 1000; i++)
		turn();

	uint8_t data[100];
	size_t length = 0;
	nano_t time = 0;
	while (Net::Socket::Recv(fd, data, sizeof(data), length, nullptr, &time))
	{
		CHECK(time > before && time < NucleoH755::Now());
		printf("rx %lu\n", static_cast<unsigned long>(time));
	}

	// More than the MAC's ring holds. A datagram says which it is, and those that leave 2 over 3 ask for no stamp.
	before = NucleoH755::Now();
	for (uint8_t i = 0; i < 7; i++)
		CHECK(Net::Socket::SendTo(fd, &i, sizeof(i), GROUP, i % 3 != 2));
	const uint8_t unstamped = 8;
	CHECK(Net::Socket::SendTo(other, &unstamped, sizeof(unstamped), GROUP));
	for (int i = 0; i < 1000; i++)
		turn();

	while (Net::Socket::TakeTxStamp(fd, time))
	{
		CHECK(time > before && time < NucleoH755::Now());
		printf("tx %lu\n", static_cast<unsigned long>(time));
	}
	CHECK(!Net::Socket::TakeTxStamp(other, time));

	// A full buffer keeps the newest, and closing the socket empties it.
	for (nano_t i = 1; i <= 9; i++)
		Net::Socket::PostTxStamp(fd, i);
	CHECK(Net::Socket::TakeTxStamp(fd, time) && time == 2);
	CHECK(Net::Socket::Close(fd));
	CHECK(!Net::Socket::TakeTxStamp(fd, time));
	CHECK(!Net::Socket::TakeTxStamp(Net::Socket::Create(NucleoH755::eth, Net::proto_t::UDP), time));
}

DRIVER_TEST(ethernet, adjusts_its_clock)
{
	start();
	Net::NetDriver& driver = NucleoH755::eth.driver;
	const auto ahead = [&]() -> nano_t
	{
		const nano_t now = NucleoH755::Now();
		return driver.GetTime() - now;
	};

	// At its own pace it keeps the board's time, and a rate of 1% is 10 us in a millisecond.
	for (const int32_t rate : { 0, 10'000'000, -10'000'000 })
	{
		driver.AdjustTime(0, rate);
		const nano_t before = ahead();
		const nano_t from = NucleoH755::Now();
		while (NucleoH755::Now() - from < SECOND / 1000) {}
		CHECK(std::abs(ahead() - before - rate / 1000) < 200);
	}

	// Read over the turn of a second, from a little further before it each time.
	driver.AdjustTime(0, 0);
	for (nano_t before = 1000; before < 1500; before += 10)
	{
		nano_t last = driver.GetTime();
		const nano_t second = (last / SECOND + 1) * SECOND;
		driver.AdjustTime(second - before - last, 0);
		last = driver.GetTime();
		CHECK(last > second - before && last < second);
		while (last < second)
		{
			const nano_t time = driver.GetTime();
			CHECK(time > last && time - last < 1000);
			last = time;
		}
	}

	const nano_t time = driver.GetTime();
	driver.AdjustTime(-20 * SECOND, 0);
	CHECK(std::abs(driver.GetTime() - time + 20 * SECOND) < 1000);
}

DRIVER_TEST(ethernet, holds_its_clock_on_a_ptp_master)
{
	start();
	Net::PtpClient client;
	CHECK(client.Init(NucleoH755::eth));
	DriverTest::Signal(1);
	nano_t last = 0;
	while (!DriverTest::Answered())
	{
		turn();
		client.Dispatch(NucleoH755::Now());

		const nano_t time = NucleoH755::eth.driver.GetTime();
		CHECK(time > last);
		last = time;
	}
	CHECK(client.Measured());
	printf("ptp %ld %ld\n", static_cast<long>(client.Offset()), static_cast<long>(client.PathDelay()));
}

#endif
