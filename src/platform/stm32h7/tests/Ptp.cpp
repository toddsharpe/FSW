#include "platform/stm32h7/tests/DriverTest.h"
#include "core/CircularBuffer.h"
#include "net/NetIf.h"
#include "net/PtpClient.h"
#include <cstdlib>
#include <cstring>

namespace
{
	using Net::Ptp::msg_t;

	constexpr nano_t MILLISECOND = SECOND / 1000;

	/**
	 * This board's clock less UTC, as one that counts from its boot has it, and the path each way.
	 */
	constexpr nano_t OFFSET = -1'790'000'000 * SECOND + 123'456'789;

	constexpr nano_t PATH = 1'500;

	constexpr nano_t TAI = 37 * SECOND;

	constexpr Net::Ptp::port_identity_t BOARD = { { 0x02, 0x11, 0x22, 0xFF, 0xFE, 0x33, 0x44, 0x55 }, 1 };

	constexpr Net::Ptp::port_identity_t MASTER = { { 1, 2, 3, 4, 5, 6, 7, 8 }, 1 };

	constexpr Net::Ptp::port_identity_t OTHER = { { 1, 2, 3, 4, 5, 6, 7, 9 }, 1 };

	struct datagram_t
	{
		uint8_t bytes[Net::Ptp::RX_SIZE];

		size_t length;

		nano_t received;
	};

	/**
	 * The client's sockets, with what the wire would bring put in by the test. The first opened is the event port's.
	 */
	struct fake_socket_t
	{
		static inline int opened = 0;

		static inline CircularBuffer<datagram_t, 8> waiting[2] = {};

		static inline CircularBuffer<nano_t, 8> stamps = {};

		static inline datagram_t sent = {};

		static inline int sends = 0;

		static int Create(Net::NetIf&, const Net::proto_t)
		{
			return ++opened;
		}

		static bool Bind(const int fd, const Net::endpoint_t endpoint)
		{
			return endpoint == Net::endpoint_t{ Net::EMPTY, static_cast<uint16_t>(318 + fd) };
		}

		static bool Join(Net::NetIf&, const Net::ipv4_addr_t group)
		{
			return group == Net::ipv4_addr_t(224, 0, 1, 129);
		}

		static bool SendTo(const int fd, const void* const buffer, const size_t length, const Net::endpoint_t dst, const bool stamp)
		{
			CHECK(fd == 1 && stamp);
			CHECK((dst == Net::endpoint_t{ Net::ipv4_addr_t(224, 0, 1, 129), 319 }));
			memcpy(sent.bytes, buffer, length);
			sent.length = length;
			sends++;
			return true;
		}

		static bool Recv(const int fd, void* const buffer, const size_t length, size_t& bytes_read, Net::endpoint_t*, nano_t* const received)
		{
			CircularBuffer<datagram_t, 8>& queue = waiting[fd - 1];
			if (queue.IsEmpty())
				return false;
			CHECK(queue.Peek().length <= length);
			bytes_read = queue.Peek().length;
			memcpy(buffer, queue.Peek().bytes, bytes_read);
			*received = queue.Peek().received;
			queue.Pop();
			return true;
		}

		static bool TakeTxStamp(const int, nano_t& time)
		{
			if (stamps.IsEmpty())
				return false;
			time = stamps.Peek();
			stamps.Pop();
			return true;
		}
	};

	struct fake_driver_t
	{
		void Receive(Net::NetIf&)
		{
		}

		bool Send(Net::Packet&)
		{
			return false;
		}

		const Net::eth_mac_t& GetMac() const
		{
			return mac;
		}

		void Filter(const std::span<const Net::eth_mac_t>)
		{
		}

		nano_t GetTime() const
		{
			return clock;
		}

		void AdjustTime(const nano_t step, const int32_t rate)
		{
			steps += step != 0;
			clock += step;
			this->rate = rate;
		}

