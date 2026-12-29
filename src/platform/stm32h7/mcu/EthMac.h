#pragma once

#include "net/Net.h"
#include "net/Ethernet.h"
#include "net/MacHash.h"
#include "net/Packet.h"
#include "net/NetIf.h"
#include "net/Socket.h"
#include "core/Error.h"
#include "ctrl_rt/Platform.h"
#include "platform/stm32h7/mcu/EthPhy.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include "platform/stm32h7/mcu/SysCfg.h"
#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/svd/STM32H755_ETH.h"
#include "platform/stm32h7/svd/STM32H755_ETHMAC.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include <cstdio>

namespace Stm32
{
	static constexpr size_t ETH_TX_COUNT = 4;

	/**
	 * A frame takes two, its own and its stamp's.
	 */
	static constexpr size_t ETH_RX_COUNT = 16;

	static constexpr size_t ETH_RX_BUFFER_SIZE = (Net::BUFFER_SIZE + 15) / 16 * 16;

	struct eth_mac_dma_t
	{
		DMA_ALIGN volatile TxDesc tx_descriptors[ETH_TX_COUNT];

		DMA_ALIGN uint8_t tx_buffers[ETH_TX_COUNT][Net::BUFFER_SIZE];

		DMA_ALIGN volatile RxDesc rx_descriptors[ETH_RX_COUNT];

		DMA_ALIGN uint8_t rx_buffers[ETH_RX_COUNT][ETH_RX_BUFFER_SIZE];
	};

	/**
	 * The Ethernet MAC, at 100 Mb/s full duplex. Init waits for the link, and nothing looks at it after that: frames pass whenever it is there. It stamps every frame that comes in, and each that asks on its way out, by a clock of its own, which starts at the board's time and runs at its pace until AdjustTime.
	 */
	class EthMac
	{
	public:
		/**
		 * How long Init waits for the link before the board goes on without it.
		 */
		static constexpr nano_t LINK_PATIENCE = 3 * SECOND;

		/**
		 * How long to hold off sending once the link is up. Frames sent in its first few milliseconds are lost on the way.
		 */
		static constexpr nano_t LINK_SETTLE = SECOND / 10;

		constexpr EthMac(eth_mac_dma_t& rings) :
			rings(rings)
		{
		}

