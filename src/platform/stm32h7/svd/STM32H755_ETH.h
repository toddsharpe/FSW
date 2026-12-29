#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class ethernet_maccr_e
	{
		RE,
		TE,
		PRELEN,
		DC,
		BL,
		res_7,
		DR,
		DCRS,
		DO,
		ECRSFD,
		LM,
		DM,
		FES,
		res_15,
		JE,
		JD,
		res_18,
		WD,
		ACS,
		CST,
		S2KP,
		GPSLCE,
		IPG,
		IPC,
		SARC,
		ARPEN,
	};

	using ethernet_maccr_t = Bit32<
		Field<ethernet_maccr_e::RE, 1>,
		Field<ethernet_maccr_e::TE, 1>,
		Field<ethernet_maccr_e::PRELEN, 2>,
		Field<ethernet_maccr_e::DC, 1>,
		Field<ethernet_maccr_e::BL, 2>,
		Field<ethernet_maccr_e::res_7, 1>,
		Field<ethernet_maccr_e::DR, 1>,
		Field<ethernet_maccr_e::DCRS, 1>,
		Field<ethernet_maccr_e::DO, 1>,
		Field<ethernet_maccr_e::ECRSFD, 1>,
		Field<ethernet_maccr_e::LM, 1>,
		Field<ethernet_maccr_e::DM, 1>,
		Field<ethernet_maccr_e::FES, 1>,
		Field<ethernet_maccr_e::res_15, 1>,
		Field<ethernet_maccr_e::JE, 1>,
		Field<ethernet_maccr_e::JD, 1>,
		Field<ethernet_maccr_e::res_18, 1>,
		Field<ethernet_maccr_e::WD, 1>,
		Field<ethernet_maccr_e::ACS, 1>,
		Field<ethernet_maccr_e::CST, 1>,
		Field<ethernet_maccr_e::S2KP, 1>,
		Field<ethernet_maccr_e::GPSLCE, 1>,
		Field<ethernet_maccr_e::IPG, 3>,
		Field<ethernet_maccr_e::IPC, 1>,
		Field<ethernet_maccr_e::SARC, 3>,
		Field<ethernet_maccr_e::ARPEN, 1>
	>;

	enum class ethernet_macecr_e
	{
		GPSL,
		res_14,
		DCRCC,
		SPEN,
		USP,
		res_19,
		EIPGEN,
		EIPG,
		res_30,
	};

	using ethernet_macecr_t = Bit32<
		Field<ethernet_macecr_e::GPSL, 14>,
		Field<ethernet_macecr_e::res_14, 2>,
		Field<ethernet_macecr_e::DCRCC, 1>,
		Field<ethernet_macecr_e::SPEN, 1>,
		Field<ethernet_macecr_e::USP, 1>,
		Field<ethernet_macecr_e::res_19, 5>,
		Field<ethernet_macecr_e::EIPGEN, 1>,
		Field<ethernet_macecr_e::EIPG, 5>,
		Field<ethernet_macecr_e::res_30, 2>
	>;

	enum class ethernet_macpfr_e
	{
		PR,
		HUC,
		HMC,
		DAIF,
		PM,
		DBF,
		PCF,
		SAIF,
		SAF,
		HPF,
		res_11,
		VTFE,
		res_17,
		IPFE,
		DNTU,
		res_22,
		RA,
	};

	using ethernet_macpfr_t = Bit32<
		Field<ethernet_macpfr_e::PR, 1>,
		Field<ethernet_macpfr_e::HUC, 1>,
		Field<ethernet_macpfr_e::HMC, 1>,
		Field<ethernet_macpfr_e::DAIF, 1>,
		Field<ethernet_macpfr_e::PM, 1>,
		Field<ethernet_macpfr_e::DBF, 1>,
		Field<ethernet_macpfr_e::PCF, 2>,
		Field<ethernet_macpfr_e::SAIF, 1>,
		Field<ethernet_macpfr_e::SAF, 1>,
		Field<ethernet_macpfr_e::HPF, 1>,
		Field<ethernet_macpfr_e::res_11, 5>,
		Field<ethernet_macpfr_e::VTFE, 1>,
		Field<ethernet_macpfr_e::res_17, 3>,
		Field<ethernet_macpfr_e::IPFE, 1>,
		Field<ethernet_macpfr_e::DNTU, 1>,
		Field<ethernet_macpfr_e::res_22, 9>,
		Field<ethernet_macpfr_e::RA, 1>
	>;

	enum class ethernet_macwtr_e
	{
		WTO,
		res_4,
		PWE,
		res_9,
	};

	using ethernet_macwtr_t = Bit32<
		Field<ethernet_macwtr_e::WTO, 4>,
		Field<ethernet_macwtr_e::res_4, 4>,
		Field<ethernet_macwtr_e::PWE, 1>,
		Field<ethernet_macwtr_e::res_9, 23>
	>;

	enum class ethernet_macht0r_e
	{
		HT31T0,
	};

	using ethernet_macht0r_t = Bit32<
		Field<ethernet_macht0r_e::HT31T0, 32>
	>;

	enum class ethernet_macht1r_e
	{
		HT63T32,
	};

	using ethernet_macht1r_t = Bit32<
		Field<ethernet_macht1r_e::HT63T32, 32>
	>;

	enum class ethernet_macvtr_e
	{
		VL,
		ETV,
		VTIM,
		ESVL,
		ERSVLM,
		DOVLTC,
		EVLS,
		res_23,
		EVLRXS,
		VTHM,
		EDVLP,
		ERIVLT,
		EIVLS,
		res_30,
		EIVLRXS,
	};

	using ethernet_macvtr_t = Bit32<
		Field<ethernet_macvtr_e::VL, 16>,
		Field<ethernet_macvtr_e::ETV, 1>,
		Field<ethernet_macvtr_e::VTIM, 1>,
		Field<ethernet_macvtr_e::ESVL, 1>,
		Field<ethernet_macvtr_e::ERSVLM, 1>,
		Field<ethernet_macvtr_e::DOVLTC, 1>,
		Field<ethernet_macvtr_e::EVLS, 2>,
		Field<ethernet_macvtr_e::res_23, 1>,
		Field<ethernet_macvtr_e::EVLRXS, 1>,
		Field<ethernet_macvtr_e::VTHM, 1>,
		Field<ethernet_macvtr_e::EDVLP, 1>,
		Field<ethernet_macvtr_e::ERIVLT, 1>,
		Field<ethernet_macvtr_e::EIVLS, 2>,
		Field<ethernet_macvtr_e::res_30, 1>,
		Field<ethernet_macvtr_e::EIVLRXS, 1>
	>;

	enum class ethernet_macvhtr_e
	{
		VLHT,
		res_16,
	};

	using ethernet_macvhtr_t = Bit32<
		Field<ethernet_macvhtr_e::VLHT, 16>,
		Field<ethernet_macvhtr_e::res_16, 16>
	>;

	enum class ethernet_macvir_e
	{
		VLT,
		VLC,
		VLP,
		CSVL,
		VLTI,
		res_21,
	};

	using ethernet_macvir_t = Bit32<
		Field<ethernet_macvir_e::VLT, 16>,
		Field<ethernet_macvir_e::VLC, 2>,
		Field<ethernet_macvir_e::VLP, 1>,
		Field<ethernet_macvir_e::CSVL, 1>,
		Field<ethernet_macvir_e::VLTI, 1>,
		Field<ethernet_macvir_e::res_21, 11>
	>;

	enum class ethernet_macivir_e
	{
		VLT,
		VLC,
		VLP,
		CSVL,
		VLTI,
		res_21,
	};

	using ethernet_macivir_t = Bit32<
		Field<ethernet_macivir_e::VLT, 16>,
		Field<ethernet_macivir_e::VLC, 2>,
		Field<ethernet_macivir_e::VLP, 1>,
		Field<ethernet_macivir_e::CSVL, 1>,
		Field<ethernet_macivir_e::VLTI, 1>,
		Field<ethernet_macivir_e::res_21, 11>
	>;

	enum class ethernet_macqtxfcr_e
	{
		FCB_BPA,
		TFE,
		res_2,
		PLT,
		DZPQ,
		res_8,
		PT,
	};

	using ethernet_macqtxfcr_t = Bit32<
		Field<ethernet_macqtxfcr_e::FCB_BPA, 1>,
		Field<ethernet_macqtxfcr_e::TFE, 1>,
		Field<ethernet_macqtxfcr_e::res_2, 2>,
		Field<ethernet_macqtxfcr_e::PLT, 3>,
		Field<ethernet_macqtxfcr_e::DZPQ, 1>,
		Field<ethernet_macqtxfcr_e::res_8, 8>,
		Field<ethernet_macqtxfcr_e::PT, 16>
	>;

	enum class ethernet_macrxfcr_e
	{
		RFE,
		UP,
		res_2,
	};

	using ethernet_macrxfcr_t = Bit32<
		Field<ethernet_macrxfcr_e::RFE, 1>,
		Field<ethernet_macrxfcr_e::UP, 1>,
		Field<ethernet_macrxfcr_e::res_2, 30>
	>;

	enum class ethernet_macisr_e
	{
		res_0,
		PHYIS,
		PMTIS,
		LPIIS,
		res_6,
		MMCIS,
		MMCRXIS,
		MMCTXIS,
		res_11,
		TSIS,
		TXSTSIS,
		RXSTSIS,
		res_15,
	};

	using ethernet_macisr_t = Bit32<
		Field<ethernet_macisr_e::res_0, 3>,
		Field<ethernet_macisr_e::PHYIS, 1>,
		Field<ethernet_macisr_e::PMTIS, 1>,
		Field<ethernet_macisr_e::LPIIS, 1>,
		Field<ethernet_macisr_e::res_6, 2>,
		Field<ethernet_macisr_e::MMCIS, 1>,
		Field<ethernet_macisr_e::MMCRXIS, 1>,
		Field<ethernet_macisr_e::MMCTXIS, 1>,
		Field<ethernet_macisr_e::res_11, 1>,
		Field<ethernet_macisr_e::TSIS, 1>,
		Field<ethernet_macisr_e::TXSTSIS, 1>,
		Field<ethernet_macisr_e::RXSTSIS, 1>,
		Field<ethernet_macisr_e::res_15, 17>
	>;

	enum class ethernet_macier_e
	{
		res_0,
		PHYIE,
		PMTIE,
		LPIIE,
		res_6,
		TSIE,
		TXSTSIE,
		RXSTSIE,
		res_15,
	};

	using ethernet_macier_t = Bit32<
		Field<ethernet_macier_e::res_0, 3>,
		Field<ethernet_macier_e::PHYIE, 1>,
		Field<ethernet_macier_e::PMTIE, 1>,
		Field<ethernet_macier_e::LPIIE, 1>,
		Field<ethernet_macier_e::res_6, 6>,
		Field<ethernet_macier_e::TSIE, 1>,
		Field<ethernet_macier_e::TXSTSIE, 1>,
		Field<ethernet_macier_e::RXSTSIE, 1>,
		Field<ethernet_macier_e::res_15, 17>
	>;

	enum class ethernet_macrxtxsr_e
	{
		TJT,
		NCARR,
		LCARR,
		EXDEF,
		LCOL,
		EXCOL,
		res_6,
		RWT,
		res_9,
	};

	using ethernet_macrxtxsr_t = Bit32<
		Field<ethernet_macrxtxsr_e::TJT, 1>,
		Field<ethernet_macrxtxsr_e::NCARR, 1>,
		Field<ethernet_macrxtxsr_e::LCARR, 1>,
		Field<ethernet_macrxtxsr_e::EXDEF, 1>,
		Field<ethernet_macrxtxsr_e::LCOL, 1>,
		Field<ethernet_macrxtxsr_e::EXCOL, 1>,
		Field<ethernet_macrxtxsr_e::res_6, 2>,
		Field<ethernet_macrxtxsr_e::RWT, 1>,
		Field<ethernet_macrxtxsr_e::res_9, 23>
	>;

	enum class ethernet_macpcsr_e
	{
		PWRDWN,
		MGKPKTEN,
		RWKPKTEN,
		res_3,
		MGKPRCVD,
		RWKPRCVD,
		res_7,
		GLBLUCAST,
		RWKPFE,
		res_11,
		RWKPTR,
		res_29,
		RWKFILTRST,
	};

	using ethernet_macpcsr_t = Bit32<
		Field<ethernet_macpcsr_e::PWRDWN, 1>,
		Field<ethernet_macpcsr_e::MGKPKTEN, 1>,
		Field<ethernet_macpcsr_e::RWKPKTEN, 1>,
		Field<ethernet_macpcsr_e::res_3, 2>,
		Field<ethernet_macpcsr_e::MGKPRCVD, 1>,
		Field<ethernet_macpcsr_e::RWKPRCVD, 1>,
		Field<ethernet_macpcsr_e::res_7, 2>,
		Field<ethernet_macpcsr_e::GLBLUCAST, 1>,
		Field<ethernet_macpcsr_e::RWKPFE, 1>,
		Field<ethernet_macpcsr_e::res_11, 13>,
		Field<ethernet_macpcsr_e::RWKPTR, 5>,
		Field<ethernet_macpcsr_e::res_29, 2>,
		Field<ethernet_macpcsr_e::RWKFILTRST, 1>
	>;

	enum class ethernet_macrwkpfr_e
	{
		MACRWKPFR,
	};

	using ethernet_macrwkpfr_t = Bit32<
		Field<ethernet_macrwkpfr_e::MACRWKPFR, 32>
	>;

	enum class ethernet_maclcsr_e
	{
		TLPIEN,
		TLPIEX,
		RLPIEN,
		RLPIEX,
		res_4,
		TLPIST,
		RLPIST,
		res_10,
		LPIEN,
		PLS,
		PLSEN,
		LPITXA,
		LPITE,
		LPITCSE,
		res_22,
	};

	using ethernet_maclcsr_t = Bit32<
		Field<ethernet_maclcsr_e::TLPIEN, 1>,
		Field<ethernet_maclcsr_e::TLPIEX, 1>,
		Field<ethernet_maclcsr_e::RLPIEN, 1>,
		Field<ethernet_maclcsr_e::RLPIEX, 1>,
		Field<ethernet_maclcsr_e::res_4, 4>,
		Field<ethernet_maclcsr_e::TLPIST, 1>,
		Field<ethernet_maclcsr_e::RLPIST, 1>,
		Field<ethernet_maclcsr_e::res_10, 6>,
		Field<ethernet_maclcsr_e::LPIEN, 1>,
		Field<ethernet_maclcsr_e::PLS, 1>,
		Field<ethernet_maclcsr_e::PLSEN, 1>,
		Field<ethernet_maclcsr_e::LPITXA, 1>,
		Field<ethernet_maclcsr_e::LPITE, 1>,
		Field<ethernet_maclcsr_e::LPITCSE, 1>,
		Field<ethernet_maclcsr_e::res_22, 10>
	>;

	enum class ethernet_macltcr_e
	{
		TWT,
		LST,
		res_26,
	};

	using ethernet_macltcr_t = Bit32<
		Field<ethernet_macltcr_e::TWT, 16>,
		Field<ethernet_macltcr_e::LST, 10>,
		Field<ethernet_macltcr_e::res_26, 6>
	>;

	enum class ethernet_macletr_e
	{
		LPIET,
		res_17,
	};

	using ethernet_macletr_t = Bit32<
		Field<ethernet_macletr_e::LPIET, 17>,
		Field<ethernet_macletr_e::res_17, 15>
	>;

	enum class ethernet_mac1ustcr_e
	{
		TIC_1US_CNTR,
		res_12,
	};

	using ethernet_mac1ustcr_t = Bit32<
		Field<ethernet_mac1ustcr_e::TIC_1US_CNTR, 12>,
		Field<ethernet_mac1ustcr_e::res_12, 20>
	>;

	enum class ethernet_macvr_e
	{
		SNPSVER,
		USERVER,
		res_16,
	};

	using ethernet_macvr_t = Bit32<
		Field<ethernet_macvr_e::SNPSVER, 8>,
		Field<ethernet_macvr_e::USERVER, 8>,
		Field<ethernet_macvr_e::res_16, 16>
	>;

	enum class ethernet_macdr_e
	{
		RPESTS,
		RFCFCSTS,
		res_3,
		TPESTS,
		TFCSTS,
		res_19,
	};

	using ethernet_macdr_t = Bit32<
		Field<ethernet_macdr_e::RPESTS, 1>,
		Field<ethernet_macdr_e::RFCFCSTS, 2>,
		Field<ethernet_macdr_e::res_3, 13>,
		Field<ethernet_macdr_e::TPESTS, 1>,
		Field<ethernet_macdr_e::TFCSTS, 2>,
		Field<ethernet_macdr_e::res_19, 13>
	>;

	enum class ethernet_machwf1r_e
	{
		RXFIFOSIZE,
		res_5,
		TXFIFOSIZE,
		OSTEN,
		PTOEN,
		ADVTHWORD,
		ADDR64,
		DCBEN,
		SPHEN,
		TSOEN,
		DBGMEMA,
		AVSEL,
		res_21,
		HASHTBLSZ,
		res_26,
		L3L4FNUM,
		res_31,
	};

	using ethernet_machwf1r_t = Bit32<
		Field<ethernet_machwf1r_e::RXFIFOSIZE, 5>,
		Field<ethernet_machwf1r_e::res_5, 1>,
		Field<ethernet_machwf1r_e::TXFIFOSIZE, 5>,
		Field<ethernet_machwf1r_e::OSTEN, 1>,
		Field<ethernet_machwf1r_e::PTOEN, 1>,
		Field<ethernet_machwf1r_e::ADVTHWORD, 1>,
		Field<ethernet_machwf1r_e::ADDR64, 2>,
		Field<ethernet_machwf1r_e::DCBEN, 1>,
		Field<ethernet_machwf1r_e::SPHEN, 1>,
		Field<ethernet_machwf1r_e::TSOEN, 1>,
		Field<ethernet_machwf1r_e::DBGMEMA, 1>,
		Field<ethernet_machwf1r_e::AVSEL, 1>,
		Field<ethernet_machwf1r_e::res_21, 3>,
		Field<ethernet_machwf1r_e::HASHTBLSZ, 2>,
		Field<ethernet_machwf1r_e::res_26, 1>,
		Field<ethernet_machwf1r_e::L3L4FNUM, 4>,
		Field<ethernet_machwf1r_e::res_31, 1>
	>;

	enum class ethernet_machwf2r_e
	{
		RXQCNT,
		res_4,
		TXQCNT,
		res_10,
		RXCHCNT,
		res_16,
		TXCHCNT,
		res_22,
		PPSOUTNUM,
		res_27,
		AUXSNAPNUM,
		res_31,
	};

	using ethernet_machwf2r_t = Bit32<
		Field<ethernet_machwf2r_e::RXQCNT, 4>,
		Field<ethernet_machwf2r_e::res_4, 2>,
		Field<ethernet_machwf2r_e::TXQCNT, 4>,
		Field<ethernet_machwf2r_e::res_10, 2>,
		Field<ethernet_machwf2r_e::RXCHCNT, 4>,
		Field<ethernet_machwf2r_e::res_16, 2>,
		Field<ethernet_machwf2r_e::TXCHCNT, 4>,
		Field<ethernet_machwf2r_e::res_22, 2>,
		Field<ethernet_machwf2r_e::PPSOUTNUM, 3>,
		Field<ethernet_machwf2r_e::res_27, 1>,
		Field<ethernet_machwf2r_e::AUXSNAPNUM, 3>,
		Field<ethernet_machwf2r_e::res_31, 1>
	>;

	enum class ethernet_macmdioar_e
	{
		MB,
		C45E,
		GOC,
		SKAP,
		res_5,
		CR,
		NTC,
		res_15,
		RDA,
		PA,
		BTB,
		PSE,
		res_28,
	};

	using ethernet_macmdioar_t = Bit32<
		Field<ethernet_macmdioar_e::MB, 1>,
		Field<ethernet_macmdioar_e::C45E, 1>,
		Field<ethernet_macmdioar_e::GOC, 2>,
		Field<ethernet_macmdioar_e::SKAP, 1>,
		Field<ethernet_macmdioar_e::res_5, 3>,
		Field<ethernet_macmdioar_e::CR, 4>,
		Field<ethernet_macmdioar_e::NTC, 3>,
		Field<ethernet_macmdioar_e::res_15, 1>,
		Field<ethernet_macmdioar_e::RDA, 5>,
		Field<ethernet_macmdioar_e::PA, 5>,
		Field<ethernet_macmdioar_e::BTB, 1>,
		Field<ethernet_macmdioar_e::PSE, 1>,
		Field<ethernet_macmdioar_e::res_28, 4>
	>;

	enum class ethernet_macmdiodr_e
	{
		MD,
		RA,
	};

	using ethernet_macmdiodr_t = Bit32<
		Field<ethernet_macmdiodr_e::MD, 16>,
		Field<ethernet_macmdiodr_e::RA, 16>
	>;

	enum class ethernet_maca0hr_e
	{
		ADDRHI,
		res_16,
		AE,
	};

	using ethernet_maca0hr_t = Bit32<
		Field<ethernet_maca0hr_e::ADDRHI, 16>,
		Field<ethernet_maca0hr_e::res_16, 15>,
		Field<ethernet_maca0hr_e::AE, 1>
	>;

	enum class ethernet_maca0lr_e
	{
		ADDRLO,
	};

	using ethernet_maca0lr_t = Bit32<
		Field<ethernet_maca0lr_e::ADDRLO, 32>
	>;

	enum class ethernet_maca1hr_e
	{
		ADDRHI,
		res_16,
		MBC,
		SA,
		AE,
	};

	using ethernet_maca1hr_t = Bit32<
		Field<ethernet_maca1hr_e::ADDRHI, 16>,
		Field<ethernet_maca1hr_e::res_16, 8>,
		Field<ethernet_maca1hr_e::MBC, 6>,
		Field<ethernet_maca1hr_e::SA, 1>,
		Field<ethernet_maca1hr_e::AE, 1>
	>;

	enum class ethernet_maca1lr_e
	{
		ADDRLO,
	};

	using ethernet_maca1lr_t = Bit32<
		Field<ethernet_maca1lr_e::ADDRLO, 32>
	>;

	enum class ethernet_maca2hr_e
	{
		ADDRHI,
		res_16,
		MBC,
		SA,
		AE,
	};

	using ethernet_maca2hr_t = Bit32<
		Field<ethernet_maca2hr_e::ADDRHI, 16>,
		Field<ethernet_maca2hr_e::res_16, 8>,
		Field<ethernet_maca2hr_e::MBC, 6>,
		Field<ethernet_maca2hr_e::SA, 1>,
		Field<ethernet_maca2hr_e::AE, 1>
	>;

	enum class ethernet_maca2lr_e
	{
		ADDRLO,
	};

	using ethernet_maca2lr_t = Bit32<
		Field<ethernet_maca2lr_e::ADDRLO, 32>
	>;

	enum class ethernet_maca3hr_e
	{
		ADDRHI,
		res_16,
		MBC,
		SA,
		AE,
	};

	using ethernet_maca3hr_t = Bit32<
		Field<ethernet_maca3hr_e::ADDRHI, 16>,
		Field<ethernet_maca3hr_e::res_16, 8>,
		Field<ethernet_maca3hr_e::MBC, 6>,
		Field<ethernet_maca3hr_e::SA, 1>,
		Field<ethernet_maca3hr_e::AE, 1>
	>;

	enum class ethernet_maca3lr_e
	{
		ADDRLO,
	};

	using ethernet_maca3lr_t = Bit32<
		Field<ethernet_maca3lr_e::ADDRLO, 32>
	>;

	enum class ethernet_mmc_control_e
	{
		CNTRST,
		CNTSTOPRO,
		RSTONRD,
		CNTFREEZ,
		CNTPRST,
		CNTPRSTLVL,
		res_6,
		UCDBC,
		res_9,
	};

	using ethernet_mmc_control_t = Bit32<
		Field<ethernet_mmc_control_e::CNTRST, 1>,
		Field<ethernet_mmc_control_e::CNTSTOPRO, 1>,
		Field<ethernet_mmc_control_e::RSTONRD, 1>,
		Field<ethernet_mmc_control_e::CNTFREEZ, 1>,
		Field<ethernet_mmc_control_e::CNTPRST, 1>,
		Field<ethernet_mmc_control_e::CNTPRSTLVL, 1>,
		Field<ethernet_mmc_control_e::res_6, 2>,
		Field<ethernet_mmc_control_e::UCDBC, 1>,
		Field<ethernet_mmc_control_e::res_9, 23>
	>;

	enum class ethernet_mmc_rx_interrupt_e
	{
		res_0,
		RXCRCERPIS,
		RXALGNERPIS,
		res_7,
		RXUCGPIS,
		res_18,
		RXLPIUSCIS,
		RXLPITRCIS,
		res_28,
	};

	using ethernet_mmc_rx_interrupt_t = Bit32<
		Field<ethernet_mmc_rx_interrupt_e::res_0, 5>,
		Field<ethernet_mmc_rx_interrupt_e::RXCRCERPIS, 1>,
		Field<ethernet_mmc_rx_interrupt_e::RXALGNERPIS, 1>,
		Field<ethernet_mmc_rx_interrupt_e::res_7, 10>,
		Field<ethernet_mmc_rx_interrupt_e::RXUCGPIS, 1>,
		Field<ethernet_mmc_rx_interrupt_e::res_18, 8>,
		Field<ethernet_mmc_rx_interrupt_e::RXLPIUSCIS, 1>,
		Field<ethernet_mmc_rx_interrupt_e::RXLPITRCIS, 1>,
		Field<ethernet_mmc_rx_interrupt_e::res_28, 4>
	>;

	enum class ethernet_mmc_tx_interrupt_e
	{
		res_0,
		TXSCOLGPIS,
		TXMCOLGPIS,
		res_16,
		TXGPKTIS,
		res_22,
		TXLPIUSCIS,
		TXLPITRCIS,
		res_28,
	};

	using ethernet_mmc_tx_interrupt_t = Bit32<
		Field<ethernet_mmc_tx_interrupt_e::res_0, 14>,
		Field<ethernet_mmc_tx_interrupt_e::TXSCOLGPIS, 1>,
		Field<ethernet_mmc_tx_interrupt_e::TXMCOLGPIS, 1>,
		Field<ethernet_mmc_tx_interrupt_e::res_16, 5>,
		Field<ethernet_mmc_tx_interrupt_e::TXGPKTIS, 1>,
		Field<ethernet_mmc_tx_interrupt_e::res_22, 4>,
		Field<ethernet_mmc_tx_interrupt_e::TXLPIUSCIS, 1>,
		Field<ethernet_mmc_tx_interrupt_e::TXLPITRCIS, 1>,
		Field<ethernet_mmc_tx_interrupt_e::res_28, 4>
	>;

	enum class ethernet_mmc_rx_interrupt_mask_e
	{
		res_0,
		RXCRCERPIM,
		RXALGNERPIM,
		res_7,
		RXUCGPIM,
		res_18,
		RXLPIUSCIM,
		RXLPITRCIM,
		res_28,
	};

	using ethernet_mmc_rx_interrupt_mask_t = Bit32<
		Field<ethernet_mmc_rx_interrupt_mask_e::res_0, 5>,
		Field<ethernet_mmc_rx_interrupt_mask_e::RXCRCERPIM, 1>,
		Field<ethernet_mmc_rx_interrupt_mask_e::RXALGNERPIM, 1>,
		Field<ethernet_mmc_rx_interrupt_mask_e::res_7, 10>,
		Field<ethernet_mmc_rx_interrupt_mask_e::RXUCGPIM, 1>,
		Field<ethernet_mmc_rx_interrupt_mask_e::res_18, 8>,
		Field<ethernet_mmc_rx_interrupt_mask_e::RXLPIUSCIM, 1>,
		Field<ethernet_mmc_rx_interrupt_mask_e::RXLPITRCIM, 1>,
		Field<ethernet_mmc_rx_interrupt_mask_e::res_28, 4>
	>;

	enum class ethernet_mmc_tx_interrupt_mask_e
	{
		res_0,
		TXSCOLGPIM,
		TXMCOLGPIM,
		res_16,
		TXGPKTIM,
		res_22,
		TXLPIUSCIM,
		TXLPITRCIM,
		res_28,
	};

	using ethernet_mmc_tx_interrupt_mask_t = Bit32<
		Field<ethernet_mmc_tx_interrupt_mask_e::res_0, 14>,
		Field<ethernet_mmc_tx_interrupt_mask_e::TXSCOLGPIM, 1>,
		Field<ethernet_mmc_tx_interrupt_mask_e::TXMCOLGPIM, 1>,
		Field<ethernet_mmc_tx_interrupt_mask_e::res_16, 5>,
		Field<ethernet_mmc_tx_interrupt_mask_e::TXGPKTIM, 1>,
		Field<ethernet_mmc_tx_interrupt_mask_e::res_22, 4>,
		Field<ethernet_mmc_tx_interrupt_mask_e::TXLPIUSCIM, 1>,
		Field<ethernet_mmc_tx_interrupt_mask_e::TXLPITRCIM, 1>,
		Field<ethernet_mmc_tx_interrupt_mask_e::res_28, 4>
	>;

	enum class ethernet_tx_single_collision_good_packets_e
	{
		TXSNGLCOLG,
	};

	using ethernet_tx_single_collision_good_packets_t = Bit32<
		Field<ethernet_tx_single_collision_good_packets_e::TXSNGLCOLG, 32>
	>;

	enum class ethernet_tx_multiple_collision_good_packets_e
	{
		TXMULTCOLG,
	};

	using ethernet_tx_multiple_collision_good_packets_t = Bit32<
		Field<ethernet_tx_multiple_collision_good_packets_e::TXMULTCOLG, 32>
	>;

	enum class ethernet_tx_packet_count_good_e
	{
		TXPKTG,
	};

	using ethernet_tx_packet_count_good_t = Bit32<
		Field<ethernet_tx_packet_count_good_e::TXPKTG, 32>
	>;

	enum class ethernet_rx_crc_error_packets_e
	{
		RXCRCERR,
	};

	using ethernet_rx_crc_error_packets_t = Bit32<
		Field<ethernet_rx_crc_error_packets_e::RXCRCERR, 32>
	>;

	enum class ethernet_rx_alignment_error_packets_e
	{
		RXALGNERR,
	};

	using ethernet_rx_alignment_error_packets_t = Bit32<
		Field<ethernet_rx_alignment_error_packets_e::RXALGNERR, 32>
	>;

	enum class ethernet_rx_unicast_packets_good_e
	{
		RXUCASTG,
	};

	using ethernet_rx_unicast_packets_good_t = Bit32<
		Field<ethernet_rx_unicast_packets_good_e::RXUCASTG, 32>
	>;

	enum class ethernet_tx_lpi_usec_cntr_e
	{
		TXLPIUSC,
	};

	using ethernet_tx_lpi_usec_cntr_t = Bit32<
		Field<ethernet_tx_lpi_usec_cntr_e::TXLPIUSC, 32>
	>;

	enum class ethernet_tx_lpi_tran_cntr_e
	{
		TXLPITRC,
	};

	using ethernet_tx_lpi_tran_cntr_t = Bit32<
		Field<ethernet_tx_lpi_tran_cntr_e::TXLPITRC, 32>
	>;

	enum class ethernet_rx_lpi_usec_cntr_e
	{
		RXLPIUSC,
	};

	using ethernet_rx_lpi_usec_cntr_t = Bit32<
		Field<ethernet_rx_lpi_usec_cntr_e::RXLPIUSC, 32>
	>;

	enum class ethernet_rx_lpi_tran_cntr_e
	{
		RXLPITRC,
	};

	using ethernet_rx_lpi_tran_cntr_t = Bit32<
		Field<ethernet_rx_lpi_tran_cntr_e::RXLPITRC, 32>
	>;

	enum class ethernet_macl3l4c0r_e
	{
		L3PEN0,
		res_1,
		L3SAM0,
		L3SAIM0,
		L3DAM0,
		L3DAIM0,
		L3HSBM0,
		L3HDBM0,
		L4PEN0,
		res_17,
		L4SPM0,
		L4SPIM0,
		L4DPM0,
		L4DPIM0,
		res_22,
	};

	using ethernet_macl3l4c0r_t = Bit32<
		Field<ethernet_macl3l4c0r_e::L3PEN0, 1>,
		Field<ethernet_macl3l4c0r_e::res_1, 1>,
		Field<ethernet_macl3l4c0r_e::L3SAM0, 1>,
		Field<ethernet_macl3l4c0r_e::L3SAIM0, 1>,
		Field<ethernet_macl3l4c0r_e::L3DAM0, 1>,
		Field<ethernet_macl3l4c0r_e::L3DAIM0, 1>,
		Field<ethernet_macl3l4c0r_e::L3HSBM0, 5>,
		Field<ethernet_macl3l4c0r_e::L3HDBM0, 5>,
		Field<ethernet_macl3l4c0r_e::L4PEN0, 1>,
		Field<ethernet_macl3l4c0r_e::res_17, 1>,
		Field<ethernet_macl3l4c0r_e::L4SPM0, 1>,
		Field<ethernet_macl3l4c0r_e::L4SPIM0, 1>,
		Field<ethernet_macl3l4c0r_e::L4DPM0, 1>,
		Field<ethernet_macl3l4c0r_e::L4DPIM0, 1>,
		Field<ethernet_macl3l4c0r_e::res_22, 10>
	>;

	enum class ethernet_macl4a0r_e
	{
		L4SP0,
		L4DP0,
	};

	using ethernet_macl4a0r_t = Bit32<
		Field<ethernet_macl4a0r_e::L4SP0, 16>,
		Field<ethernet_macl4a0r_e::L4DP0, 16>
	>;

	enum class ethernet_macl3a00r_e
	{
		L3A00,
	};

	using ethernet_macl3a00r_t = Bit32<
		Field<ethernet_macl3a00r_e::L3A00, 32>
	>;

	enum class ethernet_macl3a10r_e
	{
		L3A10,
	};

	using ethernet_macl3a10r_t = Bit32<
		Field<ethernet_macl3a10r_e::L3A10, 32>
	>;

	enum class ethernet_macl3a20_e
	{
		L3A20,
	};

	using ethernet_macl3a20_t = Bit32<
		Field<ethernet_macl3a20_e::L3A20, 32>
	>;

	enum class ethernet_macl3a30_e
	{
		L3A30,
	};

	using ethernet_macl3a30_t = Bit32<
		Field<ethernet_macl3a30_e::L3A30, 32>
	>;

	enum class ethernet_macl3l4c1r_e
	{
		L3PEN1,
		res_1,
		L3SAM1,
		L3SAIM1,
		L3DAM1,
		L3DAIM1,
		L3HSBM1,
		L3HDBM1,
		L4PEN1,
		res_17,
		L4SPM1,
		L4SPIM1,
		L4DPM1,
		L4DPIM1,
		res_22,
	};

	using ethernet_macl3l4c1r_t = Bit32<
		Field<ethernet_macl3l4c1r_e::L3PEN1, 1>,
		Field<ethernet_macl3l4c1r_e::res_1, 1>,
		Field<ethernet_macl3l4c1r_e::L3SAM1, 1>,
		Field<ethernet_macl3l4c1r_e::L3SAIM1, 1>,
		Field<ethernet_macl3l4c1r_e::L3DAM1, 1>,
		Field<ethernet_macl3l4c1r_e::L3DAIM1, 1>,
		Field<ethernet_macl3l4c1r_e::L3HSBM1, 5>,
		Field<ethernet_macl3l4c1r_e::L3HDBM1, 5>,
		Field<ethernet_macl3l4c1r_e::L4PEN1, 1>,
		Field<ethernet_macl3l4c1r_e::res_17, 1>,
		Field<ethernet_macl3l4c1r_e::L4SPM1, 1>,
		Field<ethernet_macl3l4c1r_e::L4SPIM1, 1>,
		Field<ethernet_macl3l4c1r_e::L4DPM1, 1>,
		Field<ethernet_macl3l4c1r_e::L4DPIM1, 1>,
		Field<ethernet_macl3l4c1r_e::res_22, 10>
	>;

	enum class ethernet_macl4a1r_e
	{
		L4SP1,
		L4DP1,
	};

	using ethernet_macl4a1r_t = Bit32<
		Field<ethernet_macl4a1r_e::L4SP1, 16>,
		Field<ethernet_macl4a1r_e::L4DP1, 16>
	>;

	enum class ethernet_macl3a01r_e
	{
		L3A01,
	};

	using ethernet_macl3a01r_t = Bit32<
		Field<ethernet_macl3a01r_e::L3A01, 32>
	>;

	enum class ethernet_macl3a11r_e
	{
		L3A11,
	};

	using ethernet_macl3a11r_t = Bit32<
		Field<ethernet_macl3a11r_e::L3A11, 32>
	>;

	enum class ethernet_macl3a21r_e
	{
		L3A21,
	};

	using ethernet_macl3a21r_t = Bit32<
		Field<ethernet_macl3a21r_e::L3A21, 32>
	>;

	enum class ethernet_macl3a31r_e
	{
		L3A31,
	};

	using ethernet_macl3a31r_t = Bit32<
		Field<ethernet_macl3a31r_e::L3A31, 32>
	>;

	enum class ethernet_macarpar_e
	{
		ARPPA,
	};

	using ethernet_macarpar_t = Bit32<
		Field<ethernet_macarpar_e::ARPPA, 32>
	>;

	enum class ethernet_mactscr_e
	{
		TSENA,
		TSCFUPDT,
		TSINIT,
		TSUPDT,
		res_4,
		TSADDREG,
		res_6,
		TSENALL,
		TSCTRLSSR,
		TSVER2ENA,
		TSIPENA,
		TSIPV6ENA,
		TSIPV4ENA,
		TSEVNTENA,
		TSMSTRENA,
		SNAPTYPSEL,
		TSENMACADDR,
		CSC,
		res_20,
		TXTSSTSM,
		res_25,
	};

	using ethernet_mactscr_t = Bit32<
		Field<ethernet_mactscr_e::TSENA, 1>,
		Field<ethernet_mactscr_e::TSCFUPDT, 1>,
		Field<ethernet_mactscr_e::TSINIT, 1>,
		Field<ethernet_mactscr_e::TSUPDT, 1>,
		Field<ethernet_mactscr_e::res_4, 1>,
		Field<ethernet_mactscr_e::TSADDREG, 1>,
		Field<ethernet_mactscr_e::res_6, 2>,
		Field<ethernet_mactscr_e::TSENALL, 1>,
		Field<ethernet_mactscr_e::TSCTRLSSR, 1>,
		Field<ethernet_mactscr_e::TSVER2ENA, 1>,
		Field<ethernet_mactscr_e::TSIPENA, 1>,
		Field<ethernet_mactscr_e::TSIPV6ENA, 1>,
		Field<ethernet_mactscr_e::TSIPV4ENA, 1>,
		Field<ethernet_mactscr_e::TSEVNTENA, 1>,
		Field<ethernet_mactscr_e::TSMSTRENA, 1>,
		Field<ethernet_mactscr_e::SNAPTYPSEL, 2>,
		Field<ethernet_mactscr_e::TSENMACADDR, 1>,
		Field<ethernet_mactscr_e::CSC, 1>,
		Field<ethernet_mactscr_e::res_20, 4>,
		Field<ethernet_mactscr_e::TXTSSTSM, 1>,
		Field<ethernet_mactscr_e::res_25, 7>
	>;

	enum class ethernet_macssir_e
	{
		res_0,
		SNSINC,
		SSINC,
		res_24,
	};

	using ethernet_macssir_t = Bit32<
		Field<ethernet_macssir_e::res_0, 8>,
		Field<ethernet_macssir_e::SNSINC, 8>,
		Field<ethernet_macssir_e::SSINC, 8>,
		Field<ethernet_macssir_e::res_24, 8>
	>;

	enum class ethernet_macstsr_e
	{
		TSS,
	};

	using ethernet_macstsr_t = Bit32<
		Field<ethernet_macstsr_e::TSS, 32>
	>;

	enum class ethernet_macstnr_e
	{
		TSSS,
		res_31,
	};

	using ethernet_macstnr_t = Bit32<
		Field<ethernet_macstnr_e::TSSS, 31>,
		Field<ethernet_macstnr_e::res_31, 1>
	>;

	enum class ethernet_macstsur_e
	{
		TSS,
	};

	using ethernet_macstsur_t = Bit32<
		Field<ethernet_macstsur_e::TSS, 32>
	>;

	enum class ethernet_macstnur_e
	{
		TSSS,
		ADDSUB,
	};

	using ethernet_macstnur_t = Bit32<
		Field<ethernet_macstnur_e::TSSS, 31>,
		Field<ethernet_macstnur_e::ADDSUB, 1>
	>;

	enum class ethernet_mactsar_e
	{
		TSAR,
	};

	using ethernet_mactsar_t = Bit32<
		Field<ethernet_mactsar_e::TSAR, 32>
	>;

	enum class ethernet_mactssr_e
	{
		TSSOVF,
		TSTARGT0,
		AUXTSTRIG,
		TSTRGTERR0,
		res_4,
		TXTSSIS,
		ATSSTN,
		res_20,
		ATSSTM,
		ATSNS,
		res_30,
	};

	using ethernet_mactssr_t = Bit32<
		Field<ethernet_mactssr_e::TSSOVF, 1>,
		Field<ethernet_mactssr_e::TSTARGT0, 1>,
		Field<ethernet_mactssr_e::AUXTSTRIG, 1>,
		Field<ethernet_mactssr_e::TSTRGTERR0, 1>,
		Field<ethernet_mactssr_e::res_4, 11>,
		Field<ethernet_mactssr_e::TXTSSIS, 1>,
		Field<ethernet_mactssr_e::ATSSTN, 4>,
		Field<ethernet_mactssr_e::res_20, 4>,
		Field<ethernet_mactssr_e::ATSSTM, 1>,
		Field<ethernet_mactssr_e::ATSNS, 5>,
		Field<ethernet_mactssr_e::res_30, 2>
	>;

	enum class ethernet_mactxtssnr_e
	{
		TXTSSLO,
		TXTSSMIS,
	};

	using ethernet_mactxtssnr_t = Bit32<
		Field<ethernet_mactxtssnr_e::TXTSSLO, 31>,
		Field<ethernet_mactxtssnr_e::TXTSSMIS, 1>
	>;

	enum class ethernet_mactxtsssr_e
	{
		TXTSSHI,
	};

	using ethernet_mactxtsssr_t = Bit32<
		Field<ethernet_mactxtsssr_e::TXTSSHI, 32>
	>;

	enum class ethernet_macacr_e
	{
		ATSFC,
		res_1,
		ATSEN0,
		ATSEN1,
		ATSEN2,
		ATSEN3,
		res_8,
	};

	using ethernet_macacr_t = Bit32<
		Field<ethernet_macacr_e::ATSFC, 1>,
		Field<ethernet_macacr_e::res_1, 3>,
		Field<ethernet_macacr_e::ATSEN0, 1>,
		Field<ethernet_macacr_e::ATSEN1, 1>,
		Field<ethernet_macacr_e::ATSEN2, 1>,
		Field<ethernet_macacr_e::ATSEN3, 1>,
		Field<ethernet_macacr_e::res_8, 24>
	>;

	enum class ethernet_macatsnr_e
	{
		AUXTSLO,
		res_31,
	};

	using ethernet_macatsnr_t = Bit32<
		Field<ethernet_macatsnr_e::AUXTSLO, 31>,
		Field<ethernet_macatsnr_e::res_31, 1>
	>;

	enum class ethernet_macatssr_e
	{
		AUXTSHI,
	};

	using ethernet_macatssr_t = Bit32<
		Field<ethernet_macatssr_e::AUXTSHI, 32>
	>;

	enum class ethernet_mactsiacr_e
	{
		OSTIAC,
	};

	using ethernet_mactsiacr_t = Bit32<
		Field<ethernet_mactsiacr_e::OSTIAC, 32>
	>;

	enum class ethernet_mactseacr_e
	{
		OSTEAC,
	};

	using ethernet_mactseacr_t = Bit32<
		Field<ethernet_mactseacr_e::OSTEAC, 32>
	>;

	enum class ethernet_mactsicnr_e
	{
		TSIC,
	};

	using ethernet_mactsicnr_t = Bit32<
		Field<ethernet_mactsicnr_e::TSIC, 32>
	>;

	enum class ethernet_mactsecnr_e
	{
		TSEC,
	};

	using ethernet_mactsecnr_t = Bit32<
		Field<ethernet_mactsecnr_e::TSEC, 32>
	>;

	enum class ethernet_macppscr_e
	{
		PPSCTRL,
		PPSEN0,
		TRGTMODSEL0,
		res_7,
	};

	using ethernet_macppscr_t = Bit32<
		Field<ethernet_macppscr_e::PPSCTRL, 4>,
		Field<ethernet_macppscr_e::PPSEN0, 1>,
		Field<ethernet_macppscr_e::TRGTMODSEL0, 2>,
		Field<ethernet_macppscr_e::res_7, 25>
	>;

	enum class ethernet_macppsttsr_e
	{
		TSTRH0,
		res_31,
	};

	using ethernet_macppsttsr_t = Bit32<
		Field<ethernet_macppsttsr_e::TSTRH0, 31>,
		Field<ethernet_macppsttsr_e::res_31, 1>
	>;

	enum class ethernet_macppsttnr_e
	{
		TTSL0,
		TRGTBUSY0,
	};

	using ethernet_macppsttnr_t = Bit32<
		Field<ethernet_macppsttnr_e::TTSL0, 31>,
		Field<ethernet_macppsttnr_e::TRGTBUSY0, 1>
	>;

	enum class ethernet_macppsir_e
	{
		PPSINT0,
	};

	using ethernet_macppsir_t = Bit32<
		Field<ethernet_macppsir_e::PPSINT0, 32>
	>;

	enum class ethernet_macppswr_e
	{
		PPSWIDTH0,
	};

	using ethernet_macppswr_t = Bit32<
		Field<ethernet_macppswr_e::PPSWIDTH0, 32>
	>;

	enum class ethernet_macpocr_e
	{
		PTOEN,
		ASYNCEN,
		APDREQEN,
		res_3,
		ASYNCTRIG,
		APDREQTRIG,
		DRRDIS,
		res_7,
		DN,
		res_16,
	};

	using ethernet_macpocr_t = Bit32<
		Field<ethernet_macpocr_e::PTOEN, 1>,
		Field<ethernet_macpocr_e::ASYNCEN, 1>,
		Field<ethernet_macpocr_e::APDREQEN, 1>,
		Field<ethernet_macpocr_e::res_3, 1>,
		Field<ethernet_macpocr_e::ASYNCTRIG, 1>,
		Field<ethernet_macpocr_e::APDREQTRIG, 1>,
		Field<ethernet_macpocr_e::DRRDIS, 1>,
		Field<ethernet_macpocr_e::res_7, 1>,
		Field<ethernet_macpocr_e::DN, 8>,
		Field<ethernet_macpocr_e::res_16, 16>
	>;

	enum class ethernet_macspi0r_e
	{
		SPI0,
	};

	using ethernet_macspi0r_t = Bit32<
		Field<ethernet_macspi0r_e::SPI0, 32>
	>;

	enum class ethernet_macspi1r_e
	{
		SPI1,
	};

	using ethernet_macspi1r_t = Bit32<
		Field<ethernet_macspi1r_e::SPI1, 32>
	>;

	enum class ethernet_macspi2r_e
	{
		SPI2,
		res_16,
	};

	using ethernet_macspi2r_t = Bit32<
		Field<ethernet_macspi2r_e::SPI2, 16>,
		Field<ethernet_macspi2r_e::res_16, 16>
	>;

	enum class ethernet_maclmir_e
	{
		LSI,
		DRSYNCR,
		res_11,
		LMPDRI,
	};

	using ethernet_maclmir_t = Bit32<
		Field<ethernet_maclmir_e::LSI, 8>,
		Field<ethernet_maclmir_e::DRSYNCR, 3>,
		Field<ethernet_maclmir_e::res_11, 13>,
		Field<ethernet_maclmir_e::LMPDRI, 8>
	>;

	enum class ethernet_mtlomr_e
	{
		res_0,
		DTXSTS,
		res_2,
		CNTPRST,
		CNTCLR,
		res_10,
	};

	using ethernet_mtlomr_t = Bit32<
		Field<ethernet_mtlomr_e::res_0, 1>,
		Field<ethernet_mtlomr_e::DTXSTS, 1>,
		Field<ethernet_mtlomr_e::res_2, 6>,
		Field<ethernet_mtlomr_e::CNTPRST, 1>,
		Field<ethernet_mtlomr_e::CNTCLR, 1>,
		Field<ethernet_mtlomr_e::res_10, 22>
	>;

	enum class ethernet_mtlisr_e
	{
		Q0IS,
		res_1,
	};

	using ethernet_mtlisr_t = Bit32<
		Field<ethernet_mtlisr_e::Q0IS, 1>,
		Field<ethernet_mtlisr_e::res_1, 31>
	>;

	enum class ethernet_mtltxqomr_e
	{
		FTQ,
		TSF,
		TXQEN,
		TTC,
		res_7,
		TQS,
		res_25,
	};

	using ethernet_mtltxqomr_t = Bit32<
		Field<ethernet_mtltxqomr_e::FTQ, 1>,
		Field<ethernet_mtltxqomr_e::TSF, 1>,
		Field<ethernet_mtltxqomr_e::TXQEN, 2>,
		Field<ethernet_mtltxqomr_e::TTC, 3>,
		Field<ethernet_mtltxqomr_e::res_7, 9>,
		Field<ethernet_mtltxqomr_e::TQS, 9>,
		Field<ethernet_mtltxqomr_e::res_25, 7>
	>;

	enum class ethernet_mtltxqur_e
	{
		UFFRMCNT,
		UFCNTOVF,
		res_12,
	};

	using ethernet_mtltxqur_t = Bit32<
		Field<ethernet_mtltxqur_e::UFFRMCNT, 11>,
		Field<ethernet_mtltxqur_e::UFCNTOVF, 1>,
		Field<ethernet_mtltxqur_e::res_12, 20>
	>;

	enum class ethernet_mtltxqdr_e
	{
		TXQPAUSED,
		TRCSTS,
		TWCSTS,
		TXQSTS,
		TXSTSFSTS,
		res_6,
		PTXQ,
		res_19,
		STXSTSF,
		res_23,
	};

	using ethernet_mtltxqdr_t = Bit32<
		Field<ethernet_mtltxqdr_e::TXQPAUSED, 1>,
		Field<ethernet_mtltxqdr_e::TRCSTS, 2>,
		Field<ethernet_mtltxqdr_e::TWCSTS, 1>,
		Field<ethernet_mtltxqdr_e::TXQSTS, 1>,
		Field<ethernet_mtltxqdr_e::TXSTSFSTS, 1>,
		Field<ethernet_mtltxqdr_e::res_6, 10>,
		Field<ethernet_mtltxqdr_e::PTXQ, 3>,
		Field<ethernet_mtltxqdr_e::res_19, 1>,
		Field<ethernet_mtltxqdr_e::STXSTSF, 3>,
		Field<ethernet_mtltxqdr_e::res_23, 9>
	>;

	enum class ethernet_mtlqicsr_e
	{
		TXUNFIS,
		res_1,
		TXUIE,
		res_9,
		RXOVFIS,
		res_17,
		RXOIE,
		res_25,
	};

	using ethernet_mtlqicsr_t = Bit32<
		Field<ethernet_mtlqicsr_e::TXUNFIS, 1>,
		Field<ethernet_mtlqicsr_e::res_1, 7>,
		Field<ethernet_mtlqicsr_e::TXUIE, 1>,
		Field<ethernet_mtlqicsr_e::res_9, 7>,
		Field<ethernet_mtlqicsr_e::RXOVFIS, 1>,
		Field<ethernet_mtlqicsr_e::res_17, 7>,
		Field<ethernet_mtlqicsr_e::RXOIE, 1>,
		Field<ethernet_mtlqicsr_e::res_25, 7>
	>;

	enum class ethernet_mtlrxqomr_e
	{
		RTC,
		res_2,
		FUP,
		FEP,
		RSF,
		DIS_TCP_EF,
		EHFC,
		RFA,
		res_11,
		RFD,
		res_17,
		RQS,
		res_23,
	};

	using ethernet_mtlrxqomr_t = Bit32<
		Field<ethernet_mtlrxqomr_e::RTC, 2>,
		Field<ethernet_mtlrxqomr_e::res_2, 1>,
		Field<ethernet_mtlrxqomr_e::FUP, 1>,
		Field<ethernet_mtlrxqomr_e::FEP, 1>,
		Field<ethernet_mtlrxqomr_e::RSF, 1>,
		Field<ethernet_mtlrxqomr_e::DIS_TCP_EF, 1>,
		Field<ethernet_mtlrxqomr_e::EHFC, 1>,
		Field<ethernet_mtlrxqomr_e::RFA, 3>,
		Field<ethernet_mtlrxqomr_e::res_11, 3>,
		Field<ethernet_mtlrxqomr_e::RFD, 3>,
		Field<ethernet_mtlrxqomr_e::res_17, 3>,
		Field<ethernet_mtlrxqomr_e::RQS, 3>,
		Field<ethernet_mtlrxqomr_e::res_23, 9>
	>;

	enum class ethernet_mtlrxqmpocr_e
	{
		OVFPKTCNT,
		OVFCNTOVF,
		res_12,
		MISPKTCNT,
		MISCNTOVF,
		res_28,
	};

	using ethernet_mtlrxqmpocr_t = Bit32<
		Field<ethernet_mtlrxqmpocr_e::OVFPKTCNT, 11>,
		Field<ethernet_mtlrxqmpocr_e::OVFCNTOVF, 1>,
		Field<ethernet_mtlrxqmpocr_e::res_12, 4>,
		Field<ethernet_mtlrxqmpocr_e::MISPKTCNT, 11>,
		Field<ethernet_mtlrxqmpocr_e::MISCNTOVF, 1>,
		Field<ethernet_mtlrxqmpocr_e::res_28, 4>
	>;

	enum class ethernet_mtlrxqdr_e
	{
		RWCSTS,
		RRCSTS,
		res_3,
		RXQSTS,
		res_6,
		PRXQ,
		res_30,
	};

	using ethernet_mtlrxqdr_t = Bit32<
		Field<ethernet_mtlrxqdr_e::RWCSTS, 1>,
		Field<ethernet_mtlrxqdr_e::RRCSTS, 2>,
		Field<ethernet_mtlrxqdr_e::res_3, 1>,
		Field<ethernet_mtlrxqdr_e::RXQSTS, 2>,
		Field<ethernet_mtlrxqdr_e::res_6, 10>,
		Field<ethernet_mtlrxqdr_e::PRXQ, 14>,
		Field<ethernet_mtlrxqdr_e::res_30, 2>
	>;

	enum class ethernet_dmamr_e
	{
		SWR,
		DA,
		res_2,
		TXPR,
		PR,
		res_15,
		INTM,
		res_17,
	};

	using ethernet_dmamr_t = Bit32<
		Field<ethernet_dmamr_e::SWR, 1>,
		Field<ethernet_dmamr_e::DA, 1>,
		Field<ethernet_dmamr_e::res_2, 9>,
		Field<ethernet_dmamr_e::TXPR, 1>,
		Field<ethernet_dmamr_e::PR, 3>,
		Field<ethernet_dmamr_e::res_15, 1>,
		Field<ethernet_dmamr_e::INTM, 1>,
		Field<ethernet_dmamr_e::res_17, 15>
	>;

	enum class ethernet_dmasbmr_e
	{
		FB,
		res_1,
		AAL,
		res_13,
		MB,
		RB,
		res_16,
	};

	using ethernet_dmasbmr_t = Bit32<
		Field<ethernet_dmasbmr_e::FB, 1>,
		Field<ethernet_dmasbmr_e::res_1, 11>,
		Field<ethernet_dmasbmr_e::AAL, 1>,
		Field<ethernet_dmasbmr_e::res_13, 1>,
		Field<ethernet_dmasbmr_e::MB, 1>,
		Field<ethernet_dmasbmr_e::RB, 1>,
		Field<ethernet_dmasbmr_e::res_16, 16>
	>;

	enum class ethernet_dmaisr_e
	{
		DC0IS,
		res_1,
		MTLIS,
		MACIS,
		res_18,
	};

	using ethernet_dmaisr_t = Bit32<
		Field<ethernet_dmaisr_e::DC0IS, 1>,
		Field<ethernet_dmaisr_e::res_1, 15>,
		Field<ethernet_dmaisr_e::MTLIS, 1>,
		Field<ethernet_dmaisr_e::MACIS, 1>,
		Field<ethernet_dmaisr_e::res_18, 14>
	>;

	enum class ethernet_dmadsr_e
	{
		AXWHSTS,
		res_1,
		RPS0,
		TPS0,
		res_16,
	};

	using ethernet_dmadsr_t = Bit32<
		Field<ethernet_dmadsr_e::AXWHSTS, 1>,
		Field<ethernet_dmadsr_e::res_1, 7>,
		Field<ethernet_dmadsr_e::RPS0, 4>,
		Field<ethernet_dmadsr_e::TPS0, 4>,
		Field<ethernet_dmadsr_e::res_16, 16>
	>;

	enum class ethernet_dmaccr_e
	{
		MSS,
		res_14,
		PBLX8,
		res_17,
		DSL,
		res_21,
	};

	using ethernet_dmaccr_t = Bit32<
		Field<ethernet_dmaccr_e::MSS, 14>,
		Field<ethernet_dmaccr_e::res_14, 2>,
		Field<ethernet_dmaccr_e::PBLX8, 1>,
		Field<ethernet_dmaccr_e::res_17, 1>,
		Field<ethernet_dmaccr_e::DSL, 3>,
		Field<ethernet_dmaccr_e::res_21, 11>
	>;

	enum class ethernet_dmactxcr_e
	{
		ST,
		res_1,
		OSF,
		res_5,
		TSE,
		res_13,
		TXPBL,
		res_22,
	};

	using ethernet_dmactxcr_t = Bit32<
		Field<ethernet_dmactxcr_e::ST, 1>,
		Field<ethernet_dmactxcr_e::res_1, 3>,
		Field<ethernet_dmactxcr_e::OSF, 1>,
		Field<ethernet_dmactxcr_e::res_5, 7>,
		Field<ethernet_dmactxcr_e::TSE, 1>,
		Field<ethernet_dmactxcr_e::res_13, 3>,
		Field<ethernet_dmactxcr_e::TXPBL, 6>,
		Field<ethernet_dmactxcr_e::res_22, 10>
	>;

	enum class ethernet_dmacrxcr_e
	{
		SR,
		RBSZ,
		res_15,
		RXPBL,
		res_22,
		RPF,
	};

	using ethernet_dmacrxcr_t = Bit32<
		Field<ethernet_dmacrxcr_e::SR, 1>,
		Field<ethernet_dmacrxcr_e::RBSZ, 14>,
		Field<ethernet_dmacrxcr_e::res_15, 1>,
		Field<ethernet_dmacrxcr_e::RXPBL, 6>,
		Field<ethernet_dmacrxcr_e::res_22, 9>,
		Field<ethernet_dmacrxcr_e::RPF, 1>
	>;

	enum class ethernet_dmactxdlar_e
	{
		res_0,
		TDESLA,
	};

	using ethernet_dmactxdlar_t = Bit32<
		Field<ethernet_dmactxdlar_e::res_0, 2>,
		Field<ethernet_dmactxdlar_e::TDESLA, 30>
	>;

	enum class ethernet_dmacrxdlar_e
	{
		res_0,
		RDESLA,
	};

	using ethernet_dmacrxdlar_t = Bit32<
		Field<ethernet_dmacrxdlar_e::res_0, 2>,
		Field<ethernet_dmacrxdlar_e::RDESLA, 30>
	>;

	enum class ethernet_dmactxdtpr_e
	{
		res_0,
		TDT,
	};

	using ethernet_dmactxdtpr_t = Bit32<
		Field<ethernet_dmactxdtpr_e::res_0, 2>,
		Field<ethernet_dmactxdtpr_e::TDT, 30>
	>;

	enum class ethernet_dmacrxdtpr_e
	{
		res_0,
		RDT,
	};

	using ethernet_dmacrxdtpr_t = Bit32<
		Field<ethernet_dmacrxdtpr_e::res_0, 2>,
		Field<ethernet_dmacrxdtpr_e::RDT, 30>
	>;

	enum class ethernet_dmactxrlr_e
	{
		TDRL,
		res_10,
	};

	using ethernet_dmactxrlr_t = Bit32<
		Field<ethernet_dmactxrlr_e::TDRL, 10>,
		Field<ethernet_dmactxrlr_e::res_10, 22>
	>;

	enum class ethernet_dmacrxrlr_e
	{
		RDRL,
		res_10,
	};

	using ethernet_dmacrxrlr_t = Bit32<
		Field<ethernet_dmacrxrlr_e::RDRL, 10>,
		Field<ethernet_dmacrxrlr_e::res_10, 22>
	>;

	enum class ethernet_dmacier_e
	{
		TIE,
		TXSE,
		TBUE,
		res_3,
		RIE,
		RBUE,
		RSE,
		RWTE,
		ETIE,
		ERIE,
		FBEE,
		CDEE,
		AIE,
		NIE,
		res_16,
	};

	using ethernet_dmacier_t = Bit32<
		Field<ethernet_dmacier_e::TIE, 1>,
		Field<ethernet_dmacier_e::TXSE, 1>,
		Field<ethernet_dmacier_e::TBUE, 1>,
		Field<ethernet_dmacier_e::res_3, 3>,
		Field<ethernet_dmacier_e::RIE, 1>,
		Field<ethernet_dmacier_e::RBUE, 1>,
		Field<ethernet_dmacier_e::RSE, 1>,
		Field<ethernet_dmacier_e::RWTE, 1>,
		Field<ethernet_dmacier_e::ETIE, 1>,
		Field<ethernet_dmacier_e::ERIE, 1>,
		Field<ethernet_dmacier_e::FBEE, 1>,
		Field<ethernet_dmacier_e::CDEE, 1>,
		Field<ethernet_dmacier_e::AIE, 1>,
		Field<ethernet_dmacier_e::NIE, 1>,
		Field<ethernet_dmacier_e::res_16, 16>
	>;

	enum class ethernet_dmacrxiwtr_e
	{
		RWT,
		res_8,
	};

	using ethernet_dmacrxiwtr_t = Bit32<
		Field<ethernet_dmacrxiwtr_e::RWT, 8>,
		Field<ethernet_dmacrxiwtr_e::res_8, 24>
	>;

	enum class ethernet_dmaccatxdr_e
	{
		CURTDESAPTR,
	};

	using ethernet_dmaccatxdr_t = Bit32<
		Field<ethernet_dmaccatxdr_e::CURTDESAPTR, 32>
	>;

	enum class ethernet_dmaccarxdr_e
	{
		CURRDESAPTR,
	};

	using ethernet_dmaccarxdr_t = Bit32<
		Field<ethernet_dmaccarxdr_e::CURRDESAPTR, 32>
	>;

	enum class ethernet_dmaccatxbr_e
	{
		CURTBUFAPTR,
	};

	using ethernet_dmaccatxbr_t = Bit32<
		Field<ethernet_dmaccatxbr_e::CURTBUFAPTR, 32>
	>;

	enum class ethernet_dmaccarxbr_e
	{
		CURRBUFAPTR,
	};

	using ethernet_dmaccarxbr_t = Bit32<
		Field<ethernet_dmaccarxbr_e::CURRBUFAPTR, 32>
	>;

	enum class ethernet_dmacsr_e
	{
		TI,
		TPS,
		TBU,
		res_3,
		RI,
		RBU,
		RPS,
		RWT,
		ET,
		ER,
		FBE,
		CDE,
		AIS,
		NIS,
		TEB,
		REB,
		res_22,
	};

	using ethernet_dmacsr_t = Bit32<
		Field<ethernet_dmacsr_e::TI, 1>,
		Field<ethernet_dmacsr_e::TPS, 1>,
		Field<ethernet_dmacsr_e::TBU, 1>,
		Field<ethernet_dmacsr_e::res_3, 3>,
		Field<ethernet_dmacsr_e::RI, 1>,
		Field<ethernet_dmacsr_e::RBU, 1>,
		Field<ethernet_dmacsr_e::RPS, 1>,
		Field<ethernet_dmacsr_e::RWT, 1>,
		Field<ethernet_dmacsr_e::ET, 1>,
		Field<ethernet_dmacsr_e::ER, 1>,
		Field<ethernet_dmacsr_e::FBE, 1>,
		Field<ethernet_dmacsr_e::CDE, 1>,
		Field<ethernet_dmacsr_e::AIS, 1>,
		Field<ethernet_dmacsr_e::NIS, 1>,
		Field<ethernet_dmacsr_e::TEB, 3>,
		Field<ethernet_dmacsr_e::REB, 3>,
		Field<ethernet_dmacsr_e::res_22, 10>
	>;

	enum class ethernet_dmacmfcr_e
	{
		MFC,
		res_11,
		MFCO,
		res_16,
	};

	using ethernet_dmacmfcr_t = Bit32<
		Field<ethernet_dmacmfcr_e::MFC, 11>,
		Field<ethernet_dmacmfcr_e::res_11, 4>,
		Field<ethernet_dmacmfcr_e::MFCO, 1>,
		Field<ethernet_dmacmfcr_e::res_16, 16>
	>;

	struct ethernet_t
	{
		ethernet_maccr_t MACCR;
		ethernet_macecr_t MACECR;
		ethernet_macpfr_t MACPFR;
		ethernet_macwtr_t MACWTR;
		ethernet_macht0r_t MACHT0R;
		ethernet_macht1r_t MACHT1R;
		uint32_t reserved_18[14];
		ethernet_macvtr_t MACVTR;
		uint32_t reserved_54;
		ethernet_macvhtr_t MACVHTR;
		uint32_t reserved_5C;
		ethernet_macvir_t MACVIR;
		ethernet_macivir_t MACIVIR;
		uint32_t reserved_68[2];
		ethernet_macqtxfcr_t MACQTxFCR;
		uint32_t reserved_74[7];
		ethernet_macrxfcr_t MACRxFCR;
		uint32_t reserved_94[7];
		ethernet_macisr_t MACISR;
		ethernet_macier_t MACIER;
		ethernet_macrxtxsr_t MACRxTxSR;
		uint32_t reserved_BC;
		ethernet_macpcsr_t MACPCSR;
		ethernet_macrwkpfr_t MACRWKPFR;
		uint32_t reserved_C8[2];
		ethernet_maclcsr_t MACLCSR;
		ethernet_macltcr_t MACLTCR;
		ethernet_macletr_t MACLETR;
		ethernet_mac1ustcr_t MAC1USTCR;
		uint32_t reserved_E0[12];
		ethernet_macvr_t MACVR;
		ethernet_macdr_t MACDR;
		uint32_t reserved_118[2];
		ethernet_machwf1r_t MACHWF1R;
		ethernet_machwf2r_t MACHWF2R;
		uint32_t reserved_128[54];
		ethernet_macmdioar_t MACMDIOAR;
		ethernet_macmdiodr_t MACMDIODR;
		uint32_t reserved_208[62];
		ethernet_maca0hr_t MACA0HR;
		ethernet_maca0lr_t MACA0LR;
		ethernet_maca1hr_t MACA1HR;
		ethernet_maca1lr_t MACA1LR;
		ethernet_maca2hr_t MACA2HR;
		ethernet_maca2lr_t MACA2LR;
		ethernet_maca3hr_t MACA3HR;
		ethernet_maca3lr_t MACA3LR;
		uint32_t reserved_320[248];
		ethernet_mmc_control_t MMC_CONTROL;
		ethernet_mmc_rx_interrupt_t MMC_RX_INTERRUPT;
		ethernet_mmc_tx_interrupt_t MMC_TX_INTERRUPT;
		ethernet_mmc_rx_interrupt_mask_t MMC_RX_INTERRUPT_MASK;
		ethernet_mmc_tx_interrupt_mask_t MMC_TX_INTERRUPT_MASK;
		uint32_t reserved_714[14];
		ethernet_tx_single_collision_good_packets_t TX_SINGLE_COLLISION_GOOD_PACKETS;
		ethernet_tx_multiple_collision_good_packets_t TX_MULTIPLE_COLLISION_GOOD_PACKETS;
		uint32_t reserved_754[5];
		ethernet_tx_packet_count_good_t TX_PACKET_COUNT_GOOD;
		uint32_t reserved_76C[10];
		ethernet_rx_crc_error_packets_t RX_CRC_ERROR_PACKETS;
		ethernet_rx_alignment_error_packets_t RX_ALIGNMENT_ERROR_PACKETS;
		uint32_t reserved_79C[10];
		ethernet_rx_unicast_packets_good_t RX_UNICAST_PACKETS_GOOD;
		uint32_t reserved_7C8[9];
		ethernet_tx_lpi_usec_cntr_t TX_LPI_USEC_CNTR;
		ethernet_tx_lpi_tran_cntr_t TX_LPI_TRAN_CNTR;
		ethernet_rx_lpi_usec_cntr_t RX_LPI_USEC_CNTR;
		ethernet_rx_lpi_tran_cntr_t RX_LPI_TRAN_CNTR;
		uint32_t reserved_7FC[65];
		ethernet_macl3l4c0r_t MACL3L4C0R;
		ethernet_macl4a0r_t MACL4A0R;
		uint32_t reserved_908[2];
		ethernet_macl3a00r_t MACL3A00R;
		ethernet_macl3a10r_t MACL3A10R;
		ethernet_macl3a20_t MACL3A20;
		ethernet_macl3a30_t MACL3A30;
		uint32_t reserved_920[4];
		ethernet_macl3l4c1r_t MACL3L4C1R;
		ethernet_macl4a1r_t MACL4A1R;
		uint32_t reserved_938[2];
		ethernet_macl3a01r_t MACL3A01R;
		ethernet_macl3a11r_t MACL3A11R;
		ethernet_macl3a21r_t MACL3A21R;
		ethernet_macl3a31r_t MACL3A31R;
		uint32_t reserved_950[100];
		ethernet_macarpar_t MACARPAR;
		uint32_t reserved_AE4[7];
		ethernet_mactscr_t MACTSCR;
		ethernet_macssir_t MACSSIR;
		ethernet_macstsr_t MACSTSR;
		ethernet_macstnr_t MACSTNR;
		ethernet_macstsur_t MACSTSUR;
		ethernet_macstnur_t MACSTNUR;
		ethernet_mactsar_t MACTSAR;
		uint32_t reserved_B1C;
		ethernet_mactssr_t MACTSSR;
		uint32_t reserved_B24[3];
		ethernet_mactxtssnr_t MACTxTSSNR;
		ethernet_mactxtsssr_t MACTxTSSSR;
		uint32_t reserved_B38[2];
		ethernet_macacr_t MACACR;
		uint32_t reserved_B44;
		ethernet_macatsnr_t MACATSNR;
		ethernet_macatssr_t MACATSSR;
		ethernet_mactsiacr_t MACTSIACR;
		ethernet_mactseacr_t MACTSEACR;
		ethernet_mactsicnr_t MACTSICNR;
		ethernet_mactsecnr_t MACTSECNR;
		uint32_t reserved_B60[4];
		ethernet_macppscr_t MACPPSCR;
		uint32_t reserved_B74[3];
		ethernet_macppsttsr_t MACPPSTTSR;
		ethernet_macppsttnr_t MACPPSTTNR;
		ethernet_macppsir_t MACPPSIR;
		ethernet_macppswr_t MACPPSWR;
		uint32_t reserved_B90[12];
		ethernet_macpocr_t MACPOCR;
		ethernet_macspi0r_t MACSPI0R;
		ethernet_macspi1r_t MACSPI1R;
		ethernet_macspi2r_t MACSPI2R;
		ethernet_maclmir_t MACLMIR;
		uint32_t reserved_BD4[11];
		ethernet_mtlomr_t MTLOMR;
		uint32_t reserved_4[7];
		ethernet_mtlisr_t MTLISR;
		uint32_t reserved_24[55];
		ethernet_mtltxqomr_t MTLTxQOMR;
		ethernet_mtltxqur_t MTLTxQUR;
		ethernet_mtltxqdr_t MTLTxQDR;
		uint32_t reserved_10C[8];
		ethernet_mtlqicsr_t MTLQICSR;
		ethernet_mtlrxqomr_t MTLRxQOMR;
		ethernet_mtlrxqmpocr_t MTLRxQMPOCR;
		ethernet_mtlrxqdr_t MTLRxQDR;
		uint32_t reserved_D3C[177];
		ethernet_dmamr_t DMAMR;
		ethernet_dmasbmr_t DMASBMR;
		ethernet_dmaisr_t DMAISR;
		ethernet_dmadsr_t DMADSR;
		uint32_t reserved_10[60];
		ethernet_dmaccr_t DMACCR;
		ethernet_dmactxcr_t DMACTxCR;
		ethernet_dmacrxcr_t DMACRxCR;
		uint32_t reserved_10C_[2];
		uint32_t DMACTxDLAR;
		uint32_t reserved_118_;
		uint32_t DMACRxDLAR;
		uint32_t DMACTxDTPR;
		uint32_t reserved_124;
		uint32_t DMACRxDTPR;
		ethernet_dmactxrlr_t DMACTxRLR;
		ethernet_dmacrxrlr_t DMACRxRLR;
		ethernet_dmacier_t DMACIER;
		ethernet_dmacrxiwtr_t DMACRxIWTR;
		uint32_t reserved_13C[2];
		ethernet_dmaccatxdr_t DMACCATxDR;
		uint32_t reserved_148;
		ethernet_dmaccarxdr_t DMACCARxDR;
		uint32_t reserved_150;
		ethernet_dmaccatxbr_t DMACCATxBR;
		uint32_t reserved_158;
		ethernet_dmaccarxbr_t DMACCARxBR;
		ethernet_dmacsr_t DMACSR;
		uint32_t reserved_164[2];
		ethernet_dmacmfcr_t DMACMFCR;
	};

	static_assert(offsetof(ethernet_t, MACCR) == 0x0);
	static_assert(offsetof(ethernet_t, MTLOMR) == 0xC00);
	static_assert(offsetof(ethernet_t, DMAMR) == 0x1000);
	static_assert(offsetof(ethernet_t, DMACMFCR) == 0x116C);

	static constexpr uintptr_t _Ethernet_MAC = 0x40028000ULL;
	static volatile ethernet_t* const ETHERNET_MAC = reinterpret_cast<volatile ethernet_t*>(_Ethernet_MAC);
}
