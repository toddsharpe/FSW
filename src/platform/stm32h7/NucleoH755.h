#pragma once

#include "net/NetIf.h"
#include "platform/stm32h7/CoreStart.h"
#include "platform/stm32h7/boot/Layout.h"
#include "platform/stm32h7/mcu/DmaMux.h"
#include "platform/stm32h7/mcu/DmaStream.h"
#include "platform/stm32h7/mcu/EthMac.h"
#include "platform/stm32h7/mcu/Gpio.h"
#include "platform/stm32h7/mcu/Rcc.h"
#include "platform/stm32h7/mcu/SysCfg.h"
#include "platform/stm32h7/mcu/TimerClock.h"
#include "platform/stm32h7/mcu/Uart.h"
#include "platform/stm32h7/mcu/Uid.h"
#include "ctrl_rt/Time.h"

namespace Control::Stm32h7
{
	class NucleoH755
	{
		NucleoH755() = delete;

	public:
		static constexpr const char* NAME = "NUCLEO-H755ZI-Q";

		static constexpr uint32_t HSE_FREQ = 8'000'000;

		static constexpr Stm32::rcc_config_t RCC_CONFIG =
		{
			.supply = Stm32::pwr_supply_t::DIRECT_SMPS,
			.pll_source = Stm32::pll_src_t::HSE,
			.hse = HSE_FREQ,
			.hse_bypass = true,
			.pll1 =
			{
				.enabled = true,
				.div_m = 2,
				.div_n = 200,
				.div_p = 2,
				.div_q = 4,
				.div_r = 2
			},
			.pll2 = {},
			.pll3 = {},
			.sys = {
				.src = Stm32::sys_src_t::PLL1,
				.sys_clk_div = Stm32::sys_clk_t::DIV1,
				.hpb_clk_div = Stm32::hpb_clk_t::DIV2,
				.apb3_div = Stm32::apb_div_t::DIV2,
				.apb1_div = Stm32::apb_div_t::DIV2,
				.apb2_div = Stm32::apb_div_t::DIV2,
				.apb4_div = Stm32::apb_div_t::DIV2,
			},
			.i2c_123 = Stm32::i2c_src_t::PCLK1,
			.flash_latency = 2
		};

		static constexpr Stm32::clocks_t CLOCKS = Stm32::GetClocks<RCC_CONFIG>();
		static_assert(CLOCKS.sys_clk == 400'000'000 && CLOCKS.hbp_clk == 200'000'000);

		using rcc_t = Stm32::Rcc<RCC_CONFIG>;

		using green_t = Stm32::OutputPin<Stm32::gpio_port_t::B, 0>;

		using yellow_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 1>;

		using red_t = Stm32::OutputPin<Stm32::gpio_port_t::B, 14>;

		using button_t = Stm32::InputPin<Stm32::gpio_port_t::C, 13>;

		using id0_t = Stm32::InputPin<Stm32::gpio_port_t::C, 8>;

		using id1_t = Stm32::InputPin<Stm32::gpio_port_t::C, 9>;

		using id2_t = Stm32::InputPin<Stm32::gpio_port_t::C, 10>;

		using id3_t = Stm32::InputPin<Stm32::gpio_port_t::C, 11>;

		using uart_t = Stm32::Uart<Stm32::uart_inst_t::USART3>;

		using dma_mux_t = Stm32::DmaMux<Stm32::dmamux_inst_t::DMAMUX1>;

		using uart_rx_dma_t = Stm32::DmaStream<Stm32::dma_inst_t::DMA1, 0>;

		using uart_tx_dma_t = Stm32::DmaStream<Stm32::dma_inst_t::DMA1, 1>;

		using async_uart_t = Stm32::AsyncUart<Stm32::uart_inst_t::USART3, dma_mux_t, uart_rx_dma_t, uart_tx_dma_t>;

		using uart_tx_t = Stm32::AlternatePin<Stm32::gpio_port_t::D, 8, Stm32::AF7_UART3>;

		using uart_rx_t = Stm32::AlternatePin<Stm32::gpio_port_t::D, 9, Stm32::AF7_UART3>;

		using rmii_ref_clk_t = Stm32::AlternatePin<Stm32::gpio_port_t::A, 1, Stm32::AF11_ETH>;

		using rmii_mdio_t = Stm32::AlternatePin<Stm32::gpio_port_t::A, 2, Stm32::AF11_ETH>;