		void Init(const Net::eth_mac_t& mac)
		{
			this->mac = mac;
			EnablePeripheralClock<rcc_ahb1enr_e::ETH1MACEN, rcc_ahb1enr_e::ETH1TXEN, rcc_ahb1enr_e::ETH1RXEN>(RCC->AHB1ENR);

			RCC->AHB1RSTR.Set<rcc_ahb1rstr_e::ETH1MACRST>();
			SysCfg::SelectPhy(syscfg_phy_t::RMII);
			RCC->AHB1RSTR.Clear<rcc_ahb1rstr_e::ETH1MACRST>();
			(void)RCC->AHB1RSTR.Value();

			ETHERNET_MAC->DMAMR.Set<ethernet_dmamr_e::SWR>();
			while (ETHERNET_MAC->DMAMR.IsSet<ethernet_dmamr_e::SWR>()) {}

			ETHERNET_MAC->MACMDIOAR.Set(ethernet_macmdioar_t::value_t<ethernet_macmdioar_e::CR>(MDIO_DIV_102));
			EthPhy::Init();

			start_clock();

			for (size_t i = 0; i < ETH_RX_COUNT; ++i)
				arm_rx(i);
			__DMB();

			ETHERNET_MAC->DMACRxRLR.Set(ethernet_dmacrxrlr_t::value_t<ethernet_dmacrxrlr_e::RDRL>(ETH_RX_COUNT - 1));
			ETHERNET_MAC->DMACRxDLAR = (uint32_t)(uintptr_t)&rings.rx_descriptors[0];
			ETHERNET_MAC->DMACRxDTPR = (uint32_t)(uintptr_t)&rings.rx_descriptors[ETH_RX_COUNT - 1];

			ETHERNET_MAC->DMACTxRLR.Set(ethernet_dmactxrlr_t::value_t<ethernet_dmactxrlr_e::TDRL>(ETH_TX_COUNT - 1));
			ETHERNET_MAC->DMACTxDLAR = (uint32_t)(uintptr_t)&rings.tx_descriptors[0];
			ETHERNET_MAC->DMACTxDTPR = (uint32_t)(uintptr_t)&rings.tx_descriptors[0];

			ETHERNET_MAC->MACPFR.Set<ethernet_macpfr_e::HMC>();
			ETHERNET_MAC->MACA0LR = static_cast<uint32_t>(mac.bytes[5]) | (static_cast<uint32_t>(mac.bytes[4]) << 8) | (static_cast<uint32_t>(mac.bytes[3]) << 16) | (static_cast<uint32_t>(mac.bytes[2]) << 24);
			ETHERNET_MAC->MACA0HR = static_cast<uint32_t>(mac.bytes[1]) | (static_cast<uint32_t>(mac.bytes[0]) << 8) | (1u << 31);

			ETHERNET_MAC->MTLRxQOMR.Set<ethernet_mtlrxqomr_e::RSF>();
			ETHERNET_MAC->MTLTxQOMR.Set(
				ethernet_mtltxqomr_t::value_t<ethernet_mtltxqomr_e::TSF>(1),
				ethernet_mtltxqomr_t::value_t<ethernet_mtltxqomr_e::TXQEN>(0b10)
			);

			ETHERNET_MAC->DMACRxCR.Set(ethernet_dmacrxcr_t::value_t<ethernet_dmacrxcr_e::RBSZ>(ETH_RX_BUFFER_SIZE));
			ETHERNET_MAC->DMACRxCR.Set<ethernet_dmacrxcr_e::SR>();
			ETHERNET_MAC->DMACTxCR.Set<ethernet_dmactxcr_e::ST>();
			ETHERNET_MAC->MACCR.Set<ethernet_maccr_e::CST, ethernet_maccr_e::DM, ethernet_maccr_e::FES>();
			ETHERNET_MAC->MACCR.Set<ethernet_maccr_e::RE, ethernet_maccr_e::TE>();

			wait_for_link();
		}

		void Receive(Net::NetIf& net_if)
		{
			post_tx_stamps();

			while (true)
			{
				const volatile RxDesc& desc = rings.rx_descriptors[rx_index];
				const ethernet_rdes3_wb_t status = desc.dma.RDES3.Value();
				if (status.IsSet<ethernet_rdes3_wb_e::OWN>())
					break;

				// The DMA writes a frame's stamp after the frame, in the next descriptor.
				const volatile RxDesc& next = rings.rx_descriptors[(rx_index + 1) % ETH_RX_COUNT];
				const bool stamped = desc.dma.RDES1.IsSet<ethernet_rdes1_wb_e::TSA>();
				if (stamped && next.ctx.RDES3.IsSet<ethernet_rdes3_ctx_e::OWN>())
					break;

				const size_t length = status.GetItem<ethernet_rdes3_wb_e::PL>();
				const bool whole = (
					status.IsSet<ethernet_rdes3_wb_e::FD>() &&
					status.IsSet<ethernet_rdes3_wb_e::LD>() &&
					status.IsClear<ethernet_rdes3_wb_e::ES>() &&
					length <= ETH_RX_BUFFER_SIZE
				);
				const buffer_t frame = whole ? Net::AllocRx(length) : buffer_t{};
				if (!frame.empty())
				{
					memcpy(frame.data(), rings.rx_buffers[rx_index], length);
					Net::Packet packet(frame, length);
					packet.received = stamped ? to_time(next.ctx.TimestampHigh, next.ctx.TimestampLow) : 0;
					Net::Ethernet::Receive(net_if, packet);
					if (!packet.taken)
						Net::FreeRx(frame);
				}

				next_rx();
				if (stamped)
					next_rx();
			}

			// A DMA that ran out of descriptors stays stopped until this is written, so it is on every call.
			__DMB();
			ETHERNET_MAC->DMACRxDTPR = (uint32_t)(uintptr_t)&rings.rx_descriptors[rx_index];
		}