		Net::eth_mac_t mac = Net::eth_mac_t(0x02, 0x11, 0x22, 0x33, 0x44, 0x55);

		/**
		 * The clock the client adjusts, for the tests that let time pass on it.
		 */
		nano_t clock = 5 * SECOND;

		int32_t rate = 0;

		int steps = 0;
	};

	struct message_t
	{
		msg_t type;

		uint16_t sequence;

		/**
		 * The timestamp it carries.
		 */
		nano_t time;

		/**
		 * When it came in, by the board's clock.
		 */
		nano_t received;

		nano_t correction = 0;

		uint16_t flags = 0;

		Net::Ptp::port_identity_t source = MASTER;

		Net::Ptp::port_identity_t requester = BOARD;

		uint8_t domain = 0;

		uint8_t version = 2;

		/**
		 * Bytes short of the length its type has.
		 */
		uint16_t missing = 0;
	};

	fake_driver_t driver;

	Net::NetIf net_if{ Net::NetDriver::Bind(driver) };

	Net::PtpClient<fake_socket_t> client;

	nano_t now = SECOND;

	void put(uint8_t* const at, const uint64_t value, const size_t bytes)
	{
		for (size_t i = 0; i < bytes; i++)
			at[i] = static_cast<uint8_t>(value >> 8 * (bytes - 1 - i));
	}

	void arrive(const message_t& message)
	{
		const size_t whole = message.type == msg_t::ANNOUNCE ? 64 : message.type == msg_t::DELAY_RESP ? 54 : 44;
		datagram_t datagram = { .bytes = {}, .length = whole - message.missing, .received = message.received };
		uint8_t* const at = datagram.bytes;
		at[0] = static_cast<uint8_t>(message.type);
		at[1] = message.version;
		put(&at[2], datagram.length, 2);
		at[4] = message.domain;
		put(&at[6], message.flags, 2);
		put(&at[8], static_cast<uint64_t>(message.correction) << 16, 8);
		memcpy(&at[20], message.source.clock, 8);
		put(&at[28], message.source.port, 2);
		put(&at[30], message.sequence, 2);
		put(&at[34], message.time / SECOND, 6);
		put(&at[40], message.time % SECOND, 4);
		if (message.type == msg_t::ANNOUNCE)
			put(&at[44], TAI / SECOND, 2);
		if (message.type == msg_t::DELAY_RESP)
		{
			memcpy(&at[44], message.requester.clock, 8);
			put(&at[52], message.requester.port, 2);
		}
		CHECK(fake_socket_t::waiting[at[0] < 4 ? 0 : 1].Push(datagram));
	}

	/**
	 * UTC at a time by the board's clock.
	 */
	nano_t utc(const nano_t time)
	{
		return time - OFFSET;
	}

	void step(const int cycles = 1, const nano_t period = MILLISECOND)
	{
		for (int i = 0; i < cycles; i++)
		{
			now += period;
			client.Dispatch(now);
		}
	}

	void start()
	{
		net_if.ethernet.addr = net_if.driver.GetMac();
		CHECK(client.Init(net_if));
		step();
	}

	void announce(const Net::Ptp::port_identity_t& source = MASTER)
	{
		arrive({ .type = msg_t::ANNOUNCE, .sequence = 0, .time = 0, .received = now, .source = source });
		step(2);
	}

	/**
	 * A one-step Sync that left the master now, and the Delay_Req it gets.
	 */
	void sync(const uint16_t sequence, const Net::Ptp::port_identity_t& source = MASTER)
	{
		arrive({ .type = msg_t::SYNC, .sequence = sequence, .time = utc(now), .received = now + PATH, .source = source });
		step(2);
	}

	/**
	 * The stamp of the Delay_Req, gone now, and its answer.
	 */
	void answer(const uint16_t sequence, const Net::Ptp::port_identity_t& source = MASTER)
	{
		CHECK(fake_socket_t::stamps.Push(now));
		arrive({ .type = msg_t::DELAY_RESP, .sequence = sequence, .time = utc(now + PATH), .received = now, .source = source });
		step(2);
	}

