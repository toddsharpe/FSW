#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	/*
	 * CR1: control register 1
	 */
	enum class tim_adv_cr1_e
	{
		//Counter enable
		CEN,
		//Update disable
		UDIS,
		//Update request source
		URS,
		//One-pulse mode
		OPM,
		//Direction
		DIR,
		//Center-aligned mode selection
		CMS,
		//Auto-reload preload enable
		ARPE,
		//Clock division
		CKD,
		//UIF status bit remapping
		UIFREMAP,
	};

	using tim_adv_cr1_t = Bit32<
		Field<tim_adv_cr1_e::CEN, 1>,
		Field<tim_adv_cr1_e::UDIS, 1>,
		Field<tim_adv_cr1_e::URS, 1>,
		Field<tim_adv_cr1_e::OPM, 1>,
		Field<tim_adv_cr1_e::DIR, 1>,
		Field<tim_adv_cr1_e::CMS, 2>,
		Field<tim_adv_cr1_e::ARPE, 1>,
		Field<tim_adv_cr1_e::CKD, 2>,
		ReservedField<1>,
		Field<tim_adv_cr1_e::UIFREMAP, 1>,
		ReservedField<20>
	>;

	/*
	 * CR2: control register 2
	 */
	enum class tim_adv_cr2_e
	{
		//Capture/compare preloaded control
		CCPC,
		//Capture/compare control update selection
		CCUS,
		//Capture/compare DMA selection
		CCDS,
		//Master mode selection
		MMS,
		//TI1 selection
		TI1S,
		//Output Idle state 1
		OIS1,
		//Output Idle state 1
		OIS1N,
		//Output Idle state 2
		OIS2,
		//Output Idle state 2
		OIS2N,
		//Output Idle state 3
		OIS3,
		//Output Idle state 3
		OIS3N,
		//Output Idle state 4
		OIS4,
		//Output Idle state 5
		OIS5,
		//Output Idle state 6
		OIS6,
		//Master mode selection 2
		MMS2,
	};

	using tim_adv_cr2_t = Bit32<
		Field<tim_adv_cr2_e::CCPC, 1>,
		ReservedField<1>,
		Field<tim_adv_cr2_e::CCUS, 1>,
		Field<tim_adv_cr2_e::CCDS, 1>,
		Field<tim_adv_cr2_e::MMS, 3>,
		Field<tim_adv_cr2_e::TI1S, 1>,
		Field<tim_adv_cr2_e::OIS1, 1>,
		Field<tim_adv_cr2_e::OIS1N, 1>,
		Field<tim_adv_cr2_e::OIS2, 1>,
		Field<tim_adv_cr2_e::OIS2N, 1>,
		Field<tim_adv_cr2_e::OIS3, 1>,
		Field<tim_adv_cr2_e::OIS3N, 1>,
		Field<tim_adv_cr2_e::OIS4, 1>,
		ReservedField<1>,
		Field<tim_adv_cr2_e::OIS5, 1>,
		ReservedField<1>,
		Field<tim_adv_cr2_e::OIS6, 1>,
		ReservedField<1>,
		Field<tim_adv_cr2_e::MMS2, 4>,
		ReservedField<8>
	>;

	/*
	 * SMCR: slave mode control register
	 */
	enum class tim_adv_smcr_e
	{
		//Slave mode selection
		SMS,
		//Trigger selection
		TS,
		//Master/Slave mode
		MSM,
		//External trigger filter
		ETF,
		//External trigger prescaler
		ETPS,
		//External clock enable
		ECE,
		//External trigger polarity
		ETP,
		//Slave mode selection - bit 3
		SMS_3,
		//Trigger selection - bit 4:3
		TS_4_3,
	};

	using tim_adv_smcr_t = Bit32<
		Field<tim_adv_smcr_e::SMS, 3>,
		ReservedField<1>,
		Field<tim_adv_smcr_e::TS, 3>,
		Field<tim_adv_smcr_e::MSM, 1>,
		Field<tim_adv_smcr_e::ETF, 4>,
		Field<tim_adv_smcr_e::ETPS, 2>,
		Field<tim_adv_smcr_e::ECE, 1>,
		Field<tim_adv_smcr_e::ETP, 1>,
		Field<tim_adv_smcr_e::SMS_3, 1>,
		ReservedField<3>,
		Field<tim_adv_smcr_e::TS_4_3, 2>,
		ReservedField<10>
	>;

	/*
	 * DIER: DMA/Interrupt enable register
	 */
	enum class tim_adv_dier_e
	{
		//Update interrupt enable
		UIE,
		//Capture/Compare 1 interrupt enable
		CC1IE,
		//Capture/Compare 2 interrupt enable
		CC2IE,
		//Capture/Compare 3 interrupt enable
		CC3IE,
		//Capture/Compare 4 interrupt enable
		CC4IE,
		//COM interrupt enable
		COMIE,
		//Trigger interrupt enable
		TIE,
		//Break interrupt enable
		BIE,
		//Update DMA request enable
		UDE,
		//Capture/Compare 1 DMA request enable
		CC1DE,
		//Capture/Compare 2 DMA request enable
		CC2DE,
		//Capture/Compare 3 DMA request enable
		CC3DE,
		//Capture/Compare 4 DMA request enable
		CC4DE,
		//COM DMA request enable
		COMDE,
		//Trigger DMA request enable
		TDE,
	};

	using tim_adv_dier_t = Bit32<
		Field<tim_adv_dier_e::UIE, 1>,
		Field<tim_adv_dier_e::CC1IE, 1>,
		Field<tim_adv_dier_e::CC2IE, 1>,
		Field<tim_adv_dier_e::CC3IE, 1>,
		Field<tim_adv_dier_e::CC4IE, 1>,
		Field<tim_adv_dier_e::COMIE, 1>,
		Field<tim_adv_dier_e::TIE, 1>,
		Field<tim_adv_dier_e::BIE, 1>,
		Field<tim_adv_dier_e::UDE, 1>,
		Field<tim_adv_dier_e::CC1DE, 1>,
		Field<tim_adv_dier_e::CC2DE, 1>,
		Field<tim_adv_dier_e::CC3DE, 1>,
		Field<tim_adv_dier_e::CC4DE, 1>,
		Field<tim_adv_dier_e::COMDE, 1>,
		Field<tim_adv_dier_e::TDE, 1>,
		ReservedField<17>
	>;

	/*
	 * SR: status register
	 */
	enum class tim_adv_sr_e
	{
		//Update interrupt flag
		UIF,
		//Capture/compare 1 interrupt flag
		CC1IF,
		//Capture/Compare 2 interrupt flag
		CC2IF,
		//Capture/Compare 3 interrupt flag
		CC3IF,
		//Capture/Compare 4 interrupt flag
		CC4IF,
		//COM interrupt flag
		COMIF,
		//Trigger interrupt flag
		TIF,
		//Break interrupt flag
		BIF,
		//Break 2 interrupt flag
		B2IF,
		//Capture/Compare 1 overcapture flag
		CC1OF,
		//Capture/compare 2 overcapture flag
		CC2OF,
		//Capture/Compare 3 overcapture flag
		CC3OF,
		//Capture/Compare 4 overcapture flag
		CC4OF,
		//System Break interrupt flag
		SBIF,
		//Compare 5 interrupt flag
		CC5IF,
		//Compare 6 interrupt flag
		CC6IF,
	};

	using tim_adv_sr_t = Bit32<
		Field<tim_adv_sr_e::UIF, 1>,
		Field<tim_adv_sr_e::CC1IF, 1>,
		Field<tim_adv_sr_e::CC2IF, 1>,
		Field<tim_adv_sr_e::CC3IF, 1>,
		Field<tim_adv_sr_e::CC4IF, 1>,
		Field<tim_adv_sr_e::COMIF, 1>,
		Field<tim_adv_sr_e::TIF, 1>,
		Field<tim_adv_sr_e::BIF, 1>,
		Field<tim_adv_sr_e::B2IF, 1>,
		Field<tim_adv_sr_e::CC1OF, 1>,
		Field<tim_adv_sr_e::CC2OF, 1>,
		Field<tim_adv_sr_e::CC3OF, 1>,
		Field<tim_adv_sr_e::CC4OF, 1>,
		Field<tim_adv_sr_e::SBIF, 1>,
		ReservedField<2>,
		Field<tim_adv_sr_e::CC5IF, 1>,
		Field<tim_adv_sr_e::CC6IF, 1>,
		ReservedField<14>
	>;

	/*
	 * EGR: event generation register
	 */
	enum class tim_adv_egr_e
	{
		//Update generation
		UG,
		//Capture/compare 1 generation
		CC1G,
		//Capture/compare 2 generation
		CC2G,
		//Capture/compare 3 generation
		CC3G,
		//Capture/compare 4 generation
		CC4G,
		//Capture/Compare control update generation
		COMG,
		//Trigger generation
		TG,
		//Break generation
		BG,
		//Break 2 generation
		B2G,
	};

	using tim_adv_egr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<tim_adv_egr_e::UG, 1>,
		Field<tim_adv_egr_e::CC1G, 1>,
		Field<tim_adv_egr_e::CC2G, 1>,
		Field<tim_adv_egr_e::CC3G, 1>,
		Field<tim_adv_egr_e::CC4G, 1>,
		Field<tim_adv_egr_e::COMG, 1>,
		Field<tim_adv_egr_e::TG, 1>,
		Field<tim_adv_egr_e::BG, 1>,
		Field<tim_adv_egr_e::B2G, 1>,
		ReservedField<23>
	>;

	/*
	 * CCMR1_Output: capture/compare mode register 1 (output mode)
	 */
	enum class tim_adv_ccmr1_output_e
	{
		//Capture/Compare 1 selection
		CC1S,
		//Output Compare 1 fast enable
		OC1FE,
		//Output Compare 1 preload enable
		OC1PE,
		//Output Compare 1 mode
		OC1M,
		//Output Compare 1 clear enable
		OC1CE,
		//Capture/Compare 2 selection
		CC2S,
		//Output Compare 2 fast enable
		OC2FE,
		//Output Compare 2 preload enable
		OC2PE,
		//Output Compare 2 mode
		OC2M,
		//Output Compare 2 clear enable
		OC2CE,
		//Output Compare 1 mode - bit 3
		OC1M_3,
		//Output Compare 2 mode - bit 3
		OC2M_3,
	};

	using tim_adv_ccmr1_output_t = Bit32<
		Field<tim_adv_ccmr1_output_e::CC1S, 2>,
		Field<tim_adv_ccmr1_output_e::OC1FE, 1>,
		Field<tim_adv_ccmr1_output_e::OC1PE, 1>,
		Field<tim_adv_ccmr1_output_e::OC1M, 3>,
		Field<tim_adv_ccmr1_output_e::OC1CE, 1>,
		Field<tim_adv_ccmr1_output_e::CC2S, 2>,
		Field<tim_adv_ccmr1_output_e::OC2FE, 1>,
		Field<tim_adv_ccmr1_output_e::OC2PE, 1>,
		Field<tim_adv_ccmr1_output_e::OC2M, 3>,
		Field<tim_adv_ccmr1_output_e::OC2CE, 1>,
		Field<tim_adv_ccmr1_output_e::OC1M_3, 1>,
		ReservedField<7>,
		Field<tim_adv_ccmr1_output_e::OC2M_3, 1>,
		ReservedField<7>
	>;

	/*
	 * CCMR1_Input: capture/compare mode register 1 (input mode)
	 */
	enum class tim_adv_ccmr1_input_e
	{
		//Capture/Compare 1 selection
		CC1S,
		//Input capture 1 prescaler
		IC1PSC,
		//Input capture 1 filter
		IC1F,
		//Capture/Compare 2 selection
		CC2S,
		//Input capture 2 prescaler
		IC2PSC,
		//Input capture 2 filter
		IC2F,
	};

	using tim_adv_ccmr1_input_t = Bit32<
		Field<tim_adv_ccmr1_input_e::CC1S, 2>,
		Field<tim_adv_ccmr1_input_e::IC1PSC, 2>,
		Field<tim_adv_ccmr1_input_e::IC1F, 4>,
		Field<tim_adv_ccmr1_input_e::CC2S, 2>,
		Field<tim_adv_ccmr1_input_e::IC2PSC, 2>,
		Field<tim_adv_ccmr1_input_e::IC2F, 4>,
		ReservedField<16>
	>;

	/*
	 * CCMR2_Output: capture/compare mode register 2 (output mode)
	 */
	enum class tim_adv_ccmr2_output_e
	{
		//Capture/Compare 3 selection
		CC3S,
		//Output compare 3 fast enable
		OC3FE,
		//Output compare 3 preload enable
		OC3PE,
		//Output compare 3 mode
		OC3M,
		//Output compare 3 clear enable
		OC3CE,
		//Capture/Compare 4 selection
		CC4S,
		//Output compare 4 fast enable
		OC4FE,
		//Output compare 4 preload enable
		OC4PE,
		//Output compare 4 mode
		OC4M,
		//Output compare 4 clear enable
		OC4CE,
		//Output Compare 3 mode - bit 3
		OC3M_3,
		//Output Compare 4 mode - bit 3
		OC4M_4,
	};

	using tim_adv_ccmr2_output_t = Bit32<
		Field<tim_adv_ccmr2_output_e::CC3S, 2>,
		Field<tim_adv_ccmr2_output_e::OC3FE, 1>,
		Field<tim_adv_ccmr2_output_e::OC3PE, 1>,
		Field<tim_adv_ccmr2_output_e::OC3M, 3>,
		Field<tim_adv_ccmr2_output_e::OC3CE, 1>,
		Field<tim_adv_ccmr2_output_e::CC4S, 2>,
		Field<tim_adv_ccmr2_output_e::OC4FE, 1>,
		Field<tim_adv_ccmr2_output_e::OC4PE, 1>,
		Field<tim_adv_ccmr2_output_e::OC4M, 3>,
		Field<tim_adv_ccmr2_output_e::OC4CE, 1>,
		Field<tim_adv_ccmr2_output_e::OC3M_3, 1>,
		ReservedField<7>,
		Field<tim_adv_ccmr2_output_e::OC4M_4, 1>,
		ReservedField<7>
	>;

	/*
	 * CCMR2_Input: capture/compare mode register 2 (input mode)
	 */
	enum class tim_adv_ccmr2_input_e
	{
		//Capture/compare 3 selection
		CC3S,
		//Input capture 3 prescaler
		IC3PSC,
		//Input capture 3 filter
		IC3F,
		//Capture/Compare 4 selection
		CC4S,
		//Input capture 4 prescaler
		IC4PSC,
		//Input capture 4 filter
		IC4F,
	};

	using tim_adv_ccmr2_input_t = Bit32<
		Field<tim_adv_ccmr2_input_e::CC3S, 2>,
		Field<tim_adv_ccmr2_input_e::IC3PSC, 2>,
		Field<tim_adv_ccmr2_input_e::IC3F, 4>,
		Field<tim_adv_ccmr2_input_e::CC4S, 2>,
		Field<tim_adv_ccmr2_input_e::IC4PSC, 2>,
		Field<tim_adv_ccmr2_input_e::IC4F, 4>,
		ReservedField<16>
	>;

	/*
	 * CCER: capture/compare enable register
	 */
	enum class tim_adv_ccer_e
	{
		//Capture/Compare 1 output enable
		CC1E,
		//Capture/Compare 1 output Polarity
		CC1P,
		//Capture/Compare 1 complementary output enable
		CC1NE,
		//Capture/Compare 1 output Polarity
		CC1NP,
		//Capture/Compare 2 output enable
		CC2E,
		//Capture/Compare 2 output Polarity
		CC2P,
		//Capture/Compare 2 complementary output enable
		CC2NE,
		//Capture/Compare 2 output Polarity
		CC2NP,
		//Capture/Compare 3 output enable
		CC3E,
		//Capture/Compare 3 output Polarity
		CC3P,
		//Capture/Compare 3 complementary output enable
		CC3NE,
		//Capture/Compare 3 output Polarity
		CC3NP,
		//Capture/Compare 4 output enable
		CC4E,
		//Capture/Compare 3 output Polarity
		CC4P,
		//Capture/Compare 4 complementary output polarity
		CC4NP,
		//Capture/Compare 5 output enable
		CC5E,
		//Capture/Compare 5 output polarity
		CC5P,
		//Capture/Compare 6 output enable
		CC6E,
		//Capture/Compare 6 output polarity
		CC6P,
	};

	using tim_adv_ccer_t = Bit32<
		Field<tim_adv_ccer_e::CC1E, 1>,
		Field<tim_adv_ccer_e::CC1P, 1>,
		Field<tim_adv_ccer_e::CC1NE, 1>,
		Field<tim_adv_ccer_e::CC1NP, 1>,
		Field<tim_adv_ccer_e::CC2E, 1>,
		Field<tim_adv_ccer_e::CC2P, 1>,
		Field<tim_adv_ccer_e::CC2NE, 1>,
		Field<tim_adv_ccer_e::CC2NP, 1>,
		Field<tim_adv_ccer_e::CC3E, 1>,
		Field<tim_adv_ccer_e::CC3P, 1>,
		Field<tim_adv_ccer_e::CC3NE, 1>,
		Field<tim_adv_ccer_e::CC3NP, 1>,
		Field<tim_adv_ccer_e::CC4E, 1>,
		Field<tim_adv_ccer_e::CC4P, 1>,
		ReservedField<1>,
		Field<tim_adv_ccer_e::CC4NP, 1>,
		Field<tim_adv_ccer_e::CC5E, 1>,
		Field<tim_adv_ccer_e::CC5P, 1>,
		ReservedField<2>,
		Field<tim_adv_ccer_e::CC6E, 1>,
		Field<tim_adv_ccer_e::CC6P, 1>,
		ReservedField<10>
	>;

	/*
	 * CNT: counter
	 */
	enum class tim_adv_cnt_e
	{
		//counter value
		CNT,
		//UIF copy
		UIFCPY,
	};

	using tim_adv_cnt_t = Bit32<
		Field<tim_adv_cnt_e::CNT, 16>,
		ReservedField<15>,
		Field<tim_adv_cnt_e::UIFCPY, 1>
	>;

	/*
	 * PSC: prescaler
	 */
	enum class tim_adv_psc_e
	{
		//Prescaler value
		PSC,
	};

	using tim_adv_psc_t = Bit32<
		Field<tim_adv_psc_e::PSC, 16>,
		ReservedField<16>
	>;

	/*
	 * ARR: auto-reload register
	 */
	enum class tim_adv_arr_e
	{
		//Auto-reload value
		ARR,
	};

	using tim_adv_arr_t = Bit32<
		Field<tim_adv_arr_e::ARR, 16>,
		ReservedField<16>
	>;

	/*
	 * RCR: repetition counter register
	 */
	enum class tim_adv_rcr_e
	{
		//Repetition counter value
		REP,
	};

	using tim_adv_rcr_t = Bit32<
		Field<tim_adv_rcr_e::REP, 8>,
		ReservedField<24>
	>;

	/*
	 * CCR1: capture/compare register 1
	 */
	enum class tim_adv_ccr1_e
	{
		//Capture/Compare 1 value
		CCR1,
	};

	using tim_adv_ccr1_t = Bit32<
		Field<tim_adv_ccr1_e::CCR1, 16>,
		ReservedField<16>
	>;

	/*
	 * CCR2: capture/compare register 2
	 */
	enum class tim_adv_ccr2_e
	{
		//Capture/Compare 2 value
		CCR2,
	};

	using tim_adv_ccr2_t = Bit32<
		Field<tim_adv_ccr2_e::CCR2, 16>,
		ReservedField<16>
	>;

	/*
	 * CCR3: capture/compare register 3
	 */
	enum class tim_adv_ccr3_e
	{
		//Capture/Compare value
		CCR3,
	};

	using tim_adv_ccr3_t = Bit32<
		Field<tim_adv_ccr3_e::CCR3, 16>,
		ReservedField<16>
	>;

	/*
	 * CCR4: capture/compare register 4
	 */
	enum class tim_adv_ccr4_e
	{
		//Capture/Compare value
		CCR4,
	};

	using tim_adv_ccr4_t = Bit32<
		Field<tim_adv_ccr4_e::CCR4, 16>,
		ReservedField<16>
	>;

	/*
	 * BDTR: break and dead-time register
	 */
	enum class tim_adv_bdtr_e
	{
		//Dead-time generator setup
		DTG,
		//Lock configuration
		LOCK,
		//Off-state selection for Idle mode
		OSSI,
		//Off-state selection for Run mode
		OSSR,
		//Break enable
		BKE,
		//Break polarity
		BKP,
		//Automatic output enable
		AOE,
		//Main output enable
		MOE,
		//Break filter
		BKF,
		//Break 2 filter
		BK2F,
		//Break 2 enable
		BK2E,
		//Break 2 polarity
		BK2P,
	};

	using tim_adv_bdtr_t = Bit32<
		Field<tim_adv_bdtr_e::DTG, 8>,
		Field<tim_adv_bdtr_e::LOCK, 2>,
		Field<tim_adv_bdtr_e::OSSI, 1>,
		Field<tim_adv_bdtr_e::OSSR, 1>,
		Field<tim_adv_bdtr_e::BKE, 1>,
		Field<tim_adv_bdtr_e::BKP, 1>,
		Field<tim_adv_bdtr_e::AOE, 1>,
		Field<tim_adv_bdtr_e::MOE, 1>,
		Field<tim_adv_bdtr_e::BKF, 4>,
		Field<tim_adv_bdtr_e::BK2F, 4>,
		Field<tim_adv_bdtr_e::BK2E, 1>,
		Field<tim_adv_bdtr_e::BK2P, 1>,
		ReservedField<6>
	>;

	/*
	 * DCR: DMA control register
	 */
	enum class tim_adv_dcr_e
	{
		//DMA base address
		DBA,
		//DMA burst length
		DBL,
	};

	using tim_adv_dcr_t = Bit32<
		Field<tim_adv_dcr_e::DBA, 5>,
		ReservedField<3>,
		Field<tim_adv_dcr_e::DBL, 5>,
		ReservedField<19>
	>;

	/*
	 * DMAR: DMA address for full transfer
	 */
	enum class tim_adv_dmar_e
	{
		//DMA register for burst accesses
		DMAB,
	};

	using tim_adv_dmar_t = Bit32<
		Field<tim_adv_dmar_e::DMAB, 16>,
		ReservedField<16>
	>;

	/*
	 * CCMR3_Output: capture/compare mode register 3 (output mode)
	 */
	enum class tim_adv_ccmr3_output_e
	{
		//Output compare 5 fast enable
		OC5FE,
		//Output compare 5 preload enable
		OC5PE,
		//Output compare 5 mode
		OC5M,
		//Output compare 5 clear enable
		OC5CE,
		//Output compare 6 fast enable
		OC6FE,
		//Output compare 6 preload enable
		OC6PE,
		//Output compare 6 mode
		OC6M,
		//Output compare 6 clear enable
		OC6CE,
		//Output Compare 5 mode
		OC5M3,
		//Output Compare 6 mode
		OC6M3,
	};

	using tim_adv_ccmr3_output_t = Bit32<
		ReservedField<2>,
		Field<tim_adv_ccmr3_output_e::OC5FE, 1>,
		Field<tim_adv_ccmr3_output_e::OC5PE, 1>,
		Field<tim_adv_ccmr3_output_e::OC5M, 3>,
		Field<tim_adv_ccmr3_output_e::OC5CE, 1>,
		ReservedField<2>,
		Field<tim_adv_ccmr3_output_e::OC6FE, 1>,
		Field<tim_adv_ccmr3_output_e::OC6PE, 1>,
		Field<tim_adv_ccmr3_output_e::OC6M, 3>,
		Field<tim_adv_ccmr3_output_e::OC6CE, 1>,
		Field<tim_adv_ccmr3_output_e::OC5M3, 1>,
		ReservedField<7>,
		Field<tim_adv_ccmr3_output_e::OC6M3, 1>,
		ReservedField<7>
	>;

	/*
	 * CCR5: capture/compare register 5
	 */
	enum class tim_adv_ccr5_e
	{
		//Capture/Compare 5 value
		CCR5,
		//Group Channel 5 and Channel 1
		GC5C1,
		//Group Channel 5 and Channel 2
		GC5C2,
		//Group Channel 5 and Channel 3
		GC5C3,
	};

	using tim_adv_ccr5_t = Bit32<
		Field<tim_adv_ccr5_e::CCR5, 16>,
		ReservedField<13>,
		Field<tim_adv_ccr5_e::GC5C1, 1>,
		Field<tim_adv_ccr5_e::GC5C2, 1>,
		Field<tim_adv_ccr5_e::GC5C3, 1>
	>;

	/*
	 * CCR6: capture/compare register 6
	 */
	enum class tim_adv_ccr6_e
	{
		//Capture/Compare 6 value
		CCR6,
	};

	using tim_adv_ccr6_t = Bit32<
		Field<tim_adv_ccr6_e::CCR6, 16>,
		ReservedField<16>
	>;

	/*
	 * AF1: TIM1 alternate function option register 1
	 */
	enum class tim_adv_af1_e
	{
		//BRK BKIN input enable
		BKINE,
		//BRK COMP1 enable
		BKCMP1E,
		//BRK COMP2 enable
		BKCMP2E,
		//BRK dfsdm1_break[0] enable
		BKDF1BK0E,
		//BRK BKIN input polarity
		BKINP,
		//BRK COMP1 input polarity
		BKCMP1P,
		//BRK COMP2 input polarity
		BKCMP2P,
		//ETR source selection
		ETRSEL,
	};

	using tim_adv_af1_t = Bit32<
		Field<tim_adv_af1_e::BKINE, 1>,
		Field<tim_adv_af1_e::BKCMP1E, 1>,
		Field<tim_adv_af1_e::BKCMP2E, 1>,
		ReservedField<5>,
		Field<tim_adv_af1_e::BKDF1BK0E, 1>,
		Field<tim_adv_af1_e::BKINP, 1>,
		Field<tim_adv_af1_e::BKCMP1P, 1>,
		Field<tim_adv_af1_e::BKCMP2P, 1>,
		ReservedField<2>,
		Field<tim_adv_af1_e::ETRSEL, 4>,
		ReservedField<14>
	>;

	/*
	 * AF2: TIM1 Alternate function odfsdm1_breakster 2
	 */
	enum class tim_adv_af2_e
	{
		//BRK2 BKIN input enable
		BK2INE,
		//BRK2 COMP1 enable
		BK2CMP1E,
		//BRK2 COMP2 enable
		BK2CMP2E,
		//BRK2 dfsdm1_break[1] enable
		BK2DF1BK1E,
		//BRK2 BKIN2 input polarity
		BK2INP,
		//BRK2 COMP1 input polarit
		BK2CMP1P,
		//BRK2 COMP2 input polarity
		BK2CMP2P,
	};

	using tim_adv_af2_t = Bit32<
		Field<tim_adv_af2_e::BK2INE, 1>,
		Field<tim_adv_af2_e::BK2CMP1E, 1>,
		Field<tim_adv_af2_e::BK2CMP2E, 1>,
		ReservedField<5>,
		Field<tim_adv_af2_e::BK2DF1BK1E, 1>,
		Field<tim_adv_af2_e::BK2INP, 1>,
		Field<tim_adv_af2_e::BK2CMP1P, 1>,
		Field<tim_adv_af2_e::BK2CMP2P, 1>,
		ReservedField<20>
	>;

	/*
	 * TISEL: TIM1 timer input selection register
	 */
	enum class tim_adv_tisel_e
	{
		//selects TI1[0] to TI1[15] input
		TI1SEL,
		//selects TI2[0] to TI2[15] input
		TI2SEL,
		//selects TI3[0] to TI3[15] input
		TI3SEL,
		//selects TI4[0] to TI4[15] input
		TI4SEL,
	};

	using tim_adv_tisel_t = Bit32<
		Field<tim_adv_tisel_e::TI1SEL, 4>,
		ReservedField<4>,
		Field<tim_adv_tisel_e::TI2SEL, 4>,
		ReservedField<4>,
		Field<tim_adv_tisel_e::TI3SEL, 4>,
		ReservedField<4>,
		Field<tim_adv_tisel_e::TI4SEL, 4>,
		ReservedField<4>
	>;

	struct tim_adv_t
	{
		tim_adv_cr1_t CR1; //Offset: 0x0
		tim_adv_cr2_t CR2; //Offset: 0x4
		tim_adv_smcr_t SMCR; //Offset: 0x8
		tim_adv_dier_t DIER; //Offset: 0xC
		tim_adv_sr_t SR; //Offset: 0x10
		tim_adv_egr_t EGR; //Offset: 0x14
		uint32_t CCMR1; //Offset: 0x18, one word read as CCMR1_Output, CCMR1_Input
		uint32_t CCMR2; //Offset: 0x1C, one word read as CCMR2_Output, CCMR2_Input
		tim_adv_ccer_t CCER; //Offset: 0x20
		tim_adv_cnt_t CNT; //Offset: 0x24
		tim_adv_psc_t PSC; //Offset: 0x28
		tim_adv_arr_t ARR; //Offset: 0x2C
		tim_adv_rcr_t RCR; //Offset: 0x30
		tim_adv_ccr1_t CCR1; //Offset: 0x34
		tim_adv_ccr2_t CCR2; //Offset: 0x38
		tim_adv_ccr3_t CCR3; //Offset: 0x3C
		tim_adv_ccr4_t CCR4; //Offset: 0x40
		tim_adv_bdtr_t BDTR; //Offset: 0x44
		tim_adv_dcr_t DCR; //Offset: 0x48
		tim_adv_dmar_t DMAR; //Offset: 0x4C
		uint32_t reserved_50[1]; //Offset: 0x50
		tim_adv_ccmr3_output_t CCMR3_Output; //Offset: 0x54
		tim_adv_ccr5_t CCR5; //Offset: 0x58
		tim_adv_ccr6_t CCR6; //Offset: 0x5C
		tim_adv_af1_t AF1; //Offset: 0x60
		tim_adv_af2_t AF2; //Offset: 0x64
		tim_adv_tisel_t TISEL; //Offset: 0x68
	};

	static constexpr uintptr_t _TIM_1 = 0x40010000ULL;
	static constexpr uintptr_t _TIM_8 = 0x40010400ULL;
	static volatile tim_adv_t* const TIM_1 = reinterpret_cast<volatile tim_adv_t*>(_TIM_1);
	static volatile tim_adv_t* const TIM_8 = reinterpret_cast<volatile tim_adv_t*>(_TIM_8);
}
