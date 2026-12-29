#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class dbgmcu_idc_e
	{
		DEV_ID,
		REV_ID,
	};

	using dbgmcu_idc_t = Bit32<
		Field<dbgmcu_idc_e::DEV_ID, 12>,
		ReservedField<4>,
		Field<dbgmcu_idc_e::REV_ID, 16>
	>;

	enum class dbgmcu_cr_e
	{
		DBGSLPD1,
		DBGSTPD1,
		DBGSTBD1,
		DBGSLPD2,
		DBGSTPD2,
		DBGSTBD2,
		DBGSTPD3,
		DBGSTBD3,
		TRACECLKEN,
		D1DBGCKEN,
		D3DBGCKEN,
		TRGOEN,
	};

	using dbgmcu_cr_t = Bit32<
		Field<dbgmcu_cr_e::DBGSLPD1, 1>,
		Field<dbgmcu_cr_e::DBGSTPD1, 1>,
		Field<dbgmcu_cr_e::DBGSTBD1, 1>,
		Field<dbgmcu_cr_e::DBGSLPD2, 1>,
		Field<dbgmcu_cr_e::DBGSTPD2, 1>,
		Field<dbgmcu_cr_e::DBGSTBD2, 1>,
		ReservedField<1>,
		Field<dbgmcu_cr_e::DBGSTPD3, 1>,
		Field<dbgmcu_cr_e::DBGSTBD3, 1>,
		ReservedField<11>,
		Field<dbgmcu_cr_e::TRACECLKEN, 1>,
		Field<dbgmcu_cr_e::D1DBGCKEN, 1>,
		Field<dbgmcu_cr_e::D3DBGCKEN, 1>,
		ReservedField<5>,
		Field<dbgmcu_cr_e::TRGOEN, 1>,
		ReservedField<3>
	>;

	enum class dbgmcu_apb3fz1_e
	{
		WWDG1,
	};

	using dbgmcu_apb3fz1_t = Bit32<
		ReservedField<6>,
		Field<dbgmcu_apb3fz1_e::WWDG1, 1>,
		ReservedField<25>
	>;

	enum class dbgmcu_apb3fz2_e
	{
		WWDG1,
	};

	using dbgmcu_apb3fz2_t = Bit32<
		ReservedField<6>,
		Field<dbgmcu_apb3fz2_e::WWDG1, 1>,
		ReservedField<25>
	>;

	enum class dbgmcu_apb1lfz1_e
	{
		DBG_TIM2,
		DBG_TIM3,
		DBG_TIM4,
		DBG_TIM5,
		DBG_TIM6,
		DBG_TIM7,
		DBG_TIM12,
		DBG_TIM13,
		DBG_TIM14,
		DBG_LPTIM1,
		DBG_WWDG2,
		DBG_I2C1,
		DBG_I2C2,
		DBG_I2C3,
	};

	using dbgmcu_apb1lfz1_t = Bit32<
		Field<dbgmcu_apb1lfz1_e::DBG_TIM2, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM3, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM4, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM5, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM6, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM7, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM12, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM13, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_TIM14, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_LPTIM1, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb1lfz1_e::DBG_WWDG2, 1>,
		ReservedField<9>,
		Field<dbgmcu_apb1lfz1_e::DBG_I2C1, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_I2C2, 1>,
		Field<dbgmcu_apb1lfz1_e::DBG_I2C3, 1>,
		ReservedField<8>
	>;

	enum class dbgmcu_apb1lfz2_e
	{
		DBG_TIM2,
		DBG_TIM3,
		DBG_TIM4,
		DBG_TIM5,
		DBG_TIM6,
		DBG_TIM7,
		DBG_TIM12,
		DBG_TIM13,
		DBG_TIM14,
		DBG_LPTIM1,
		DBG_WWDG2,
		DBG_I2C1,
		DBG_I2C2,
		DBG_I2C3,
	};

	using dbgmcu_apb1lfz2_t = Bit32<
		Field<dbgmcu_apb1lfz2_e::DBG_TIM2, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM3, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM4, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM5, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM6, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM7, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM12, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM13, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_TIM14, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_LPTIM1, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb1lfz2_e::DBG_WWDG2, 1>,
		ReservedField<9>,
		Field<dbgmcu_apb1lfz2_e::DBG_I2C1, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_I2C2, 1>,
		Field<dbgmcu_apb1lfz2_e::DBG_I2C3, 1>,
		ReservedField<8>
	>;

	enum class dbgmcu_apb1hfz1_e
	{
		DBG_FDCAN,
	};

	using dbgmcu_apb1hfz1_t = Bit32<
		ReservedField<8>,
		Field<dbgmcu_apb1hfz1_e::DBG_FDCAN, 1>,
		ReservedField<23>
	>;

	enum class dbgmcu_apb1hfz2_e
	{
		DBG_FDCAN,
	};

	using dbgmcu_apb1hfz2_t = Bit32<
		ReservedField<8>,
		Field<dbgmcu_apb1hfz2_e::DBG_FDCAN, 1>,
		ReservedField<23>
	>;

	enum class dbgmcu_apb2fz1_e
	{
		DBG_TIM1,
		DBG_TIM8,
		DBG_TIM15,
		DBG_TIM16,
		DBG_TIM17,
		DBG_HRTIM,
	};

	using dbgmcu_apb2fz1_t = Bit32<
		Field<dbgmcu_apb2fz1_e::DBG_TIM1, 1>,
		Field<dbgmcu_apb2fz1_e::DBG_TIM8, 1>,
		ReservedField<14>,
		Field<dbgmcu_apb2fz1_e::DBG_TIM15, 1>,
		Field<dbgmcu_apb2fz1_e::DBG_TIM16, 1>,
		Field<dbgmcu_apb2fz1_e::DBG_TIM17, 1>,
		ReservedField<10>,
		Field<dbgmcu_apb2fz1_e::DBG_HRTIM, 1>,
		ReservedField<2>
	>;

	enum class dbgmcu_apb2fz2_e
	{
		DBG_TIM1,
		DBG_TIM8,
		DBG_TIM15,
		DBG_TIM16,
		DBG_TIM17,
		DBG_HRTIM,
	};

	using dbgmcu_apb2fz2_t = Bit32<
		Field<dbgmcu_apb2fz2_e::DBG_TIM1, 1>,
		Field<dbgmcu_apb2fz2_e::DBG_TIM8, 1>,
		ReservedField<14>,
		Field<dbgmcu_apb2fz2_e::DBG_TIM15, 1>,
		Field<dbgmcu_apb2fz2_e::DBG_TIM16, 1>,
		Field<dbgmcu_apb2fz2_e::DBG_TIM17, 1>,
		ReservedField<10>,
		Field<dbgmcu_apb2fz2_e::DBG_HRTIM, 1>,
		ReservedField<2>
	>;

	enum class dbgmcu_apb4fz1_e
	{
		DBG_I2C4,
		DBG_LPTIM2,
		DBG_LPTIM3,
		DBG_LPTIM4,
		DBG_LPTIM5,
		DBG_RTC,
		DBG_WDGLSD1,
		DBG_WDGLSD2,
	};

	using dbgmcu_apb4fz1_t = Bit32<
		ReservedField<7>,
		Field<dbgmcu_apb4fz1_e::DBG_I2C4, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb4fz1_e::DBG_LPTIM2, 1>,
		Field<dbgmcu_apb4fz1_e::DBG_LPTIM3, 1>,
		Field<dbgmcu_apb4fz1_e::DBG_LPTIM4, 1>,
		Field<dbgmcu_apb4fz1_e::DBG_LPTIM5, 1>,
		ReservedField<3>,
		Field<dbgmcu_apb4fz1_e::DBG_RTC, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb4fz1_e::DBG_WDGLSD1, 1>,
		Field<dbgmcu_apb4fz1_e::DBG_WDGLSD2, 1>,
		ReservedField<12>
	>;

	enum class dbgmcu_apb4fz2_e
	{
		DBG_I2C4,
		DBG_LPTIM2,
		DBG_LPTIM3,
		DBG_LPTIM4,
		DBG_LPTIM5,
		DBG_RTC,
		DBG_WDGLSD1,
		DBG_WDGLSD2,
	};

	using dbgmcu_apb4fz2_t = Bit32<
		ReservedField<7>,
		Field<dbgmcu_apb4fz2_e::DBG_I2C4, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb4fz2_e::DBG_LPTIM2, 1>,
		Field<dbgmcu_apb4fz2_e::DBG_LPTIM3, 1>,
		Field<dbgmcu_apb4fz2_e::DBG_LPTIM4, 1>,
		Field<dbgmcu_apb4fz2_e::DBG_LPTIM5, 1>,
		ReservedField<3>,
		Field<dbgmcu_apb4fz2_e::DBG_RTC, 1>,
		ReservedField<1>,
		Field<dbgmcu_apb4fz2_e::DBG_WDGLSD1, 1>,
		Field<dbgmcu_apb4fz2_e::DBG_WDGLSD2, 1>,
		ReservedField<12>
	>;

	struct dbgmcu_t
	{
		dbgmcu_idc_t IDC;
		dbgmcu_cr_t CR;
		uint32_t reserved_8[11];
		dbgmcu_apb3fz1_t APB3FZ1;
		dbgmcu_apb3fz2_t APB3FZ2;
		dbgmcu_apb1lfz1_t APB1LFZ1;
		dbgmcu_apb1lfz2_t APB1LFZ2;
		dbgmcu_apb1hfz1_t APB1HFZ1;
		dbgmcu_apb1hfz2_t APB1HFZ2;
		dbgmcu_apb2fz1_t APB2FZ1;
		dbgmcu_apb2fz2_t APB2FZ2;
		dbgmcu_apb4fz1_t APB4FZ1;
		dbgmcu_apb4fz2_t APB4FZ2;
	};

	static constexpr uintptr_t _DBGMCU = 0x5C001000ULL;
	static volatile dbgmcu_t* const DBGMCU = reinterpret_cast<volatile dbgmcu_t*>(_DBGMCU);
}