	/**
	 * The master's time, for the tests that hold the driver's clock on it.
	 */
	nano_t master = 1'790'000'000 * SECOND;

	/**
	 * How much faster than the master the driver's clock runs by itself, in ppb.
	 */
	constexpr nano_t DRIFT = 7'600'000;

	void pass(const nano_t span)
	{
		const nano_t pace = DRIFT + driver.rate + DRIFT * driver.rate / SECOND;
		master += span;
		driver.clock += span + span * pace / SECOND;
	}

	/**
	 * One whole exchange, with the driver's clock its stamps, and what is left of a quarter of a second after it.
	 */
	void exchange()
	{
		const nano_t left = master;
		pass(PATH);
		arrive({ .type = msg_t::SYNC, .sequence = 0, .time = left, .received = driver.clock });
		step(2);
		pass(MILLISECOND);
		CHECK(fake_socket_t::stamps.Push(driver.clock));
		pass(PATH);
		arrive({ .type = msg_t::DELAY_RESP, .sequence = static_cast<uint16_t>(fake_socket_t::sends), .time = master, .received = driver.clock });
		step(2);
		pass(SECOND / 4 - MILLISECOND - 2 * PATH);
	}

	bool held()
	{
		return client.Measured() && std::abs(driver.clock - master) <= 20;
	}

	bool right()
	{
		return client.Measured() && client.Offset() == OFFSET && client.PathDelay() == PATH;
	}
}