		bool Send(Net::Packet& packet)
		{
			RET_IF_COND(packet.Length(), >, Net::BUFFER_SIZE, false);
			post_tx_stamps();

			volatile TxDesc& desc = rings.tx_descriptors[tx_index];
			if (desc.sw.TDES3.IsSet<ethernet_tdes3_e::OWN>())
				return false;

			memcpy(rings.tx_buffers[tx_index], packet.Buffer(), packet.Length());
			desc.sw.TDES0 = (uint32_t)(uintptr_t)rings.tx_buffers[tx_index];
			desc.sw.TDES1 = 0;
			desc.sw.TDES2 = ethernet_tdes2_t::Build(
				ethernet_tdes2_t::value_t<ethernet_tdes2_e::B1L>(packet.Length()),
				ethernet_tdes2_t::value_t<ethernet_tdes2_e::TTSE>(packet.stamp_fd != Net::Socket::CLOSED_FD)
			);
			stamp_fds[tx_index] = packet.stamp_fd;
			__DMB();
			desc.sw.TDES3 = ethernet_tdes3_t::Build(
				ethernet_tdes3_t::value_t<ethernet_tdes3_e::FL>(packet.Length()),
				ethernet_tdes3_t::value_t<ethernet_tdes3_e::FD>(1),
				ethernet_tdes3_t::value_t<ethernet_tdes3_e::LD>(1),
				ethernet_tdes3_t::value_t<ethernet_tdes3_e::OWN>(1)
			);
			__DMB();

			tx_index = (tx_index + 1) % ETH_TX_COUNT;
			ETHERNET_MAC->DMACTxDTPR = (uint32_t)(uintptr_t)&rings.tx_descriptors[tx_index];

			Net::FreeTx(packet.backing);
			return true;
		}

		void Filter(const std::span<const Net::eth_mac_t> groups)
		{
			const Net::MacHash::table_t table = Net::MacHash::Table(groups);
			ETHERNET_MAC->MACHT0R = table.low;
			ETHERNET_MAC->MACHT1R = table.high;
		}

		const Net::eth_mac_t& GetMac() const
		{
			return mac;
		}

		nano_t GetTime() const
		{
			// The seconds may turn between the two reads.
			uint32_t seconds = 0;
			uint32_t nanoseconds = 0;
			do
			{
				seconds = ETHERNET_MAC->MACSTSR.Value();
				nanoseconds = ETHERNET_MAC->MACSTNR.Value();
			}
			while (ETHERNET_MAC->MACSTSR.Value() != seconds);
			return seconds * SECOND + nanoseconds;
		}

		/**
		 * A step falls short by the time it takes to make, under a microsecond.
		 */
		void AdjustTime(const nano_t step, const int32_t rate)
		{
			set_rate(rate);
			if (step != 0)
				set_time(GetTime() + step);
		}

	private:
		/**
		 * The management bus's clock, HCLK over 102, for an HCLK of 150 to 250 MHz.
		 */
		static constexpr uint32_t MDIO_DIV_102 = 0b0100;

		/**
		 * What the MAC's clock gains each time its accumulator overflows, in nanoseconds: two ticks of an HCLK of 200 MHz.
		 */
		static constexpr uint32_t CLOCK_STEP = 10;

		/**
		 * What the accumulator gains each tick for the clock to run at HCLK's pace, half of what it holds.
		 */
		static constexpr uint32_t CLOCK_ADDEND = 1u << 31;

		/**
		 * Starts the MAC's clock at the board's time, in the fine method, whose rate can be set. The two run off one PLL, so they stay together until it is.
		 */
		void start_clock()
		{
			ETHERNET_MAC->MACTSCR.Set<ethernet_mactscr_e::TSENA, ethernet_mactscr_e::TSENALL, ethernet_mactscr_e::TSCTRLSSR>();
			ETHERNET_MAC->MACSSIR.Set(ethernet_macssir_t::value_t<ethernet_macssir_e::SSINC>(CLOCK_STEP));
			set_rate(0);
			ETHERNET_MAC->MACTSCR.Set<ethernet_mactscr_e::TSCFUPDT>();
			set_time(Platform::GetTime());
		}

