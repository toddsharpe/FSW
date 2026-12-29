#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class ethernet_tdes2_e
	{
		B1L,
		VTIR,
		B2L,
		TTSE,
		IOC,
	};

	using ethernet_tdes2_t = Bit32<
		Field<ethernet_tdes2_e::B1L, 14>,
		Field<ethernet_tdes2_e::VTIR, 2>,
		Field<ethernet_tdes2_e::B2L, 14>,
		Field<ethernet_tdes2_e::TTSE, 1>,
		Field<ethernet_tdes2_e::IOC, 1>
	>;

	enum class ethernet_tdes3_e
	{
		FL,
		LD,
		FD,
		CTXT,
		OWN,
	};

	using ethernet_tdes3_t = Bit32<
		Field<ethernet_tdes3_e::FL, 15>,
		ReservedField<13>,
		Field<ethernet_tdes3_e::LD, 1>,
		Field<ethernet_tdes3_e::FD, 1>,
		Field<ethernet_tdes3_e::CTXT, 1>,
		Field<ethernet_tdes3_e::OWN, 1>
	>;

	enum class ethernet_tdes3_wb_e
	{
		STATUS,
		TTSS,
		LD,
		FD,
		CTXT,
		OWN,
	};

	using ethernet_tdes3_wb_t = Bit32<
		Field<ethernet_tdes3_wb_e::STATUS, 17>,
		Field<ethernet_tdes3_wb_e::TTSS, 1>,
		ReservedField<10>,
		Field<ethernet_tdes3_wb_e::LD, 1>,
		Field<ethernet_tdes3_wb_e::FD, 1>,
		Field<ethernet_tdes3_wb_e::CTXT, 1>,
		Field<ethernet_tdes3_wb_e::OWN, 1>
	>;

	enum class ethernet_rdes3_e
	{
		BUF1V,
		BUF2V,
		IOC,
		OWN,
	};

	using ethernet_rdes3_t = Bit32<
		ReservedField<24>,
		Field<ethernet_rdes3_e::BUF1V, 1>,
		Field<ethernet_rdes3_e::BUF2V, 1>,
		ReservedField<4>,
		Field<ethernet_rdes3_e::IOC, 1>,
		Field<ethernet_rdes3_e::OWN, 1>
	>;

	enum class ethernet_rdes0_wb_e
	{
		OVT,
		IVT,
	};

	using ethernet_rdes0_wb_t = Bit32<
		Field<ethernet_rdes0_wb_e::OVT, 16>,
		Field<ethernet_rdes0_wb_e::IVT, 16>
	>;

	enum class ethernet_rdes1_wb_e
	{
		TSA,
		TD,
		OPC,
	};

	using ethernet_rdes1_wb_t = Bit32<
		ReservedField<14>,
		Field<ethernet_rdes1_wb_e::TSA, 1>,
		Field<ethernet_rdes1_wb_e::TD, 1>,
		Field<ethernet_rdes1_wb_e::OPC, 16>
	>;

	enum class ethernet_rdes2_wb_e
	{
		ARPNR,
		VF,
	};

	using ethernet_rdes2_wb_t = Bit32<
		ReservedField<10>,
		Field<ethernet_rdes2_wb_e::ARPNR, 1>,
		ReservedField<4>,
		Field<ethernet_rdes2_wb_e::VF, 1>,
		ReservedField<16>
	>;

	enum class ethernet_rdes3_wb_e
	{
		PL,
		ES,
		STATUS,
		LD,
		FD,
		CTXT,
		OWN,
	};

	using ethernet_rdes3_wb_t = Bit32<
		Field<ethernet_rdes3_wb_e::PL, 15>,
		Field<ethernet_rdes3_wb_e::ES, 1>,
		Field<ethernet_rdes3_wb_e::STATUS, 12>,
		Field<ethernet_rdes3_wb_e::LD, 1>,
		Field<ethernet_rdes3_wb_e::FD, 1>,
		Field<ethernet_rdes3_wb_e::CTXT, 1>,
		Field<ethernet_rdes3_wb_e::OWN, 1>
	>;

	enum class ethernet_rdes3_ctx_e
	{
		CTXT,
		OWN,
	};

	using ethernet_rdes3_ctx_t = Bit32<
		ReservedField<30>,
		Field<ethernet_rdes3_ctx_e::CTXT, 1>,
		Field<ethernet_rdes3_ctx_e::OWN, 1>
	>;

	union TxDesc
	{
		struct
		{
			uint32_t TDES0;

			uint32_t TDES1;

			ethernet_tdes2_t TDES2;

			ethernet_tdes3_t TDES3;
		} sw = {};

		struct
		{
			uint32_t TDES0;

			uint32_t TDES1;

			uint32_t TDES2;

			ethernet_tdes3_wb_t TDES3;
		} dma;
	};
	static_assert(sizeof(TxDesc) == 4 * sizeof(uint32_t), "Invalid size");

	union RxDesc
	{
		struct
		{
			uint32_t RDES0;

			uint32_t RDES1;

			uint32_t RDES2;

			ethernet_rdes3_t RDES3;
		} sw = {};

		struct
		{
			ethernet_rdes0_wb_t RDES0;

			ethernet_rdes1_wb_t RDES1;

			ethernet_rdes2_wb_t RDES2;

			ethernet_rdes3_wb_t RDES3;
		} dma;

		struct
		{
			uint32_t TimestampLow;

			uint32_t TimestampHigh;

			uint32_t RDES2;

			ethernet_rdes3_ctx_t RDES3;
		} ctx;
	};
	static_assert(sizeof(RxDesc) == 4 * sizeof(uint32_t), "Invalid size");
}
