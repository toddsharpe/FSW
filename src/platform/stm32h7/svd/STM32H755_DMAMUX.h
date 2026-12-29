#pragma once
#include "core/BitArray.h"
#include "core/BitFields.h"

namespace Stm32
{
	enum class dmamux_cxcr_e
	{
		DMAREQ_ID,
		res_7,
		SOIE,
		EGE,
		res_10,
		SE,
		SPOL,
		NBREQ,
		SYNC_ID,
		res_29,
	};

	using dmamux_cxcr_t = Bit32<
		Field<dmamux_cxcr_e::DMAREQ_ID, 7>,
		Field<dmamux_cxcr_e::res_7, 1>,
		Field<dmamux_cxcr_e::SOIE, 1>,
		Field<dmamux_cxcr_e::EGE, 1>,
		Field<dmamux_cxcr_e::res_10, 6>,
		Field<dmamux_cxcr_e::SE, 1>,
		Field<dmamux_cxcr_e::SPOL, 2>,
		Field<dmamux_cxcr_e::NBREQ, 5>,
		Field<dmamux_cxcr_e::SYNC_ID, 5>,
		Field<dmamux_cxcr_e::res_29, 3>
	>;

	enum class dmamux_rgxcr_e
	{
		SIG_ID,
		res_3,
		OIE,
		res_9,
		GE,
		GPOL,
		GNBREQ,
		res_24,
	};

	using dmamux_rgxcr_t = Bit32<
		Field<dmamux_rgxcr_e::SIG_ID, 3>,
		Field<dmamux_rgxcr_e::res_3, 5>,
		Field<dmamux_rgxcr_e::OIE, 1>,
		Field<dmamux_rgxcr_e::res_9, 7>,
		Field<dmamux_rgxcr_e::GE, 1>,
		Field<dmamux_rgxcr_e::GPOL, 2>,
		Field<dmamux_rgxcr_e::GNBREQ, 5>,
		Field<dmamux_rgxcr_e::res_24, 8>
	>;

	static constexpr size_t num_channels = 16;
	static constexpr size_t num_requests = 8;
	struct dmamux_t
	{
		dmamux_cxcr_t DMAMUX_CxCR[num_channels];
		uint32_t reserved_40;
		uint32_t reserved_44;
		uint32_t reserved_48;
		uint32_t reserved_4C;
		uint32_t reserved_50;
		uint32_t reserved_54;
		uint32_t reserved_58;
		uint32_t reserved_5C;
		uint32_t reserved_60;
		uint32_t reserved_64;
		uint32_t reserved_68;
		uint32_t reserved_6C;
		uint32_t reserved_70;
		uint32_t reserved_74;
		uint32_t reserved_78;
		uint32_t reserved_7C;
		BitArray<uint32_t> DMAMUX_CSR;
		BitArray<uint32_t, 1, register_access_t::WRITE_ONLY> DMAMUX_CFR;
		uint32_t reserved_88;
		uint32_t reserved_8C;
		uint32_t reserved_90;
		uint32_t reserved_94;
		uint32_t reserved_98;
		uint32_t reserved_9C;
		uint32_t reserved_A0;
		uint32_t reserved_A4;
		uint32_t reserved_A8;
		uint32_t reserved_AC;
		uint32_t reserved_B0;
		uint32_t reserved_B4;
		uint32_t reserved_B8;
		uint32_t reserved_BC;
		uint32_t reserved_C0;
		uint32_t reserved_C4;
		uint32_t reserved_C8;
		uint32_t reserved_CC;
		uint32_t reserved_D0;
		uint32_t reserved_D4;
		uint32_t reserved_D8;
		uint32_t reserved_DC;
		uint32_t reserved_E0;
		uint32_t reserved_E4;
		uint32_t reserved_E8;
		uint32_t reserved_EC;
		uint32_t reserved_F0;
		uint32_t reserved_F4;
		uint32_t reserved_F8;
		uint32_t reserved_FC;
		dmamux_rgxcr_t DMAMUX_RGxCR[num_requests];
		uint32_t reserved_120;
		uint32_t reserved_124;
		uint32_t reserved_128;
		uint32_t reserved_12C;
		uint32_t reserved_130;
		uint32_t reserved_134;
		uint32_t reserved_138;
		uint32_t reserved_13C;
		BitArray<uint32_t> DMAMUX_RGSR;
		BitArray<uint32_t, 1, register_access_t::WRITE_ONLY> DMAMUX_RGCFR;
	};

	static constexpr uintptr_t _DMAMUX_1 = 0x40020800ULL;
	static constexpr uintptr_t _DMAMUX_2 = 0x58025800ULL;
	static volatile dmamux_t* const DMAMUX_1 = reinterpret_cast<volatile dmamux_t*>(_DMAMUX_1);
	static volatile dmamux_t* const DMAMUX_2 = reinterpret_cast<volatile dmamux_t*>(_DMAMUX_2);
}
