#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class tim_cr1_e
	{
		CEN,
		UDIS,
		URS,
		OPM,
		DIR,
		CMS,
		ARPE,
		CKD,
		UIFREMAP,
	};

	using tim_cr1_t = Bit32<
		Field<tim_cr1_e::CEN, 1>,
		Field<tim_cr1_e::UDIS, 1>,
		Field<tim_cr1_e::URS, 1>,
		Field<tim_cr1_e::OPM, 1>,
		Field<tim_cr1_e::DIR, 1>,
		Field<tim_cr1_e::CMS, 2>,
		Field<tim_cr1_e::ARPE, 1>,
		Field<tim_cr1_e::CKD, 2>,
		ReservedField<1>,
		Field<tim_cr1_e::UIFREMAP, 1>,
		ReservedField<20>
	>;

	enum class tim_cr2_e
	{
		CCDS,
		MMS,
		TI1S,
	};

	using tim_cr2_t = Bit32<
		ReservedField<3>,
		Field<tim_cr2_e::CCDS, 1>,
		Field<tim_cr2_e::MMS, 3>,
		Field<tim_cr2_e::TI1S, 1>,
		ReservedField<24>
	>;

	enum class tim_smcr_e
	{
		SMS,
		TS,
		MSM,
		ETF,
		ETPS,
		ECE,
		ETP,
		SMS_3,
		TS_4_3,
	};

	using tim_smcr_t = Bit32<
		Field<tim_smcr_e::SMS, 3>,
		ReservedField<1>,
		Field<tim_smcr_e::TS, 3>,
		Field<tim_smcr_e::MSM, 1>,
		Field<tim_smcr_e::ETF, 4>,
		Field<tim_smcr_e::ETPS, 2>,
		Field<tim_smcr_e::ECE, 1>,
		Field<tim_smcr_e::ETP, 1>,
		Field<tim_smcr_e::SMS_3, 1>,
		ReservedField<3>,
		Field<tim_smcr_e::TS_4_3, 2>,
		ReservedField<10>
	>;

	enum class tim_dier_e
	{
		UIE,
		CC1IE,
		CC2IE,
		CC3IE,
		CC4IE,
		TIE,
		UDE,
		CC1DE,
		CC2DE,
		CC3DE,
		CC4DE,
		TDE,
	};

	using tim_dier_t = Bit32<
		Field<tim_dier_e::UIE, 1>,
		Field<tim_dier_e::CC1IE, 1>,
		Field<tim_dier_e::CC2IE, 1>,
		Field<tim_dier_e::CC3IE, 1>,
		Field<tim_dier_e::CC4IE, 1>,
		ReservedField<1>,
		Field<tim_dier_e::TIE, 1>,
		ReservedField<1>,
		Field<tim_dier_e::UDE, 1>,
		Field<tim_dier_e::CC1DE, 1>,
		Field<tim_dier_e::CC2DE, 1>,
		Field<tim_dier_e::CC3DE, 1>,
		Field<tim_dier_e::CC4DE, 1>,
		ReservedField<1>,
		Field<tim_dier_e::TDE, 1>,
		ReservedField<17>
	>;

	enum class tim_sr_e
	{
		UIF,
		CC1IF,
		CC2IF,
		CC3IF,
		CC4IF,
		TIF,
		CC1OF,
		CC2OF,
		CC3OF,
		CC4OF,
	};

	using tim_sr_t = Bit32<
		Field<tim_sr_e::UIF, 1>,
		Field<tim_sr_e::CC1IF, 1>,
		Field<tim_sr_e::CC2IF, 1>,
		Field<tim_sr_e::CC3IF, 1>,
		Field<tim_sr_e::CC4IF, 1>,
		ReservedField<1>,
		Field<tim_sr_e::TIF, 1>,
		ReservedField<2>,
		Field<tim_sr_e::CC1OF, 1>,
		Field<tim_sr_e::CC2OF, 1>,
		Field<tim_sr_e::CC3OF, 1>,
		Field<tim_sr_e::CC4OF, 1>,
		ReservedField<19>
	>;

	enum class tim_egr_e
	{
		UG,
		CC1G,
		CC2G,
		CC3G,
		CC4G,
		TG,
	};

	using tim_egr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<tim_egr_e::UG, 1>,
		Field<tim_egr_e::CC1G, 1>,
		Field<tim_egr_e::CC2G, 1>,
		Field<tim_egr_e::CC3G, 1>,
		Field<tim_egr_e::CC4G, 1>,
		ReservedField<1>,
		Field<tim_egr_e::TG, 1>,
		ReservedField<25>
	>;

	enum class tim_ccmr1_output_e
	{
		CC1S,
		OC1FE,
		OC1PE,
		OC1M,
		OC1CE,
		CC2S,
		OC2FE,
		OC2PE,
		OC2M,
		OC2CE,
		OC1M_3,
		OC2M_3,
	};

	using tim_ccmr1_output_t = Bit32<
		Field<tim_ccmr1_output_e::CC1S, 2>,
		Field<tim_ccmr1_output_e::OC1FE, 1>,
		Field<tim_ccmr1_output_e::OC1PE, 1>,
		Field<tim_ccmr1_output_e::OC1M, 3>,
		Field<tim_ccmr1_output_e::OC1CE, 1>,
		Field<tim_ccmr1_output_e::CC2S, 2>,
		Field<tim_ccmr1_output_e::OC2FE, 1>,
		Field<tim_ccmr1_output_e::OC2PE, 1>,
		Field<tim_ccmr1_output_e::OC2M, 3>,
		Field<tim_ccmr1_output_e::OC2CE, 1>,
		Field<tim_ccmr1_output_e::OC1M_3, 1>,
		ReservedField<7>,
		Field<tim_ccmr1_output_e::OC2M_3, 1>,
		ReservedField<7>
	>;

	enum class tim_ccmr1_input_e
	{
		CC1S,
		ICPCS,
		IC1F,
		CC2S,
		IC2PCS,
		IC2F,
	};

	using tim_ccmr1_input_t = Bit32<
		Field<tim_ccmr1_input_e::CC1S, 2>,
		Field<tim_ccmr1_input_e::ICPCS, 2>,
		Field<tim_ccmr1_input_e::IC1F, 4>,
		Field<tim_ccmr1_input_e::CC2S, 2>,
		Field<tim_ccmr1_input_e::IC2PCS, 2>,
		Field<tim_ccmr1_input_e::IC2F, 4>,
		ReservedField<16>
	>;

	enum class tim_ccmr2_output_e
	{
		CC3S,
		OC3FE,
		OC3PE,
		OC3M,
		OC3CE,
		CC4S,
		OC4FE,
		OC4PE,
		OC4M,
		OC4CE,
		OC3M_3,
		OC4M_3,
	};

	using tim_ccmr2_output_t = Bit32<
		Field<tim_ccmr2_output_e::CC3S, 2>,
		Field<tim_ccmr2_output_e::OC3FE, 1>,
		Field<tim_ccmr2_output_e::OC3PE, 1>,
		Field<tim_ccmr2_output_e::OC3M, 3>,
		Field<tim_ccmr2_output_e::OC3CE, 1>,
		Field<tim_ccmr2_output_e::CC4S, 2>,
		Field<tim_ccmr2_output_e::OC4FE, 1>,
		Field<tim_ccmr2_output_e::OC4PE, 1>,
		Field<tim_ccmr2_output_e::OC4M, 3>,
		Field<tim_ccmr2_output_e::OC4CE, 1>,
		Field<tim_ccmr2_output_e::OC3M_3, 1>,
		ReservedField<7>,
		Field<tim_ccmr2_output_e::OC4M_3, 1>,
		ReservedField<7>
	>;

	enum class tim_ccmr2_input_e
	{
		CC3S,
		IC3PSC,
		IC3F,
		CC4S,
		IC4PSC,
		IC4F,
	};

	using tim_ccmr2_input_t = Bit32<
		Field<tim_ccmr2_input_e::CC3S, 2>,
		Field<tim_ccmr2_input_e::IC3PSC, 2>,
		Field<tim_ccmr2_input_e::IC3F, 4>,
		Field<tim_ccmr2_input_e::CC4S, 2>,
		Field<tim_ccmr2_input_e::IC4PSC, 2>,
		Field<tim_ccmr2_input_e::IC4F, 4>,
		ReservedField<16>
	>;

	enum class tim_ccer_e
	{
		CC1E,
		CC1P,
		CC1NP,
		CC2E,
		CC2P,
		CC2NP,
		CC3E,
		CC3P,
		CC3NP,
		CC4E,
		CC4P,
		CC4NP,
	};

	using tim_ccer_t = Bit32<
		Field<tim_ccer_e::CC1E, 1>,
		Field<tim_ccer_e::CC1P, 1>,
		ReservedField<1>,
		Field<tim_ccer_e::CC1NP, 1>,
		Field<tim_ccer_e::CC2E, 1>,
		Field<tim_ccer_e::CC2P, 1>,
		ReservedField<1>,
		Field<tim_ccer_e::CC2NP, 1>,
		Field<tim_ccer_e::CC3E, 1>,
		Field<tim_ccer_e::CC3P, 1>,
		ReservedField<1>,
		Field<tim_ccer_e::CC3NP, 1>,
		Field<tim_ccer_e::CC4E, 1>,
		Field<tim_ccer_e::CC4P, 1>,
		ReservedField<1>,
		Field<tim_ccer_e::CC4NP, 1>,
		ReservedField<16>
	>;

	enum class tim_cnt_e
	{
		CNT_L,
		CNT_H,
	};

	using tim_cnt_t = Bit32<
		Field<tim_cnt_e::CNT_L, 16>,
		Field<tim_cnt_e::CNT_H, 16>
	>;

	enum class tim_psc_e
	{
		PSC,
	};

	using tim_psc_t = Bit32<
		Field<tim_psc_e::PSC, 16>,
		ReservedField<16>
	>;

	enum class tim_arr_e
	{
		ARR_L,
		ARR_H,
	};

	using tim_arr_t = Bit32<
		Field<tim_arr_e::ARR_L, 16>,
		Field<tim_arr_e::ARR_H, 16>
	>;

	enum class tim_ccr1_e
	{
		CCR1_L,
		CCR1_H,
	};

	using tim_ccr1_t = Bit32<
		Field<tim_ccr1_e::CCR1_L, 16>,
		Field<tim_ccr1_e::CCR1_H, 16>
	>;

	enum class tim_ccr2_e
	{
		CCR2_L,
		CCR2_H,
	};

	using tim_ccr2_t = Bit32<
		Field<tim_ccr2_e::CCR2_L, 16>,
		Field<tim_ccr2_e::CCR2_H, 16>
	>;

	enum class tim_ccr3_e
	{
		CCR3_L,
		CCR3_H,
	};

	using tim_ccr3_t = Bit32<
		Field<tim_ccr3_e::CCR3_L, 16>,
		Field<tim_ccr3_e::CCR3_H, 16>
	>;

	enum class tim_ccr4_e
	{
		CCR4_L,
		CCR4_H,
	};

	using tim_ccr4_t = Bit32<
		Field<tim_ccr4_e::CCR4_L, 16>,
		Field<tim_ccr4_e::CCR4_H, 16>
	>;

	enum class tim_dcr_e
	{
		DBA,
		DBL,
	};

	using tim_dcr_t = Bit32<
		Field<tim_dcr_e::DBA, 5>,
		ReservedField<3>,
		Field<tim_dcr_e::DBL, 5>,
		ReservedField<19>
	>;

	enum class tim_dmar_e
	{
		DMAB,
	};

	using tim_dmar_t = Bit32<
		Field<tim_dmar_e::DMAB, 16>,
		ReservedField<16>
	>;

	enum class tim_af1_e
	{
		ETRSEL,
	};

	using tim_af1_t = Bit32<
		ReservedField<14>,
		Field<tim_af1_e::ETRSEL, 4>,
		ReservedField<14>
	>;

	enum class tim_tisel_e
	{
		TI1SEL,
		TI2SEL,
		TI3SEL,
		TI4SEL,
	};

	using tim_tisel_t = Bit32<
		Field<tim_tisel_e::TI1SEL, 4>,
		ReservedField<4>,
		Field<tim_tisel_e::TI2SEL, 4>,
		ReservedField<4>,
		Field<tim_tisel_e::TI3SEL, 4>,
		ReservedField<4>,
		Field<tim_tisel_e::TI4SEL, 4>,
		ReservedField<4>
	>;

	struct tim_t
	{
		tim_cr1_t CR1;
		tim_cr2_t CR2;
		tim_smcr_t SMCR;
		tim_dier_t DIER;
		tim_sr_t SR;
		tim_egr_t EGR;
		uint32_t CCMR1;
		uint32_t CCMR2;
		tim_ccer_t CCER;
		tim_cnt_t CNT;
		tim_psc_t PSC;
		tim_arr_t ARR;
		uint32_t reserved_30[1];
		tim_ccr1_t CCR1;
		tim_ccr2_t CCR2;
		tim_ccr3_t CCR3;
		tim_ccr4_t CCR4;
		uint32_t reserved_44[1];
		tim_dcr_t DCR;
		tim_dmar_t DMAR;
		uint32_t reserved_50[4];
		tim_af1_t AF1;
		uint32_t reserved_64[1];
		tim_tisel_t TISEL;
	};

	static constexpr uintptr_t _TIM_2 = 0x40000000ULL;
	static constexpr uintptr_t _TIM_3 = 0x40000400ULL;
	static constexpr uintptr_t _TIM_4 = 0x40000800ULL;
	static constexpr uintptr_t _TIM_5 = 0x40000C00ULL;
	static constexpr uintptr_t _TIM_12 = 0x40001800ULL;
	static constexpr uintptr_t _TIM_13 = 0x40001C00ULL;
	static constexpr uintptr_t _TIM_14 = 0x40002000ULL;
	static volatile tim_t* const TIM_2 = reinterpret_cast<volatile tim_t*>(_TIM_2);
	static volatile tim_t* const TIM_3 = reinterpret_cast<volatile tim_t*>(_TIM_3);
	static volatile tim_t* const TIM_4 = reinterpret_cast<volatile tim_t*>(_TIM_4);
	static volatile tim_t* const TIM_5 = reinterpret_cast<volatile tim_t*>(_TIM_5);
	static volatile tim_t* const TIM_12 = reinterpret_cast<volatile tim_t*>(_TIM_12);
	static volatile tim_t* const TIM_13 = reinterpret_cast<volatile tim_t*>(_TIM_13);
	static volatile tim_t* const TIM_14 = reinterpret_cast<volatile tim_t*>(_TIM_14);
}