		void set_rate(const int32_t rate)
		{
			ETHERNET_MAC->MACTSAR = static_cast<uint32_t>(CLOCK_ADDEND + static_cast<int64_t>(CLOCK_ADDEND) * rate / SECOND);
			ETHERNET_MAC->MACTSCR.Set<ethernet_mactscr_e::TSADDREG>();
			while (ETHERNET_MAC->MACTSCR.IsSet<ethernet_mactscr_e::TSADDREG>()) {}
		}

		void set_time(const nano_t time)
		{
			ETHERNET_MAC->MACSTSUR = static_cast<uint32_t>(time / SECOND);
			ETHERNET_MAC->MACSTNUR = static_cast<uint32_t>(time % SECOND);
			ETHERNET_MAC->MACTSCR.Set<ethernet_mactscr_e::TSINIT>();
			while (ETHERNET_MAC->MACTSCR.IsSet<ethernet_mactscr_e::TSINIT>()) {}
		}

		/**
		 * A stamp as a time. All ones is how the MAC marks a corrupt one, which reads as none.
		 */
		static nano_t to_time(const uint32_t seconds, const uint32_t nanoseconds)
		{
			return seconds == UINT32_MAX ? 0 : seconds * SECOND + nanoseconds;
		}

		/**
		 * Posts the stamps of the frames that have gone, oldest first.
		 */
		void post_tx_stamps()
		{
			for (size_t i = 0; i < ETH_TX_COUNT; ++i)
			{
				const size_t index = (tx_index + i) % ETH_TX_COUNT;
				if (stamp_fds[index] == Net::Socket::CLOSED_FD)
					continue;

				const volatile TxDesc& desc = rings.tx_descriptors[index];
				const ethernet_tdes3_wb_t status = desc.dma.TDES3.Value();
				if (status.IsSet<ethernet_tdes3_wb_e::OWN>())
					return;

				if (status.IsSet<ethernet_tdes3_wb_e::TTSS>())
					Net::Socket::PostTxStamp(stamp_fds[index], to_time(desc.dma.TDES1, desc.dma.TDES0));
				stamp_fds[index] = Net::Socket::CLOSED_FD;
			}
		}

		void wait_for_link()
		{
			const nano_t start = Platform::GetTime();
			while (!EthPhy::LinkUp())
			{
				if (Platform::GetTime() - start >= LINK_PATIENCE)
				{
					printf("eth: no link, going on without it\n");
					return;
				}
			}
			printf("eth: link up in %lu ms\n", static_cast<unsigned long>((Platform::GetTime() - start) / (SECOND / 1000)));
			const nano_t up = Platform::GetTime();
			while (Platform::GetTime() - up < LINK_SETTLE) {}
		}

		void arm_rx(const size_t i)
		{
			volatile RxDesc& desc = rings.rx_descriptors[i];
			desc.sw.RDES0 = (uint32_t)(uintptr_t)rings.rx_buffers[i];
			desc.sw.RDES1 = 0;
			desc.sw.RDES2 = 0;
			__DMB();
			desc.sw.RDES3 = ethernet_rdes3_t::Build<ethernet_rdes3_e::BUF1V, ethernet_rdes3_e::OWN>();
		}

		void next_rx()
		{
			arm_rx(rx_index);
			rx_index = (rx_index + 1) % ETH_RX_COUNT;
		}

		eth_mac_dma_t& rings;

		Net::eth_mac_t mac = {};

		size_t tx_index = 0;

		/**
		 * The socket each frame in the ring owes its stamp to, or CLOSED_FD.
		 */
		int stamp_fds[ETH_TX_COUNT] = {};

		size_t rx_index = 0;
	};
}
