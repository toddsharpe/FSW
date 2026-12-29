#pragma once
#include "core/BitFields.h"
#include "core/BitArray.h"

namespace Stm32
{
	enum class dma_isr_entry_e
	{
		FEIF,
		res_1,
		DMEIF,
		TEIF,
		HTIF,
		TCIF,
	};

	using dma_isr_entry_t = Bit8<
		Field<dma_isr_entry_e::FEIF, 1>,
		Field<dma_isr_entry_e::res_1, 1>,
		Field<dma_isr_entry_e::DMEIF, 1>,
		Field<dma_isr_entry_e::TEIF, 1>,
		Field<dma_isr_entry_e::HTIF, 1>,
		Field<dma_isr_entry_e::TCIF, 1>,
		ReservedField<2>
	>;

	enum class dma_isr_e
	{
		entry0,
		entry1,
		res_12,
		entry2,
		entry3,
		res_28,
	};

	using dma_isr_t = Bit32<
		Field<dma_isr_e::entry0, 6>,
		Field<dma_isr_e::entry1, 6>,
		Field<dma_isr_e::res_12, 4>,
		Field<dma_isr_e::entry2, 6>,
		Field<dma_isr_e::entry3, 6>,
		Field<dma_isr_e::res_28, 4>
	>;

	enum class dma_ifcr_entry_e
	{
		CFEIF,
		res_1,
		CDMEIF,
		CTEIF,
		CHTIF,
		CTCIF,
	};

	using dma_ifcr_entry_t = Bit8<
		Field<dma_ifcr_entry_e::CFEIF, 1>,
		Field<dma_ifcr_entry_e::res_1, 1>,
		Field<dma_ifcr_entry_e::CDMEIF, 1>,
		Field<dma_ifcr_entry_e::CTEIF, 1>,
		Field<dma_ifcr_entry_e::CHTIF, 1>,
		Field<dma_ifcr_entry_e::CTCIF, 1>,
		ReservedField<2>
	>;

	enum class dma_ifcr_e
	{
		entry0,
		entry1,
		res_12,
		entry2,
		entry3,
		res_28,
	};

	using dma_ifcr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<dma_ifcr_e::entry0, 6>,
		Field<dma_ifcr_e::entry1, 6>,
		Field<dma_ifcr_e::res_12, 4>,
		Field<dma_ifcr_e::entry2, 6>,
		Field<dma_ifcr_e::entry3, 6>,
		Field<dma_ifcr_e::res_28, 4>
	>;

	enum class dma_cr_e
	{
		EN,
		DMEIE,
		TEIE,
		HTIE,
		TCIE,
		PFCTRL,
		DIR,
		CIRC,
		PINC,
		MINC,
		PSIZE,
		MSIZE,
		PINCOS,
		PL,
		DBM,
		CT,
		TRBUFF,
		PBURST,
		MBURST,
		res_25,
	};

	using dma_cr_t = Bit32<
		Field<dma_cr_e::EN, 1>,
		Field<dma_cr_e::DMEIE, 1>,
		Field<dma_cr_e::TEIE, 1>,
		Field<dma_cr_e::HTIE, 1>,
		Field<dma_cr_e::TCIE, 1>,
		Field<dma_cr_e::PFCTRL, 1>,
		Field<dma_cr_e::DIR, 2>,
		Field<dma_cr_e::CIRC, 1>,
		Field<dma_cr_e::PINC, 1>,
		Field<dma_cr_e::MINC, 1>,
		Field<dma_cr_e::PSIZE, 2>,
		Field<dma_cr_e::MSIZE, 2>,
		Field<dma_cr_e::PINCOS, 1>,
		Field<dma_cr_e::PL, 2>,
		Field<dma_cr_e::DBM, 1>,
		Field<dma_cr_e::CT, 1>,
		Field<dma_cr_e::TRBUFF, 1>,
		Field<dma_cr_e::PBURST, 2>,
		Field<dma_cr_e::MBURST, 2>,
		Field<dma_cr_e::res_25, 7>
	>;

	enum class dma_ndtr_e
	{
		NDT,
		res_16,
	};

	using dma_ndtr_t = Bit32<
		Field<dma_ndtr_e::NDT, 16>,
		Field<dma_ndtr_e::res_16, 16>
	>;

	enum class dma_fcr_e
	{
		FTH,
		DMDIS,
		FS,
		res_6,
		FEIE,
		res_8,
	};

	using dma_fcr_t = Bit32<
		Field<dma_fcr_e::FTH, 2>,
		Field<dma_fcr_e::DMDIS, 1>,
		Field<dma_fcr_e::FS, 3>,
		Field<dma_fcr_e::res_6, 1>,
		Field<dma_fcr_e::FEIE, 1>,
		Field<dma_fcr_e::res_8, 24>
	>;

	static constexpr size_t dma_stream_count = 8;
	struct dma_stream_t
	{
		dma_cr_t CR;
		dma_ndtr_t NDTR;
		uint32_t PAR;
		uint32_t M0AR;
		uint32_t M1AR;
		dma_fcr_t FCR;
	};
	static_assert(sizeof(dma_stream_t) == 0x18);

	struct dma_t
	{
		dma_isr_t LISR;
		dma_isr_t HISR;
		dma_ifcr_t LIFCR;
		dma_ifcr_t HIFCR;
		dma_stream_t streams[dma_stream_count];
	};

	static constexpr uintptr_t _DMA_1 = 0x40020000ULL;
	static constexpr uintptr_t _DMA_2 = 0x40020400ULL;
	static volatile dma_t* const DMA_1 = reinterpret_cast<volatile dma_t*>(_DMA_1);
	static volatile dma_t* const DMA_2 = reinterpret_cast<volatile dma_t*>(_DMA_2);
}
