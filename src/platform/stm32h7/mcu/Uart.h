#pragma once

#include "platform/stm32h7/svd/STM32H755_USART.h"
#include "platform/stm32h7/mcu/DmaMux.h"
#include "platform/stm32h7/mcu/DmaStream.h"
#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace Stm32
{
	struct uart_config_t
	{
		uint32_t baud_rate;

		bool tx_rx_swap;
	};

	enum class uart_inst_t
	{
		USART1,

		USART2,

		USART3,

		UART4,

		UART5,

		USART6,

		UART7,

		UART8
	};

	static constexpr uart_config_t const UART_NET = { .baud_rate = 3000000, .tx_rx_swap = false };

	static constexpr uart_config_t const UART_FAST = { .baud_rate = 921600, .tx_rx_swap = false };

	static constexpr uart_config_t const UART_DEFAULT = { .baud_rate = 115200, .tx_rx_swap = false };

	template <uart_inst_t T_inst>
	class Uart
	{
		Uart() = delete;

	public:
		template <clocks_t T_clocks>
		static void Init(const uart_config_t& config)
		{
			enable_clock();

			volatile usart_t* const instance = get_inst();
			instance->CR1.Clear<usart_cr1_e::UE>();
			instance->BRR = calculate_brr(get_clk<T_clocks>(), config.baud_rate);

			instance->CR2.Set(usart_cr2_t::value_t<usart_cr2_e::SWAP>(config.tx_rx_swap));

			instance->CR1.Set<usart_cr1_e::RE, usart_cr1_e::TE, usart_cr1_e::UE>();
		}

		static void Write(const uint8_t* buffer, const size_t length)
		{
			volatile usart_t* const instance = get_inst();

			for (size_t i = 0; i < length; i++)
			{
				while (instance->ISR.IsClear<usart_isr_e::TXFNF>()) { };
				instance->TDR = buffer[i];
			}
			while (instance->ISR.IsClear<usart_isr_e::TXFNF>()) { };
		}

		static bool TryWrite(const uint8_t byte)
		{
			volatile usart_t* const instance = get_inst();
			if (instance->ISR.IsClear<usart_isr_e::TXFNF>())
				return false;
			instance->TDR = byte;
			return true;
		}

		static void WaitSent()
		{
			volatile usart_t* const instance = get_inst();
			while (instance->ISR.IsClear<usart_isr_e::TC>()) { };
		}

	protected:
		static volatile usart_t* get_inst()
		{
			if constexpr (T_inst == uart_inst_t::USART1)
				return USART_1;
			else if constexpr (T_inst == uart_inst_t::USART2)
				return USART_2;
			else if constexpr (T_inst == uart_inst_t::USART3)
				return USART_3;
			else if constexpr (T_inst == uart_inst_t::UART4)
				return UART_4;
			else if constexpr (T_inst == uart_inst_t::UART5)
				return UART_5;
			else if constexpr (T_inst == uart_inst_t::USART6)
				return USART_6;
			else if constexpr (T_inst == uart_inst_t::UART7)
				return UART_7;
			else if constexpr (T_inst == uart_inst_t::UART8)
				return UART_8;
			else static_assert(false);
		}

	private:
		static constexpr uint32_t calculate_brr(const uint32_t pclk, const uint32_t baud_rate)
		{
			return (pclk + (baud_rate / 2U)) / baud_rate;
		}

		template <clocks_t T_clocks>
		static uint32_t get_clk()
		{
			if constexpr (T_inst == uart_inst_t::USART1 || T_inst == uart_inst_t::USART6)
				return T_clocks.apb2_clk;
			else
				return T_clocks.apb1_clk;
		}

		static void enable_clock()
		{
			if constexpr (T_inst == uart_inst_t::USART1) EnablePeripheralClock<rcc_apb2enr_e::USART1EN>(RCC->APB2ENR);
			else if constexpr (T_inst == uart_inst_t::USART2) EnablePeripheralClock<rcc_apb1lenr_e::USART2EN>(RCC->APB1LENR);
			else if constexpr (T_inst == uart_inst_t::USART3) EnablePeripheralClock<rcc_apb1lenr_e::USART3EN>(RCC->APB1LENR);
			else if constexpr (T_inst == uart_inst_t::UART4) EnablePeripheralClock<rcc_apb1lenr_e::UART4EN>(RCC->APB1LENR);
			else if constexpr (T_inst == uart_inst_t::UART5) EnablePeripheralClock<rcc_apb1lenr_e::UART5EN>(RCC->APB1LENR);
			else if constexpr (T_inst == uart_inst_t::USART6) EnablePeripheralClock<rcc_apb2enr_e::USART6EN>(RCC->APB2ENR);
			else if constexpr (T_inst == uart_inst_t::UART7) EnablePeripheralClock<rcc_apb1lenr_e::USART7EN>(RCC->APB1LENR);
			else if constexpr (T_inst == uart_inst_t::UART8) EnablePeripheralClock<rcc_apb1lenr_e::USART8EN>(RCC->APB1LENR);
			else static_assert(false);
		}
	};

	template <uart_inst_t T_inst>
	constexpr dmamux1_input_t GetUartTxInput()
	{
		if constexpr (T_inst == uart_inst_t::USART1) return dmamux1_input_t::USART1_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART2) return dmamux1_input_t::USART2_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART3) return dmamux1_input_t::USART3_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART4) return dmamux1_input_t::UART4_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART5) return dmamux1_input_t::UART5_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART6) return dmamux1_input_t::USART6_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART7) return dmamux1_input_t::UART7_TX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART8) return dmamux1_input_t::UART8_TX_DMA;
		else
			static_assert(false, "Invalid UART instance");
	}

	template <uart_inst_t T_inst>
	constexpr dmamux1_input_t GetUartRxInput()
	{
		if constexpr (T_inst == uart_inst_t::USART1) return dmamux1_input_t::USART1_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART2) return dmamux1_input_t::USART2_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART3) return dmamux1_input_t::USART3_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART4) return dmamux1_input_t::UART4_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART5) return dmamux1_input_t::UART5_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::USART6) return dmamux1_input_t::USART6_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART7) return dmamux1_input_t::UART7_RX_DMA;
		else if constexpr (T_inst == uart_inst_t::UART8) return dmamux1_input_t::UART8_RX_DMA;
		else
			static_assert(false, "Invalid UART instance");
	}

	template <uart_inst_t T_inst, typename T_dma_mux, typename T_rx_stream, typename T_tx_stream>
	class AsyncUart : public Uart<T_inst>
	{
		using base_t = Uart<T_inst>;
		AsyncUart() = delete;

	public:
		static bool InitTx()
		{
			T_tx_stream::Init(for_uart(TX_BYTES));
			constexpr dmamux1_input_t tx_input = GetUartTxInput<T_inst>();
			if (!T_dma_mux::template Configure<T_tx_stream>(tx_input))
				return false;

			volatile usart_t* const instance = base_t::get_inst();
			instance->CR3.Set<usart_cr3_e::DMAT>();
			return true;
		}

		static bool InitRx()
		{
			T_rx_stream::Init(for_uart(RX_BYTES));
			constexpr dmamux1_input_t rx_input = GetUartRxInput<T_inst>();
			if (!T_dma_mux::template Configure<T_rx_stream>(rx_input))
				return false;

			volatile usart_t* const instance = base_t::get_inst();
			instance->CR3.Set<usart_cr3_e::DMAR>();
			return true;
		}

		static bool WriteAsync(const void* buffer, const size_t length)
		{
			if (TxBusy())
				return false;

			if (!T_tx_stream::Start(&base_t::get_inst()->TDR, buffer, length))
				return false;

			return true;
		}

		static bool ReadToIdle(void* buffer, const size_t length)
		{
			if (RxBusy())
				return false;

			volatile usart_t* const inst = base_t::get_inst();
			inst->RQR.Set<usart_rqr_e::RXFRQ>();
			if (!T_rx_stream::Start(&inst->RDR, buffer, length))
				return false;

			inst->ICR.Set<usart_icr_e::IDLECF>();
			inst->CR1.Set<usart_cr1_e::IDLEIE>();

			return true;
		}

		static bool ReceiveRing(void* buffer, const size_t length)
		{
			if (RxBusy())
				return false;

			volatile usart_t* const inst = base_t::get_inst();
			inst->RQR.Set<usart_rqr_e::RXFRQ>();
			if (!T_rx_stream::Start(&inst->RDR, buffer, length, true))
				return false;

			inst->CR1.Clear<usart_cr1_e::IDLEIE>();
			ring = true;
			return true;
		}

		static size_t RingPosition()
		{
			return T_rx_stream::Count();
		}

		[[gnu::noinline]] static void OnInterrupt()
		{
			if constexpr (!std::is_void<T_rx_stream>::value)
			{
				volatile usart_t* const inst = base_t::get_inst();
				const usart_isr_t isr(inst->ISR.Value());
				const uint32_t seen = isr.Value() & RX_FLAGS;
				if (seen != 0)
				{
					inst->ICR = seen;
					if (isr.IsSet<usart_isr_e::IDLE>() && !ring)
						T_rx_stream::Stop();

					rx_errors += isr.IsSet<usart_isr_e::ORE>();
					rx_errors += isr.IsSet<usart_isr_e::NF>();
					rx_errors += isr.IsSet<usart_isr_e::FE>();
					rx_errors += isr.IsSet<usart_isr_e::PE>();
				}

				T_rx_stream::OnInterrupt();
			}

			if constexpr (!std::is_void<T_tx_stream>::value)
			{
				T_tx_stream::OnInterrupt();
			}
		}

		static uint32_t RxErrors() { return rx_errors; }

		static bool RxBusy()
		{
			return T_rx_stream::IsBusy();
		}

		static bool TxBusy()
		{
			return T_tx_stream::IsBusy();
		}

		static size_t RxCount()
		{
			return T_rx_stream::Count();
		}

	private:
		static constexpr stream_config_t for_uart(stream_config_t config)
		{
			config.bufferable = true;
			return config;
		}

		static constexpr uint32_t RX_FLAGS = usart_isr_t::Build<
			usart_isr_e::IDLE,
			usart_isr_e::ORE,
			usart_isr_e::NF,
			usart_isr_e::FE,
			usart_isr_e::PE
		>();

		static inline uint32_t rx_errors = 0;

		static inline bool ring = false;
	};
}
