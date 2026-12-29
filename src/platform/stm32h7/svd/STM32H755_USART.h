#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class usart_cr1_e
	{
		UE,
		UESM,
		RE,
		TE,
		IDLEIE,
		RXNEIE,
		TCIE,
		TXEIE,
		PEIE,
		PS,
		PCE,
		WAKE,
		M0,
		MME,
		CMIE,
		OVER8,
		DEDT0,
		DEDT1,
		DEDT2,
		DEDT3,
		DEDT4,
		DEAT0,
		DEAT1,
		DEAT2,
		DEAT3,
		DEAT4,
		RTOIE,
		EOBIE,
		M1,
		FIFOEN,
		TXFEIE,
		RXFFIE,
	};

	using usart_cr1_t = Bit32<
		Field<usart_cr1_e::UE, 1>,
		Field<usart_cr1_e::UESM, 1>,
		Field<usart_cr1_e::RE, 1>,
		Field<usart_cr1_e::TE, 1>,
		Field<usart_cr1_e::IDLEIE, 1>,
		Field<usart_cr1_e::RXNEIE, 1>,
		Field<usart_cr1_e::TCIE, 1>,
		Field<usart_cr1_e::TXEIE, 1>,
		Field<usart_cr1_e::PEIE, 1>,
		Field<usart_cr1_e::PS, 1>,
		Field<usart_cr1_e::PCE, 1>,
		Field<usart_cr1_e::WAKE, 1>,
		Field<usart_cr1_e::M0, 1>,
		Field<usart_cr1_e::MME, 1>,
		Field<usart_cr1_e::CMIE, 1>,
		Field<usart_cr1_e::OVER8, 1>,
		Field<usart_cr1_e::DEDT0, 1>,
		Field<usart_cr1_e::DEDT1, 1>,
		Field<usart_cr1_e::DEDT2, 1>,
		Field<usart_cr1_e::DEDT3, 1>,
		Field<usart_cr1_e::DEDT4, 1>,
		Field<usart_cr1_e::DEAT0, 1>,
		Field<usart_cr1_e::DEAT1, 1>,
		Field<usart_cr1_e::DEAT2, 1>,
		Field<usart_cr1_e::DEAT3, 1>,
		Field<usart_cr1_e::DEAT4, 1>,
		Field<usart_cr1_e::RTOIE, 1>,
		Field<usart_cr1_e::EOBIE, 1>,
		Field<usart_cr1_e::M1, 1>,
		Field<usart_cr1_e::FIFOEN, 1>,
		Field<usart_cr1_e::TXFEIE, 1>,
		Field<usart_cr1_e::RXFFIE, 1>
	>;

	enum class usart_cr2_e
	{
		SLVEN,
		res_1,
		DIS_NSS,
		ADDM7,
		LBDL,
		LBDIE,
		res_7,
		LBCL,
		CPHA,
		CPOL,
		CLKEN,
		STOP,
		LINEN,
		SWAP,
		RXINV,
		TXINV,
		TAINV,
		MSBFIRST,
		ABREN,
		ABRMOD0,
		ABRMOD1,
		RTOEN,
		ADD0_3,
		ADD4_7,
	};

	using usart_cr2_t = Bit32<
		Field<usart_cr2_e::SLVEN, 1>,
		Field<usart_cr2_e::res_1, 2>,
		Field<usart_cr2_e::DIS_NSS, 1>,
		Field<usart_cr2_e::ADDM7, 1>,
		Field<usart_cr2_e::LBDL, 1>,
		Field<usart_cr2_e::LBDIE, 1>,
		Field<usart_cr2_e::res_7, 1>,
		Field<usart_cr2_e::LBCL, 1>,
		Field<usart_cr2_e::CPHA, 1>,
		Field<usart_cr2_e::CPOL, 1>,
		Field<usart_cr2_e::CLKEN, 1>,
		Field<usart_cr2_e::STOP, 2>,
		Field<usart_cr2_e::LINEN, 1>,
		Field<usart_cr2_e::SWAP, 1>,
		Field<usart_cr2_e::RXINV, 1>,
		Field<usart_cr2_e::TXINV, 1>,
		Field<usart_cr2_e::TAINV, 1>,
		Field<usart_cr2_e::MSBFIRST, 1>,
		Field<usart_cr2_e::ABREN, 1>,
		Field<usart_cr2_e::ABRMOD0, 1>,
		Field<usart_cr2_e::ABRMOD1, 1>,
		Field<usart_cr2_e::RTOEN, 1>,
		Field<usart_cr2_e::ADD0_3, 4>,
		Field<usart_cr2_e::ADD4_7, 4>
	>;

	enum class usart_cr3_e
	{
		EIE,
		IREN,
		IRLP,
		HDSEL,
		NACK,
		SCEN,
		DMAR,
		DMAT,
		RTSE,
		CTSE,
		CTSIE,
		ONEBIT,
		OVRDIS,
		DDRE,
		DEM,
		DEP,
		res_16,
		SCARCNT,
		WUS,
		WUFIE,
		TXFTIE,
		TCBGTIE,
		RXFTCFG,
		RXFTIE,
		TXFTCFG,
	};

	using usart_cr3_t = Bit32<
		Field<usart_cr3_e::EIE, 1>,
		Field<usart_cr3_e::IREN, 1>,
		Field<usart_cr3_e::IRLP, 1>,
		Field<usart_cr3_e::HDSEL, 1>,
		Field<usart_cr3_e::NACK, 1>,
		Field<usart_cr3_e::SCEN, 1>,
		Field<usart_cr3_e::DMAR, 1>,
		Field<usart_cr3_e::DMAT, 1>,
		Field<usart_cr3_e::RTSE, 1>,
		Field<usart_cr3_e::CTSE, 1>,
		Field<usart_cr3_e::CTSIE, 1>,
		Field<usart_cr3_e::ONEBIT, 1>,
		Field<usart_cr3_e::OVRDIS, 1>,
		Field<usart_cr3_e::DDRE, 1>,
		Field<usart_cr3_e::DEM, 1>,
		Field<usart_cr3_e::DEP, 1>,
		Field<usart_cr3_e::res_16, 1>,
		Field<usart_cr3_e::SCARCNT, 3>,
		Field<usart_cr3_e::WUS, 2>,
		Field<usart_cr3_e::WUFIE, 1>,
		Field<usart_cr3_e::TXFTIE, 1>,
		Field<usart_cr3_e::TCBGTIE, 1>,
		Field<usart_cr3_e::RXFTCFG, 3>,
		Field<usart_cr3_e::RXFTIE, 1>,
		Field<usart_cr3_e::TXFTCFG, 3>
	>;

	enum class usart_brr_e
	{
		BRR_0_3,
		BRR_4_15,
		res_16,
	};

	using usart_brr_t = Bit32<
		Field<usart_brr_e::BRR_0_3, 4>,
		Field<usart_brr_e::BRR_4_15, 12>,
		Field<usart_brr_e::res_16, 16>
	>;

	enum class usart_gtpr_e
	{
		PSC,
		GT,
		res_16,
	};

	using usart_gtpr_t = Bit32<
		Field<usart_gtpr_e::PSC, 8>,
		Field<usart_gtpr_e::GT, 8>,
		Field<usart_gtpr_e::res_16, 16>
	>;

	enum class usart_rtor_e
	{
		RTO,
		BLEN,
	};

	using usart_rtor_t = Bit32<
		Field<usart_rtor_e::RTO, 24>,
		Field<usart_rtor_e::BLEN, 8>
	>;

	enum class usart_rqr_e
	{
		ABRRQ,
		SBKRQ,
		MMRQ,
		RXFRQ,
		TXFRQ,
		res_5,
	};

	using usart_rqr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<usart_rqr_e::ABRRQ, 1>,
		Field<usart_rqr_e::SBKRQ, 1>,
		Field<usart_rqr_e::MMRQ, 1>,
		Field<usart_rqr_e::RXFRQ, 1>,
		Field<usart_rqr_e::TXFRQ, 1>,
		Field<usart_rqr_e::res_5, 27>
	>;

	enum class usart_isr_e
	{
		PE,
		FE,
		NF,
		ORE,
		IDLE,
		RXNE,
		TC,
		TXFNF,
		LBDF,
		CTSIF,
		CTS,
		RTOF,
		EOBF,
		UDR,
		ABRE,
		ABRF,
		BUSY,
		CMF,
		SBKF,
		RWU,
		WUF,
		TEACK,
		REACK,
		TXFE,
		RXFF,
		TCBGT,
		RXFT,
		TXFT,
		res_28,
	};

	using usart_isr_t = Bit32<
		Field<usart_isr_e::PE, 1>,
		Field<usart_isr_e::FE, 1>,
		Field<usart_isr_e::NF, 1>,
		Field<usart_isr_e::ORE, 1>,
		Field<usart_isr_e::IDLE, 1>,
		Field<usart_isr_e::RXNE, 1>,
		Field<usart_isr_e::TC, 1>,
		Field<usart_isr_e::TXFNF, 1>,
		Field<usart_isr_e::LBDF, 1>,
		Field<usart_isr_e::CTSIF, 1>,
		Field<usart_isr_e::CTS, 1>,
		Field<usart_isr_e::RTOF, 1>,
		Field<usart_isr_e::EOBF, 1>,
		Field<usart_isr_e::UDR, 1>,
		Field<usart_isr_e::ABRE, 1>,
		Field<usart_isr_e::ABRF, 1>,
		Field<usart_isr_e::BUSY, 1>,
		Field<usart_isr_e::CMF, 1>,
		Field<usart_isr_e::SBKF, 1>,
		Field<usart_isr_e::RWU, 1>,
		Field<usart_isr_e::WUF, 1>,
		Field<usart_isr_e::TEACK, 1>,
		Field<usart_isr_e::REACK, 1>,
		Field<usart_isr_e::TXFE, 1>,
		Field<usart_isr_e::RXFF, 1>,
		Field<usart_isr_e::TCBGT, 1>,
		Field<usart_isr_e::RXFT, 1>,
		Field<usart_isr_e::TXFT, 1>,
		Field<usart_isr_e::res_28, 4>
	>;

	enum class usart_icr_e
	{
		PECF,
		FECF,
		NCF,
		ORECF,
		IDLECF,
		TXFECF,
		TCCF,
		TCBGTC,
		LBDCF,
		CTSCF,
		res_10,
		RTOCF,
		EOBCF,
		UDRCF,
		res_14,
		CMCF,
		res_18,
		WUCF,
		res_21,
	};

	using usart_icr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<usart_icr_e::PECF, 1>,
		Field<usart_icr_e::FECF, 1>,
		Field<usart_icr_e::NCF, 1>,
		Field<usart_icr_e::ORECF, 1>,
		Field<usart_icr_e::IDLECF, 1>,
		Field<usart_icr_e::TXFECF, 1>,
		Field<usart_icr_e::TCCF, 1>,
		Field<usart_icr_e::TCBGTC, 1>,
		Field<usart_icr_e::LBDCF, 1>,
		Field<usart_icr_e::CTSCF, 1>,
		Field<usart_icr_e::res_10, 1>,
		Field<usart_icr_e::RTOCF, 1>,
		Field<usart_icr_e::EOBCF, 1>,
		Field<usart_icr_e::UDRCF, 1>,
		Field<usart_icr_e::res_14, 3>,
		Field<usart_icr_e::CMCF, 1>,
		Field<usart_icr_e::res_18, 2>,
		Field<usart_icr_e::WUCF, 1>,
		Field<usart_icr_e::res_21, 11>
	>;

	enum class usart_rdr_e
	{
		RDR,
		res_9,
	};

	using usart_rdr_t = Bit32<
		Field<usart_rdr_e::RDR, 9>,
		Field<usart_rdr_e::res_9, 23>
	>;

	enum class usart_tdr_e
	{
		TDR,
		res_9,
	};

	using usart_tdr_t = Bit32<
		Field<usart_tdr_e::TDR, 9>,
		Field<usart_tdr_e::res_9, 23>
	>;

	enum class usart_presc_e
	{
		PRESCALER,
		res_4,
	};

	using usart_presc_t = Bit32<
		Field<usart_presc_e::PRESCALER, 4>,
		Field<usart_presc_e::res_4, 28>
	>;

	struct usart_t
	{
		usart_cr1_t CR1;
		usart_cr2_t CR2;
		usart_cr3_t CR3;
		uint32_t BRR;
		usart_gtpr_t GTPR;
		usart_rtor_t RTOR;
		usart_rqr_t RQR;
		usart_isr_t ISR;
		usart_icr_t ICR;
		uint32_t RDR;
		uint32_t TDR;
		usart_presc_t PRESC;
	};

	static constexpr uintptr_t _USART_1 = 0x40011000ULL;
	static constexpr uintptr_t _USART_2 = 0x40004400ULL;
	static constexpr uintptr_t _USART_3 = 0x40004800ULL;
	static constexpr uintptr_t _UART_4 = 0x40004C00ULL;
	static constexpr uintptr_t _UART_5 = 0x40005000ULL;
	static constexpr uintptr_t _USART_6 = 0x40011400ULL;
	static constexpr uintptr_t _UART_7 = 0x40007800ULL;
	static constexpr uintptr_t _UART_8 = 0x40007C00ULL;
	static volatile usart_t* const USART_1 = reinterpret_cast<volatile usart_t*>(_USART_1);
	static volatile usart_t* const USART_2 = reinterpret_cast<volatile usart_t*>(_USART_2);
	static volatile usart_t* const USART_3 = reinterpret_cast<volatile usart_t*>(_USART_3);
	static volatile usart_t* const UART_4 = reinterpret_cast<volatile usart_t*>(_UART_4);
	static volatile usart_t* const UART_5 = reinterpret_cast<volatile usart_t*>(_UART_5);
	static volatile usart_t* const USART_6 = reinterpret_cast<volatile usart_t*>(_USART_6);
	static volatile usart_t* const UART_7 = reinterpret_cast<volatile usart_t*>(_UART_7);
	static volatile usart_t* const UART_8 = reinterpret_cast<volatile usart_t*>(_UART_8);
}
