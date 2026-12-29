#pragma once

#include "platform/stm32h7/svd/STM32H755_DMAMUX.h"
#include "platform/stm32h7/mcu/DmaStream.h"
#include <cstddef>
#include <cstdint>

namespace Stm32
{
	enum class dmamux1_input_t : uint8_t
	{
		DMAMUX1_REQ_GEN0 = 1,

		DMAMUX1_REQ_GEN1,

		DMAMUX1_REQ_GEN2,

		DMAMUX1_REQ_GEN3,

		DMAMUX1_REQ_GEN4,

		DMAMUX1_REQ_GEN5,

		DMAMUX1_REQ_GEN6,

		DMAMUX1_REQ_GEN7,

		ADC1_DMA,

		ADC2_DMA,

		TIM1_CH1,

		TIM1_CH2,

		TIM1_CH3,

		TIM1_CH4,

		TIM1_UP,

		TIM1_TRIG,

		TIM1_COM,

		TIM2_CH1,

		TIM2_CH2,

		TIM2_CH3,

		TIM2_CH4,

		TIM2_UP,

		TIM3_CH1,

		TIM3_CH2,

		TIM3_CH3,

		TIM3_CH4,

		TIM3_UP,

		TIM3_TRIG,

		TIM4_CH1,

		TIM4_CH2,

		TIM4_CH3,

		TIM4_UP,

		I2C1_RX_DMA,

		I2C1_TX_DMA,

		I2C2_RX_DMA,

		I2C2_TX_DMA,

		SPI1_RX_DMA,

		SPI1_TX_DMA,

		SPI2_RX_DMA,

		SPI2_TX_DMA,

		USART1_RX_DMA,

		USART1_TX_DMA,

		USART2_RX_DMA,

		USART2_TX_DMA,

		USART3_RX_DMA,

		USART3_TX_DMA,

		TIM8_CH1,

		TIM8_CH2,

		TIM8_CH3,

		TIM8_CH4,

		TIM8_UP,

		TIM8_TRIG,

		TIM8_COM,

		RESERVED,

		TIM5_CH1,

		TIM5_CH2,

		TIM5_CH3,

		TIM5_CH4,

		TIM5_UP,

		TIM5_TRIG,

		SPI3_RX_DMA,

		SPI3_TX_DMA,

		UART4_RX_DMA,

		UART4_TX_DMA,

		UART5_RX_DMA,

		UART5_TX_DMA,

		DAC_CH1_DMA,

		DAC_CH2_DMA,

		TIM6_UP,

		TIM7_UP,

		USART6_RX_DMA,

		USART6_TX_DMA,

		I2C3_RX_DMA,

		I2C3_TX_DMA,

		DCMI_DMA,

		CRYP_IN_DMA,

		CRYP_OUT_DMA,

		HASH_IN_DMA,

		UART7_RX_DMA,

		UART7_TX_DMA,

		UART8_RX_DMA,

		UART8_TX_DMA,

		SPI4_RX_DMA,

		SPI4_TX_DMA,

		SPI5_RX_DMA,

		SPI5_TX_DMA,

		SAI1A_DMA,

		SAI1B_DMA,

		SAI2A_DMA,

		SAI2B_DMA,

		SWPMI_RX_DMA,

		SWPMI_TX_DMA,

		SPDIFRX_DAT_DMA,

		SPDIFRX_CTRL_DMA,

		HR_REQ_1,

		HR_REQ_2,

		HR_REQ_3,

		HR_REQ_4,

		HR_REQ_5,

		HR_REQ_6,

		DFSDM1_DMA0,

		DFSDM1_DMA1,

		DFSDM1_DMA2,

		DFSDM1_DMA3,

		TIM15_CH1,

		TIM15_UP,

		TIM15_TRIG,

		TIM15_COM,

		TIM16_CH1,

		TIM16_UP,

		TIM17_CH1,

		TIM17_UP,

		SAI3_A_DMA,

		SAI3_B_DMA,

		ADC3_DMA
	};

	enum class dmamux_inst_t
	{
		DMAMUX1,

		DMAMUX2
	};

	template <dmamux_inst_t T_inst>
	class DmaMux
	{
		static_assert(T_inst == dmamux_inst_t::DMAMUX1, "Only DMAMUX1 is currently supported");
	public:
		template <typename T_stream>
		static bool Configure(const dmamux1_input_t input_req)
		{
			static_assert(T_stream::INDEX < DMA_STREAMS, "a DMA has streams 0 to 7");
			constexpr size_t base = T_stream::INSTANCE == dma_inst_t::DMA2 ? DMA_STREAMS : 0;
			constexpr size_t idx = base + static_cast<size_t>(T_stream::INDEX);
			constexpr uint16_t bit = 1u << idx;
			if ((claimed & bit) != 0)
				return false;

			claimed |= bit;

			DMAMUX_1->DMAMUX_CxCR[idx] = dmamux_cxcr_t::Build(
				dmamux_cxcr_t::value_t<dmamux_cxcr_e::DMAREQ_ID>(static_cast<uint32_t>(input_req))
			);

			return true;
		}

	private:
		static constexpr size_t DMA_STREAMS = 8;

		static inline uint16_t claimed;
	};
}
