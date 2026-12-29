#include "platform/stm32h7/tests/DriverTest.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/mcu/Mpu.h"
#include <cstring>

using Control::Stm32h7::NucleoH755;

namespace
{
#if defined(CONTROL_CORE_M4)
	#define SHARED

	using rx_t = Stm32::DmaStream<Stm32::dma_inst_t::DMA2, 4>;

	using tx_t = Stm32::DmaStream<Stm32::dma_inst_t::DMA2, 7>;

	using uart = Stm32::AsyncUart<Stm32::uart_inst_t::USART3, NucleoH755::dma_mux_t, rx_t, tx_t>;
#else
	#define SHARED STM32_DMA_MEMORY

	using rx_t = NucleoH755::uart_rx_dma_t;

	using tx_t = NucleoH755::uart_tx_dma_t;

	using uart = NucleoH755::async_uart_t;
#endif

	alignas(32) uint8_t in[256] SHARED;

	alignas(32) uint8_t out[256] SHARED;

	uint8_t local[8] = { 'l', 'o', 'c', 'a', 'l' };

	void start()
	{
		uart::Init<NucleoH755::CLOCKS>(Stm32::UART_FAST);
		CHECK(uart::InitTx());
		CHECK(uart::InitRx());
	}

	void finish_write()
	{
		while (uart::TxBusy())
			uart::OnInterrupt();
	}

	void finish_read()
	{
		while (uart::RxBusy())
			uart::OnInterrupt();
	}
}

DRIVER_TEST(uart, polled_write_sends_every_byte)
{
	const char text[] = "polled";
	uart::Write(reinterpret_cast<const uint8_t*>(text), sizeof(text) - 1);
	uart::WaitSent();
}

DRIVER_TEST(uart, try_write_refuses_when_full)
{
	uart::WaitSent();
	size_t taken = 0;
	while (uart::TryWrite(static_cast<uint8_t>('a' + taken)))
	{
		taken++;
		CHECK(taken < 32);
	}
	CHECK(taken == 2);
	uart::WaitSent();
}

DRIVER_TEST(uart, second_claim_of_a_stream_is_refused)
{
	CHECK(uart::InitTx());
	CHECK(!uart::InitTx());
}

DRIVER_TEST(uart, write_async_sends_from_dma)
{
	start();
	for (size_t i = 0; i < sizeof(out); i++)
		out[i] = static_cast<uint8_t>(i);
	CHECK(uart::WriteAsync(out, sizeof(out)));
	CHECK(uart::TxBusy());
	CHECK(!uart::WriteAsync(out, 1));
	finish_write();
	uart::WaitSent();
}

DRIVER_TEST(uart, writes_follow_one_another)
{
	start();
	for (uint8_t i = 0; i < 10; i++)
	{
		out[0] = static_cast<uint8_t>('0' + i);
		out[1] = '.';
		CHECK(uart::WriteAsync(out, 2));
		finish_write();
	}
	uart::WaitSent();
}

DRIVER_TEST(uart, write_of_nothing_is_refused)
{
	start();
	CHECK(!uart::WriteAsync(out, 0));
	CHECK(!uart::TxBusy());
}

DRIVER_TEST(uart, read_to_idle_ends_when_the_line_goes_quiet)
{
	start();
	for (uint32_t message = 1; message <= 3; message++)
	{
		CHECK(uart::ReadToIdle(in, sizeof(in)));
		CHECK(!uart::ReadToIdle(in, sizeof(in)));
		DriverTest::Signal(message);
		finish_read();
		CHECK(uart::RxCount() == 5 * message);
		for (size_t i = 0; i < 5 * message; i++)
			CHECK(in[i] == "hello"[i % 5]);
	}
	CHECK(uart::RxErrors() == 0);
}

DRIVER_TEST(uart, read_to_idle_ends_when_full)
{
	start();
	CHECK(uart::ReadToIdle(in, 16));
	DriverTest::Signal(1);
	finish_read();
	CHECK(uart::RxCount() == 16);
	CHECK(memcmp(in, "0123456789abcdef", 16) == 0);
	CHECK(in[16] == 0);
}

DRIVER_TEST(uart, read_starts_again_after_a_stop)
{
	start();
	CHECK(uart::ReadToIdle(in, sizeof(in)));
	rx_t::Stop();
	CHECK(!uart::RxBusy());
	CHECK(uart::ReadToIdle(in, sizeof(in)));
	DriverTest::Signal(1);
	finish_read();
	CHECK(uart::RxCount() == 3);
	CHECK(memcmp(in, "yes", 3) == 0);
}

DRIVER_TEST(uart, ring_keeps_every_byte)
{
	start();
	CHECK(uart::ReceiveRing(in, sizeof(in)));
	DriverTest::Signal(1);
	uint32_t taken = 0;
	size_t tail = 0;
	while (taken < 2000)
	{
		uart::OnInterrupt();
		const size_t head = uart::RingPosition();
		while (tail != head)
		{
			CHECK(in[tail] == static_cast<uint8_t>(taken * 7));
			taken++;
			tail = (tail + 1) % sizeof(in);
		}
	}
	CHECK(uart::RxErrors() == 0);
	CHECK(uart::RxBusy());
}

DRIVER_TEST(uart, wrong_baud_rate_is_counted)
{
	start();
	CHECK(uart::ReceiveRing(in, sizeof(in)));
	DriverTest::Signal(1);
	while (uart::RxErrors() == 0)
		uart::OnInterrupt();
	CHECK(uart::RxBusy());
}

DRIVER_TEST(uart, write_from_local_memory)
{
	start();
	CHECK(uart::WriteAsync(local, 5));
	for (int i = 0; i < 100000 && uart::TxBusy(); i++)
		uart::OnInterrupt();
#if defined(CONTROL_CORE_M4)
	CHECK(!uart::TxBusy());
	uart::WaitSent();
#else
	CHECK(uart::TxBusy());
#endif
}
