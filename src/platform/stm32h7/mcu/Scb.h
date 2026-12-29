#pragma once

#include "core/BitFields.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include <cstddef>
#include <cstdint>

namespace Stm32
{
	enum class scb_ccr_e
	{
		NONBASETHRDENA,

		USERSETMPEND,

		UNALIGN_TRP,

		DIV_0_TRP,

		BFHFNMIGN,

		STKALIGN,

		DC,

		IC,

		BP,
	};

	using scb_ccr_t = Bit32<
		Field<scb_ccr_e::NONBASETHRDENA, 1>,
		Field<scb_ccr_e::USERSETMPEND, 1>,
		ReservedField<1>,
		Field<scb_ccr_e::UNALIGN_TRP, 1>,
		Field<scb_ccr_e::DIV_0_TRP, 1>,
		ReservedField<3>,
		Field<scb_ccr_e::BFHFNMIGN, 1>,
		Field<scb_ccr_e::STKALIGN, 1>,
		ReservedField<6>,
		Field<scb_ccr_e::DC, 1>,
		Field<scb_ccr_e::IC, 1>,
		Field<scb_ccr_e::BP, 1>,
		ReservedField<13>
	>;

	enum class scb_ccsidr_e
	{
		LINESIZE,

		ASSOCIATIVITY,

		NUMSETS,

		WA,

		RA,

		WB,

		WT,
	};

	using scb_ccsidr_t = Bit32<
		Field<scb_ccsidr_e::LINESIZE, 3>,
		Field<scb_ccsidr_e::ASSOCIATIVITY, 10>,
		Field<scb_ccsidr_e::NUMSETS, 15>,
		Field<scb_ccsidr_e::WA, 1>,
		Field<scb_ccsidr_e::RA, 1>,
		Field<scb_ccsidr_e::WB, 1>,
		Field<scb_ccsidr_e::WT, 1>
	>;

	enum class scb_csselr_e
	{
		IND,

		LEVEL,
	};

	using scb_csselr_t = Bit32<
		Field<scb_csselr_e::IND, 1>,
		Field<scb_csselr_e::LEVEL, 3>,
		ReservedField<28>
	>;

	struct scb_t
	{
		uint32_t reserved_0[2];

		uint32_t VTOR;

		uint32_t AIRCR;

		uint32_t reserved_10;

		scb_ccr_t CCR;

		uint32_t reserved_18[4];

		uint32_t CFSR;

		uint32_t HFSR;

		uint32_t DFSR;

		uint32_t MMFAR;

		uint32_t BFAR;

		uint32_t reserved_3c[17];

		scb_ccsidr_t CCSIDR;

		scb_csselr_t CSSELR;

		uint32_t CPACR;

		uint32_t reserved_8c[113];

		uint32_t ICIALLU;

		uint32_t reserved_254[2];

		uint32_t DCIMVAC;

		uint32_t DCISW;

		uint32_t reserved_264[4];

		uint32_t DCCISW;
	};
	static_assert(offsetof(scb_t, CCR) == 0x14 && offsetof(scb_t, CFSR) == 0x28 && offsetof(scb_t, HFSR) == 0x2C && offsetof(scb_t, CCSIDR) == 0x80
		&& offsetof(scb_t, CPACR) == 0x88 && offsetof(scb_t, ICIALLU) == 0x250 && offsetof(scb_t, DCIMVAC) == 0x25C && offsetof(scb_t, DCISW) == 0x260 && offsetof(scb_t, DCCISW) == 0x274);

	static constexpr uintptr_t _SCB = 0xE000ED00ULL;

	static volatile scb_t* const SCB = reinterpret_cast<volatile scb_t*>(_SCB);

	class Scb
	{
		Scb() = delete;

	public:
		[[noreturn]] static void SystemReset()
		{
			__DSB();
			SCB->AIRCR = (0x5FA << 16) | (SCB->AIRCR & 0x700) | (1 << 2);
			__DSB();
			while (true)
			{
			}
		}
	};
}