		using rmii_mdc_t = Stm32::AlternatePin<Stm32::gpio_port_t::C, 1, Stm32::AF11_ETH>;

		using rmii_crs_dv_t = Stm32::AlternatePin<Stm32::gpio_port_t::A, 7, Stm32::AF11_ETH>;

		using rmii_rxd0_t = Stm32::AlternatePin<Stm32::gpio_port_t::C, 4, Stm32::AF11_ETH>;

		using rmii_rxd1_t = Stm32::AlternatePin<Stm32::gpio_port_t::C, 5, Stm32::AF11_ETH>;

		using rmii_tx_en_t = Stm32::AlternatePin<Stm32::gpio_port_t::G, 11, Stm32::AF11_ETH>;

		using rmii_txd0_t = Stm32::AlternatePin<Stm32::gpio_port_t::G, 13, Stm32::AF11_ETH>;

		using rmii_txd1_t = Stm32::AlternatePin<Stm32::gpio_port_t::B, 13, Stm32::AF11_ETH>;

		using pins_t = Stm32::GpioPins<
			green_t::Setup(),
			yellow_t::Setup(),
			red_t::Setup(),
			button_t::Setup(Stm32::GPIO_INPUT),
			id0_t::Setup(Stm32::GPIO_INPUT_PULL_DOWN),
			id1_t::Setup(Stm32::GPIO_INPUT_PULL_DOWN),
			id2_t::Setup(Stm32::GPIO_INPUT_PULL_DOWN),
			id3_t::Setup(Stm32::GPIO_INPUT_PULL_DOWN),
			uart_tx_t::Setup(Stm32::GPIO_UART),
			uart_rx_t::Setup(Stm32::GPIO_UART),
			rmii_ref_clk_t::Setup(Stm32::GPIO_ETH),
			rmii_mdio_t::Setup(Stm32::GPIO_ETH),
			rmii_mdc_t::Setup(Stm32::GPIO_ETH),
			rmii_crs_dv_t::Setup(Stm32::GPIO_ETH),
			rmii_rxd0_t::Setup(Stm32::GPIO_ETH),
			rmii_rxd1_t::Setup(Stm32::GPIO_ETH),
			rmii_tx_en_t::Setup(Stm32::GPIO_ETH),
			rmii_txd0_t::Setup(Stm32::GPIO_ETH),
			rmii_txd1_t::Setup(Stm32::GPIO_ETH)
		>;

		static constexpr Net::ipv4_addr_t ADDRESS = Net::ipv4_addr_t(10, 248, 0, 2);

		/**
		 * The host the bootloader fetches images from, by TFTP.
		 */
		static constexpr Net::ipv4_addr_t GROUND = Net::ipv4_addr_t(10, 248, 0, 1);

		static void Init()
		{
			Stm32::StartCore<rcc_t>();
			clock.Init();
			pins_t::Init();
		}

		/**
		 * Starts the M4 on the program the bootrom copied into SRAM1.
		 */
		static void StartM4()
		{
			Stm32::SysCfg::SetM4Boot(Boot::M4_ALIAS);
			Stm32::RCC->GCR.Set<Stm32::rcc_gcr_e::BOOT_C2>();
		}

		static void StartEthernet()
		{
			uint8_t uid[Stm32::Uid::SIZE];
			Stm32::Uid::Read(uid);
			mac.Init(Net::eth_mac_t(0x02, uid[0], uid[1], uid[2], uid[3], uid[4]));
		}

		/**
		 * The board's id, 0 to 15: a pin wired to 3V3 is a 1, and an open one a 0.
		 */
		static uint8_t ReadId()
		{
			return id0_t::Read() | id1_t::Read() << 1 | id2_t::Read() << 2 | id3_t::Read() << 3;
		}

		static Control::nano_t Now()
		{
			return clock.GetTime();
		}

		static void Heartbeat(const Control::nano_t now)
		{
			green_t::Set(now % SECOND < SECOND / 2);
		}

		static void Fail()
		{
			green_t::Set(false);
			red_t::Set(true);
		}

		static Stm32::eth_mac_dma_t mac_dma;

		static inline Stm32::EthMac mac{mac_dma};

		static inline Net::NetIf eth{Net::NetDriver::Bind(mac)};

	private:
		static inline Stm32::TimerClock<CLOCKS> clock;
	};
}
