#pragma once

#include "platform/stm32h7/svd/STM32H755_DMA.h"
#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace Stm32
{
	enum class stream_dir_t
	{
		PERIPH_TO_MEM,

		MEM_TO_PERIPH,
	};

	enum class stream_data_size_t
	{
		BYTE,

		HALF_WORD,

		WORD
	};

	enum class stream_priority_t
	{
		LOW,

		MEDIUM,

		HIGH,

		VERY_HIGH
	};

	struct stream_config_t
	{
		stream_dir_t dir;

		stream_data_size_t mem_size;

		bool mem_inc;

		stream_data_size_t periph_size;

		bool periph_inc;

		bool circular;

		bool bufferable;

		stream_priority_t priority;
	};

	static constexpr stream_config_t TX_BYTES =
	{
		.dir = stream_dir_t::MEM_TO_PERIPH,
		.mem_size = stream_data_size_t::BYTE,
		.mem_inc = true,
		.periph_size = stream_data_size_t::BYTE,
		.periph_inc = false,
		.circular = false,
		.bufferable = false,
		.priority = stream_priority_t::MEDIUM
	};

	static constexpr stream_config_t RX_BYTES =
	{
		.dir = stream_dir_t::PERIPH_TO_MEM,
		.mem_size = stream_data_size_t::BYTE,
		.mem_inc = true,
		.periph_size = stream_data_size_t::BYTE,
		.periph_inc = false,
		.circular = false,
		.bufferable = false,
		.priority = stream_priority_t::MEDIUM
	};

	enum class dma_inst_t
	{
		DMA1,

		DMA2
	};

	using dma_stream_idx_t = uint8_t;

	struct dma_stream_state_t
	{
		bool busy;

		bool circular;

		uint32_t count;
	};

	class DmaStreamBase
	{
	protected:
		[[gnu::noinline]] static void init(
			volatile dma_t* const dma,
			const size_t idx,
			dma_stream_state_t& state,
			const stream_config_t& config
		)
		{
			volatile dma_stream_t* const stream = &dma->streams[idx];
			stream->CR.Clear<dma_cr_e::EN>();
			while (stream->CR.IsSet<dma_cr_e::EN>());

			stream->CR = dma_cr_t::Build(
				dma_cr_t::value_t<dma_cr_e::DMEIE>(static_cast<uint32_t>(true)),
				dma_cr_t::value_t<dma_cr_e::TEIE>(static_cast<uint32_t>(true)),
				dma_cr_t::value_t<dma_cr_e::HTIE>(static_cast<uint32_t>(false)),
				dma_cr_t::value_t<dma_cr_e::TCIE>(static_cast<uint32_t>(true)),
				dma_cr_t::value_t<dma_cr_e::DIR>(static_cast<uint32_t>(config.dir)),
				dma_cr_t::value_t<dma_cr_e::CIRC>(static_cast<uint32_t>(config.circular)),
				dma_cr_t::value_t<dma_cr_e::PINC>(static_cast<uint32_t>(config.periph_inc)),
				dma_cr_t::value_t<dma_cr_e::MINC>(static_cast<uint32_t>(config.mem_inc)),
				dma_cr_t::value_t<dma_cr_e::PSIZE>(static_cast<uint32_t>(config.periph_size)),
				dma_cr_t::value_t<dma_cr_e::MSIZE>(static_cast<uint32_t>(config.mem_size)),
				dma_cr_t::value_t<dma_cr_e::PL>(static_cast<uint32_t>(config.priority)),
				dma_cr_t::value_t<dma_cr_e::TRBUFF>(static_cast<uint32_t>(config.bufferable))
			);

			state.busy = false;
		}

		[[gnu::noinline]] static bool start(
			volatile dma_t* const dma,
			const size_t idx,
			dma_stream_state_t& state,
			volatile void* const periph,
			const void* const memory,
			const size_t length,
			const bool circular
		)
		{
			if (state.busy || length == 0 || length > MAX_ITEMS)
				return false;

			volatile dma_stream_t* const stream = &dma->streams[idx];
			if (circular)
				stream->CR.Set<dma_cr_e::CIRC>();
			else
				stream->CR.Clear<dma_cr_e::CIRC>();
			state.circular = circular;
			stream->PAR = reinterpret_cast<uint32_t>(periph);
			stream->M0AR = reinterpret_cast<uint32_t>(memory);
			stream->NDTR = dma_ndtr_t::Build(
				dma_ndtr_t::value_t<dma_ndtr_e::NDT>(length)
			);
			state.count = length;

			get_ifcr(dma, idx) = static_cast<uint32_t>(FLAGS) << entry_shift(idx);

			__DMB();
			stream->CR.Set<dma_cr_e::EN>();
			state.busy = true;

			return true;
		}

		[[gnu::noinline]] static void stop(volatile dma_t* const dma, const size_t idx, dma_stream_state_t& state)
		{
			volatile dma_stream_t* const stream = &dma->streams[idx];
			stream->CR.Clear<dma_cr_e::EN>();
			while (stream->CR.IsSet<dma_cr_e::EN>());
			state.busy = false;
		}

		[[gnu::noinline]] static void on_interrupt(
			volatile dma_t* const dma,
			const size_t idx,
			dma_stream_state_t& state
		)
		{
			const uint32_t shift = entry_shift(idx);
			const uint32_t isr = idx < LOW_STREAMS ? dma->LISR.Value() : dma->HISR.Value();
			const uint8_t value = (isr >> shift) & FLAGS;
			if (value == 0)
				return;

			get_ifcr(dma, idx) = static_cast<uint32_t>(value) << shift;
			const dma_isr_entry_t flags(value);

			if (flags.IsSet<dma_isr_entry_e::DMEIF>())
				printf("dma stream %u: direct mode error\n", static_cast<unsigned>(idx));

			if (flags.IsSet<dma_isr_entry_e::TEIF>())
				printf("dma stream %u: transfer error\n", static_cast<unsigned>(idx));

			if (flags.IsSet<dma_isr_entry_e::TCIF>() && !state.circular)
			{
				__DMB();
				state.busy = false;
			}
		}

	private:
		static constexpr uint8_t FLAGS = dma_isr_entry_t::Build<
			dma_isr_entry_e::FEIF,
			dma_isr_entry_e::DMEIF,
			dma_isr_entry_e::TEIF,
			dma_isr_entry_e::HTIF,
			dma_isr_entry_e::TCIF
		>();

		static constexpr size_t MAX_ITEMS = UINT16_MAX;

		static constexpr size_t LOW_STREAMS = dma_stream_count / 2;

		static constexpr uint32_t entry_shift(const size_t idx)
		{
			constexpr uint8_t shifts[LOW_STREAMS] = { 0, 6, 16, 22 };
			return shifts[idx % LOW_STREAMS];
		}

		static volatile dma_ifcr_t& get_ifcr(volatile dma_t* const dma, const size_t idx)
		{
			return idx < LOW_STREAMS ? dma->LIFCR : dma->HIFCR;
		}
	};

	template <dma_inst_t T_inst, dma_stream_idx_t T_idx>
	class DmaStream : DmaStreamBase
	{
		static_assert(T_idx < dma_stream_count, "Invalid stream index");
	public:
		static constexpr dma_inst_t INSTANCE = T_inst;

		static constexpr dma_stream_idx_t INDEX = T_idx;

		static void Init(const stream_config_t& config)
		{
			enable_clock();
			init(get_instance(), T_idx, state, config);
		}

		static bool Start(
			volatile void* const periph,
			const void* const memory,
			const size_t length,
			const bool circular = false
		)
		{
			return start(get_instance(), T_idx, state, periph, memory, length, circular);
		}

		static void Stop()
		{
			stop(get_instance(), T_idx, state);
		}

		static size_t Count()
		{
			volatile dma_stream_t* const stream = &get_instance()->streams[T_idx];
			const uint32_t remaining = stream->NDTR.GetItem<dma_ndtr_e::NDT>();
			__DMB();
			return state.count - remaining;
		}

		static void OnInterrupt()
		{
			on_interrupt(get_instance(), T_idx, state);
		}

		static bool IsBusy()
		{
			return state.busy;
		}

	private:
		static void enable_clock()
		{
			if constexpr (T_inst == dma_inst_t::DMA1)
				EnablePeripheralClock<rcc_ahb1enr_e::DMA1EN>(RCC->AHB1ENR);
			else if constexpr (T_inst == dma_inst_t::DMA2)
				EnablePeripheralClock<rcc_ahb1enr_e::DMA2EN>(RCC->AHB1ENR);
		}

		static volatile dma_t* get_instance()
		{
			if constexpr (INSTANCE == dma_inst_t::DMA1)
				return DMA_1;
			else
				return DMA_2;
		}

		static inline dma_stream_state_t state;
	};
}
