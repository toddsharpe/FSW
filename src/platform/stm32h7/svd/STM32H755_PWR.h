#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class pwr_cr1_e
	{
		LPDS,
		PVDE,
		PLS,
		DBP,
		FLPS,
		SVOS,
		AVDEN,
		ALS,
	};

	using pwr_cr1_t = Bit32<
		Field<pwr_cr1_e::LPDS, 1>,
		ReservedField<3>,
		Field<pwr_cr1_e::PVDE, 1>,
		Field<pwr_cr1_e::PLS, 3>,
		Field<pwr_cr1_e::DBP, 1>,
		Field<pwr_cr1_e::FLPS, 1>,
		ReservedField<4>,
		Field<pwr_cr1_e::SVOS, 2>,
		Field<pwr_cr1_e::AVDEN, 1>,
		Field<pwr_cr1_e::ALS, 2>,
		ReservedField<13>
	>;

	enum class pwr_csr1_e
	{
		PVDO,
		ACTVOSRDY,
		ACTVOS,
		AVDO,
	};

	using pwr_csr1_t = Bit32<
		ReservedField<4>,
		Field<pwr_csr1_e::PVDO, 1>,
		ReservedField<8>,
		Field<pwr_csr1_e::ACTVOSRDY, 1>,
		Field<pwr_csr1_e::ACTVOS, 2>,
		Field<pwr_csr1_e::AVDO, 1>,
		ReservedField<15>
	>;

	enum class pwr_cr2_e
	{
		BREN,
		MONEN,
		BRRDY,
		VBATL,
		VBATH,
		TEMPL,
		TEMPH,
	};

	using pwr_cr2_t = Bit32<
		Field<pwr_cr2_e::BREN, 1>,
		ReservedField<3>,
		Field<pwr_cr2_e::MONEN, 1>,
		ReservedField<11>,
		Field<pwr_cr2_e::BRRDY, 1>,
		ReservedField<3>,
		Field<pwr_cr2_e::VBATL, 1>,
		Field<pwr_cr2_e::VBATH, 1>,
		Field<pwr_cr2_e::TEMPL, 1>,
		Field<pwr_cr2_e::TEMPH, 1>,
		ReservedField<8>
	>;

	enum class pwr_cr3_e
	{
		BYPASS,
		LDOEN,
		SDEN,
		SDEXTHP,
		SDLEVEL,
		VBE,
		VBRS,
		SDEXTRDY,
		USB33DEN,
		USBREGEN,
		USB33RDY,
	};

	using pwr_cr3_t = Bit32<
		Field<pwr_cr3_e::BYPASS, 1>,
		Field<pwr_cr3_e::LDOEN, 1>,
		Field<pwr_cr3_e::SDEN, 1>,
		Field<pwr_cr3_e::SDEXTHP, 1>,
		Field<pwr_cr3_e::SDLEVEL, 2>,
		ReservedField<2>,
		Field<pwr_cr3_e::VBE, 1>,
		Field<pwr_cr3_e::VBRS, 1>,
		ReservedField<6>,
		Field<pwr_cr3_e::SDEXTRDY, 1>,
		ReservedField<7>,
		Field<pwr_cr3_e::USB33DEN, 1>,
		Field<pwr_cr3_e::USBREGEN, 1>,
		Field<pwr_cr3_e::USB33RDY, 1>,
		ReservedField<5>
	>;

	enum class pwr_cpucr_e
	{
		PDDS_D1,
		PDDS_D2,
		PDDS_D3,
		HOLD2F,
		STOPF,
		SBF,
		SBF_D1,
		SBF_D2,
		CSSF,
		HOLD2,
		RUN_D3,
	};

	using pwr_cpucr_t = Bit32<
		Field<pwr_cpucr_e::PDDS_D1, 1>,
		Field<pwr_cpucr_e::PDDS_D2, 1>,
		Field<pwr_cpucr_e::PDDS_D3, 1>,
		ReservedField<1>,
		Field<pwr_cpucr_e::HOLD2F, 1>,
		Field<pwr_cpucr_e::STOPF, 1>,
		Field<pwr_cpucr_e::SBF, 1>,
		Field<pwr_cpucr_e::SBF_D1, 1>,
		Field<pwr_cpucr_e::SBF_D2, 1>,
		Field<pwr_cpucr_e::CSSF, 1>,
		Field<pwr_cpucr_e::HOLD2, 1>,
		Field<pwr_cpucr_e::RUN_D3, 1>,
		ReservedField<20>
	>;

	enum class pwr_cpu2cr_e
	{
		PDDS_D1,
		PDDS_D2,
		PDDS_D3,
		HOLD1F,
		STOPF,
		SBF,
		SBF_D1,
		SBF_D2,
		CSSF,
		HOLD1,
		RUN_D3,
	};

	using pwr_cpu2cr_t = Bit32<
		Field<pwr_cpu2cr_e::PDDS_D1, 1>,
		Field<pwr_cpu2cr_e::PDDS_D2, 1>,
		Field<pwr_cpu2cr_e::PDDS_D3, 1>,
		ReservedField<1>,
		Field<pwr_cpu2cr_e::HOLD1F, 1>,
		Field<pwr_cpu2cr_e::STOPF, 1>,
		Field<pwr_cpu2cr_e::SBF, 1>,
		Field<pwr_cpu2cr_e::SBF_D1, 1>,
		Field<pwr_cpu2cr_e::SBF_D2, 1>,
		Field<pwr_cpu2cr_e::CSSF, 1>,
		Field<pwr_cpu2cr_e::HOLD1, 1>,
		Field<pwr_cpu2cr_e::RUN_D3, 1>,
		ReservedField<20>
	>;

	enum class pwr_d3cr_e
	{
		VOSRDY,
		VOS,
	};

	using pwr_d3cr_t = Bit32<
		ReservedField<13>,
		Field<pwr_d3cr_e::VOSRDY, 1>,
		Field<pwr_d3cr_e::VOS, 2>,
		ReservedField<16>
	>;

	enum class pwr_wkupcr_e
	{
		WKUPC,
	};

	using pwr_wkupcr_t = Bit32<
		Field<pwr_wkupcr_e::WKUPC, 6>,
		ReservedField<26>
	>;

	enum class pwr_wkupfr_e
	{
		WKUPF1,
		WKUPF2,
		WKUPF3,
		WKUPF4,
		WKUPF5,
		WKUPF6,
	};

	using pwr_wkupfr_t = Bit32<
		Field<pwr_wkupfr_e::WKUPF1, 1>,
		Field<pwr_wkupfr_e::WKUPF2, 1>,
		Field<pwr_wkupfr_e::WKUPF3, 1>,
		Field<pwr_wkupfr_e::WKUPF4, 1>,
		Field<pwr_wkupfr_e::WKUPF5, 1>,
		Field<pwr_wkupfr_e::WKUPF6, 1>,
		ReservedField<26>
	>;

	enum class pwr_wkupepr_e
	{
		WKUPEN1,
		WKUPEN2,
		WKUPEN3,
		WKUPEN4,
		WKUPEN5,
		WKUPEN6,
		WKUPP1,
		WKUPP2,
		WKUPP3,
		WKUPP4,
		WKUPP5,
		WKUPP6,
		WKUPPUPD1,
		WKUPPUPD2,
		WKUPPUPD3,
		WKUPPUPD4,
		WKUPPUPD5,
		WKUPPUPD6,
	};

	using pwr_wkupepr_t = Bit32<
		Field<pwr_wkupepr_e::WKUPEN1, 1>,
		Field<pwr_wkupepr_e::WKUPEN2, 1>,
		Field<pwr_wkupepr_e::WKUPEN3, 1>,
		Field<pwr_wkupepr_e::WKUPEN4, 1>,
		Field<pwr_wkupepr_e::WKUPEN5, 1>,
		Field<pwr_wkupepr_e::WKUPEN6, 1>,
		ReservedField<2>,
		Field<pwr_wkupepr_e::WKUPP1, 1>,
		Field<pwr_wkupepr_e::WKUPP2, 1>,
		Field<pwr_wkupepr_e::WKUPP3, 1>,
		Field<pwr_wkupepr_e::WKUPP4, 1>,
		Field<pwr_wkupepr_e::WKUPP5, 1>,
		Field<pwr_wkupepr_e::WKUPP6, 1>,
		ReservedField<2>,
		Field<pwr_wkupepr_e::WKUPPUPD1, 2>,
		Field<pwr_wkupepr_e::WKUPPUPD2, 2>,
		Field<pwr_wkupepr_e::WKUPPUPD3, 2>,
		Field<pwr_wkupepr_e::WKUPPUPD4, 2>,
		Field<pwr_wkupepr_e::WKUPPUPD5, 2>,
		Field<pwr_wkupepr_e::WKUPPUPD6, 2>,
		ReservedField<4>
	>;

	struct pwr_t
	{
		pwr_cr1_t CR1;
		pwr_csr1_t CSR1;
		pwr_cr2_t CR2;
		pwr_cr3_t CR3;
		pwr_cpucr_t CPUCR;
		pwr_cpu2cr_t CPU2CR;
		pwr_d3cr_t D3CR;
		uint32_t reserved_1C[1];
		pwr_wkupcr_t WKUPCR;
		pwr_wkupfr_t WKUPFR;
		pwr_wkupepr_t WKUPEPR;
	};

	static constexpr uintptr_t _PWR = 0x58024800ULL;
	static volatile pwr_t* const PWR = reinterpret_cast<volatile pwr_t*>(_PWR);
}