DRIVER_TEST(ptp, reads_a_message_of_ptp4ls)
{
	// A Follow_Up as ptp4l sent it, from port 1 of a clock on the loopback interface.
	constexpr uint8_t FOLLOW_UP[] =
	{
		0x08, 0x12, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
		0x00, 0xfe, 0x00, 0x00, 0x6a, 0xb2, 0x79, 0x42, 0x00, 0x4d, 0xc5, 0x10
	};
	Deserializer deser(FOLLOW_UP, sizeof(FOLLOW_UP));
	Net::Ptp::header_t hdr = {};
	CHECK(Net::Ptp::ReadHeader(deser, hdr));
	CHECK(hdr.type == msg_t::FOLLOW_UP && hdr.version == 2 && hdr.length == 44 && hdr.domain == 0 && hdr.sequence == 0);
	CHECK((hdr.source == Net::Ptp::port_identity_t{ { 0, 0, 0, 0xFF, 0xFE, 0, 0, 0 }, 1 }));
	CHECK(Net::Ptp::ReadTimestamp(deser) == 1'790'081'346 * SECOND + 5'096'720);
}

DRIVER_TEST(ptp, measures_a_two_step_master_on_tai)
{
	step(2);
	CHECK(fake_socket_t::opened == 0);

	start();
	announce();
	arrive({ .type = msg_t::ANNOUNCE, .sequence = 1, .time = 0, .received = now, .flags = 0x0008 });

	// A switch on the way held the Sync for 120 ns, which its and its Follow_Up's corrections say.
	arrive({ .type = msg_t::SYNC, .sequence = 7, .time = 0, .received = now + PATH + 120, .correction = 100, .flags = 0x0200 });
	step(3);
	CHECK(fake_socket_t::sends == 0);
	arrive({ .type = msg_t::FOLLOW_UP, .sequence = 7, .time = utc(now - 3 * MILLISECOND) + TAI, .received = now, .correction = 20 });
	step(2);

	constexpr uint8_t DELAY_REQ[] =
	{
		0x01, 0x02, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x02, 0x11, 0x22, 0xff, 0xfe, 0x33, 0x44, 0x55, 0x00, 0x01, 0x00, 0x01,
		0x01, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	};
	CHECK(fake_socket_t::sends == 1);
	CHECK(fake_socket_t::sent.length == sizeof(DELAY_REQ) && memcmp(fake_socket_t::sent.bytes, DELAY_REQ, sizeof(DELAY_REQ)) == 0);

	// The answer and the stamp may come in either order, and it takes both.
	arrive({ .type = msg_t::DELAY_RESP, .sequence = 1, .time = utc(now + PATH + 40) + TAI, .received = now, .correction = 40 });
	const nano_t gone = now;
	step(3);
	CHECK(!client.Measured());
	CHECK(fake_socket_t::stamps.Push(gone));
	step(2);
	CHECK(right());
}

DRIVER_TEST(ptp, measures_every_sync_of_a_one_step_master)
{
	start();
	announce();
	for (uint16_t i = 1; i <= 3; i++)
	{
		sync(i);
		CHECK(fake_socket_t::sends == i);
		answer(i);
	}
	CHECK(right());
}

DRIVER_TEST(ptp, passes_over_what_is_not_for_it)
{
	start();

	// No master yet: another domain's, another version's and a short Announce are none, nor is a Sync alone.
	arrive({ .type = msg_t::ANNOUNCE, .sequence = 0, .time = 0, .received = now, .domain = 1 });
	arrive({ .type = msg_t::ANNOUNCE, .sequence = 0, .time = 0, .received = now, .version = 1 });
	arrive({ .type = msg_t::ANNOUNCE, .sequence = 0, .time = 0, .received = now, .missing = 1 });
	step(2);
	sync(1);
	announce();
	CHECK(fake_socket_t::sends == 0);

	// Another master's Sync, one with no stamp, and a Follow_Up of another Sync.
	announce(OTHER);
	sync(2, OTHER);
	arrive({ .type = msg_t::SYNC, .sequence = 3, .time = utc(now), .received = 0 });
	step(2);
	CHECK(fake_socket_t::sends == 0);
	arrive({ .type = msg_t::SYNC, .sequence = 4, .time = 0, .received = now + PATH, .flags = 0x0200 });
	arrive({ .type = msg_t::FOLLOW_UP, .sequence = 3, .time = utc(now), .received = now });
	arrive({ .type = msg_t::FOLLOW_UP, .sequence = 4, .time = utc(now), .received = now, .source = OTHER });
	step(3);
	CHECK(fake_socket_t::sends == 0);

	// The Sync it takes, and then one that comes while the exchange is under way.
	sync(5);
	CHECK(fake_socket_t::sends == 1);
	step();
	arrive({ .type = msg_t::SYNC, .sequence = 6, .time = 0, .received = now });

	// The answer to another board, to another request, and from another master.
	arrive({ .type = msg_t::DELAY_RESP, .sequence = 1, .time = 0, .received = now, .requester = OTHER });
	arrive({ .type = msg_t::DELAY_RESP, .sequence = 2, .time = 0, .received = now });
	arrive({ .type = msg_t::DELAY_RESP, .sequence = 1, .time = 0, .received = now, .source = OTHER });
	CHECK(fake_socket_t::stamps.Push(now));
	const nano_t gone = now;
	step(3);
	CHECK(!client.Measured());

	arrive({ .type = msg_t::DELAY_RESP, .sequence = 1, .time = utc(gone + PATH), .received = now });
	step(2);
	CHECK(right());
}

DRIVER_TEST(ptp, asks_again_when_an_answer_is_lost)
{
	start();
	announce();

	// The first goes unanswered for a second, and its late stamp is not taken for the next one's.
	sync(1);
	step(999);
	sync(2);
	CHECK(fake_socket_t::sends == 1);
	step(5);
	CHECK(fake_socket_t::stamps.Push(1));
	sync(3);
	CHECK(fake_socket_t::sends == 2);
	answer(2);
	CHECK(right());

	// Lost answers leave the last measurement standing, until the sixth in a row lets the master go.
	for (uint16_t i = 3; i <= 8; i++)
	{
		sync(i);
		CHECK(fake_socket_t::sends == i && client.Measured());
		step(1002);
	}
	CHECK(!client.Measured());
	sync(9);
	CHECK(fake_socket_t::sends == 8);
}

DRIVER_TEST(ptp, lets_a_quiet_master_go)
{
	start();
	announce();
	sync(1);
	answer(1);
	CHECK(right());

	// Its last Sync never gets its Follow_Up, and the next master's of that number is not it.
	step(4000);
	arrive({ .type = msg_t::SYNC, .sequence = 2, .time = 0, .received = now, .flags = 0x0200 });
	step(900);
	CHECK(client.Measured());
	step(110);
	CHECK(!client.Measured());

	announce(OTHER);
	arrive({ .type = msg_t::FOLLOW_UP, .sequence = 2, .time = utc(now), .received = now, .source = OTHER });
	step(3);
	CHECK(fake_socket_t::sends == 1);
	sync(1, OTHER);
	answer(2, OTHER);
	CHECK(right());
}

DRIVER_TEST(ptp, holds_a_clock_on_its_master)
{
	start();
	announce();

	// For a second it leaves the clock alone to learn its rate, and steps it onto the master once that is right.
	for (int i = 0; i < 4; i++)
		exchange();
	CHECK(client.Measured() && driver.rate == 0);
	exchange();
	CHECK(driver.rate < -7'500'000 && driver.steps == 0);
	exchange();
	CHECK(driver.steps == 1 && held());
	for (int i = 0; i < 40; i++)
	{
		exchange();
		CHECK(held());
	}
	CHECK(driver.steps == 1);

	// An offset too small to step over is closed by the rate: 0.35 of it, 0.03 of it over the quarter second, and 0.1 of its change.
	const int32_t learned = driver.rate;
	driver.clock += 100'000;
	exchange();
	CHECK(std::abs(learned - driver.rate - 75'750) < 50);
	for (int i = 0; i < 400; i++)
		exchange();
	CHECK(driver.steps == 1 && held());

	// The master's own time jumps.
	master += 3 * SECOND;
	for (int i = 0; i < 7; i++)
		exchange();
	CHECK(driver.steps == 2 && held());

	// With the master gone the clock keeps the rate it learned, and the next master's time is stepped onto.
	driver.clock += 500'000;
	exchange();
	const int32_t pulled = driver.rate;
	step(5002);
	CHECK(!client.Measured() && driver.rate > pulled + 100'000);
	driver.clock = master;
	pass(60 * SECOND);
	CHECK(std::abs(driver.clock - master) < 1'000'000);
	announce();
	for (int i = 0; i < 8; i++)
		exchange();
	CHECK(driver.steps == 3 && held());

	// A master whose time jumps while the rate is learned gives a wrong one, which is learned again.
	master += 3 * SECOND;
	exchange();
	master += 3 * SECOND;
	for (int i = 0; i < 6; i++)
		exchange();
	CHECK(driver.rate > 0);
	for (int i = 0; i < 6; i++)
		exchange();
	CHECK(held());
}

DRIVER_TEST(ptp, drops_a_sync_from_before_a_step)
{
	start();
	announce();
	exchange();
	pass(SECOND);
	exchange();

	// It comes in once the exchange that ends in the step has its answer, and so waits in its socket over the step.
	arrive({ .type = msg_t::SYNC, .sequence = 0, .time = master, .received = driver.clock });
	step(2);
	CHECK(fake_socket_t::stamps.Push(driver.clock));
	arrive({ .type = msg_t::DELAY_RESP, .sequence = 3, .time = master, .received = driver.clock });
	step();
	arrive({ .type = msg_t::SYNC, .sequence = 0, .time = master, .received = driver.clock });
	CHECK(driver.steps == 0);
	step();
	CHECK(driver.steps == 1);
	step(3);
	CHECK(fake_socket_t::sends == 3);

	exchange();
	CHECK(fake_socket_t::sends == 4);
}
