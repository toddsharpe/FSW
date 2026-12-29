#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class syscfg_pmcr_e
	{
		I2C1FMP,
		I2C2FMP,
		I2C3FMP,
		I2C4FMP,
		PB6FMP,
		PB7FMP,
		PB8FMP,
		PB9FMP,
		BOOSTE,
		BOOSTVDDSEL,
		EPIS,
		PA0SO,
		PA1SO,
		PC2SO,
		PC3SO,
	};

	using syscfg_pmcr_t = Bit32<
		Field<syscfg_pmcr_e::I2C1FMP, 1>,
		Field<syscfg_pmcr_e::I2C2FMP, 1>,
		Field<syscfg_pmcr_e::I2C3FMP, 1>,
		Field<syscfg_pmcr_e::I2C4FMP, 1>,
		Field<syscfg_pmcr_e::PB6FMP, 1>,
		Field<syscfg_pmcr_e::PB7FMP, 1>,
		Field<syscfg_pmcr_e::PB8FMP, 1>,
		Field<syscfg_pmcr_e::PB9FMP, 1>,
		Field<syscfg_pmcr_e::BOOSTE, 1>,
		Field<syscfg_pmcr_e::BOOSTVDDSEL, 1>,
		ReservedField<11>,
		Field<syscfg_pmcr_e::EPIS, 3>,
		Field<syscfg_pmcr_e::PA0SO, 1>,
		Field<syscfg_pmcr_e::PA1SO, 1>,
		Field<syscfg_pmcr_e::PC2SO, 1>,
		Field<syscfg_pmcr_e::PC3SO, 1>,
		ReservedField<4>
	>;

	enum class syscfg_exticr1_e
	{
		EXTI0,
		EXTI1,
		EXTI2,
		EXTI3,
	};

	using syscfg_exticr1_t = Bit32<
		Field<syscfg_exticr1_e::EXTI0, 4>,
		Field<syscfg_exticr1_e::EXTI1, 4>,
		Field<syscfg_exticr1_e::EXTI2, 4>,
		Field<syscfg_exticr1_e::EXTI3, 4>,
		ReservedField<16>
	>;

	enum class syscfg_exticr2_e
	{
		EXTI4,
		EXTI5,
		EXTI6,
		EXTI7,
	};

	using syscfg_exticr2_t = Bit32<
		Field<syscfg_exticr2_e::EXTI4, 4>,
		Field<syscfg_exticr2_e::EXTI5, 4>,
		Field<syscfg_exticr2_e::EXTI6, 4>,
		Field<syscfg_exticr2_e::EXTI7, 4>,
		ReservedField<16>
	>;

	enum class syscfg_exticr3_e
	{
		EXTI8,
		EXTI9,
		EXTI10,
		EXTI11,
	};

	using syscfg_exticr3_t = Bit32<
		Field<syscfg_exticr3_e::EXTI8, 4>,
		Field<syscfg_exticr3_e::EXTI9, 4>,
		Field<syscfg_exticr3_e::EXTI10, 4>,
		Field<syscfg_exticr3_e::EXTI11, 4>,
		ReservedField<16>
	>;

	enum class syscfg_exticr4_e
	{
		EXTI12,
		EXTI13,
		EXTI14,
		EXTI15,
	};

	using syscfg_exticr4_t = Bit32<
		Field<syscfg_exticr4_e::EXTI12, 4>,
		Field<syscfg_exticr4_e::EXTI13, 4>,
		Field<syscfg_exticr4_e::EXTI14, 4>,
		Field<syscfg_exticr4_e::EXTI15, 4>,
		ReservedField<16>
	>;

	enum class syscfg_cfgr_e
	{
		CM4L,
		PVDL,
		FLASHL,
		CM7L,
		BKRAML,
		SRAM4L,
		SRAM3L,
		SRAM2L,
		SRAM1L,
		DTCML,
		ITCML,
		AXISRAML,
	};

	using syscfg_cfgr_t = Bit32<
		Field<syscfg_cfgr_e::CM4L, 1>,
		ReservedField<1>,
		Field<syscfg_cfgr_e::PVDL, 1>,
		Field<syscfg_cfgr_e::FLASHL, 1>,
		ReservedField<2>,
		Field<syscfg_cfgr_e::CM7L, 1>,
		Field<syscfg_cfgr_e::BKRAML, 1>,
		ReservedField<1>,
		Field<syscfg_cfgr_e::SRAM4L, 1>,
		Field<syscfg_cfgr_e::SRAM3L, 1>,
		Field<syscfg_cfgr_e::SRAM2L, 1>,
		Field<syscfg_cfgr_e::SRAM1L, 1>,
		Field<syscfg_cfgr_e::DTCML, 1>,
		Field<syscfg_cfgr_e::ITCML, 1>,
		Field<syscfg_cfgr_e::AXISRAML, 1>,
		ReservedField<16>
	>;

	enum class syscfg_cccsr_e
	{
		EN,
		CS,
		READY,
		HSLV,
	};

	using syscfg_cccsr_t = Bit32<
		Field<syscfg_cccsr_e::EN, 1>,
		Field<syscfg_cccsr_e::CS, 1>,
		ReservedField<6>,
		Field<syscfg_cccsr_e::READY, 1>,
		ReservedField<7>,
		Field<syscfg_cccsr_e::HSLV, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ccvr_e
	{
		NCV,
		PCV,
	};

	using syscfg_ccvr_t = Bit32<
		Field<syscfg_ccvr_e::NCV, 4>,
		Field<syscfg_ccvr_e::PCV, 4>,
		ReservedField<24>
	>;

	enum class syscfg_cccr_e
	{
		NCC,
		PCC,
	};

	using syscfg_cccr_t = Bit32<
		Field<syscfg_cccr_e::NCC, 4>,
		Field<syscfg_cccr_e::PCC, 4>,
		ReservedField<24>
	>;

	enum class syscfg_pwrcr_e
	{
		ODEN,
	};

	using syscfg_pwrcr_t = Bit32<
		Field<syscfg_pwrcr_e::ODEN, 1>,
		ReservedField<31>
	>;

	enum class syscfg_pkgr_e
	{
		PKG,
	};

	using syscfg_pkgr_t = Bit32<
		Field<syscfg_pkgr_e::PKG, 4>,
		ReservedField<28>
	>;

	enum class syscfg_ur0_e
	{
		BKS,
		RDP,
	};

	using syscfg_ur0_t = Bit32<
		Field<syscfg_ur0_e::BKS, 1>,
		ReservedField<15>,
		Field<syscfg_ur0_e::RDP, 8>,
		ReservedField<8>
	>;

	enum class syscfg_ur1_e
	{
		BCM4,
		BCM7,
	};

	using syscfg_ur1_t = Bit32<
		Field<syscfg_ur1_e::BCM4, 1>,
		ReservedField<15>,
		Field<syscfg_ur1_e::BCM7, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur2_e
	{
		BORH,
		BCM7_ADD0,
	};

	using syscfg_ur2_t = Bit32<
		Field<syscfg_ur2_e::BORH, 2>,
		ReservedField<14>,
		Field<syscfg_ur2_e::BCM7_ADD0, 16>
	>;

	enum class syscfg_ur3_e
	{
		BCM7_ADD1,
		BCM4_ADD0,
	};

	using syscfg_ur3_t = Bit32<
		Field<syscfg_ur3_e::BCM7_ADD1, 16>,
		Field<syscfg_ur3_e::BCM4_ADD0, 16>
	>;

	enum class syscfg_ur4_e
	{
		BCM4_ADD1,
		MEPAD_1,
	};

	using syscfg_ur4_t = Bit32<
		Field<syscfg_ur4_e::BCM4_ADD1, 16>,
		Field<syscfg_ur4_e::MEPAD_1, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur5_e
	{
		MESAD_1,
		WRPS_1,
	};

	using syscfg_ur5_t = Bit32<
		Field<syscfg_ur5_e::MESAD_1, 1>,
		ReservedField<15>,
		Field<syscfg_ur5_e::WRPS_1, 8>,
		ReservedField<8>
	>;

	enum class syscfg_ur6_e
	{
		PA_BEG_1,
		PA_END_1,
	};

	using syscfg_ur6_t = Bit32<
		Field<syscfg_ur6_e::PA_BEG_1, 12>,
		ReservedField<4>,
		Field<syscfg_ur6_e::PA_END_1, 12>,
		ReservedField<4>
	>;

	enum class syscfg_ur7_e
	{
		SA_BEG_1,
		SA_END_1,
	};

	using syscfg_ur7_t = Bit32<
		Field<syscfg_ur7_e::SA_BEG_1, 12>,
		ReservedField<4>,
		Field<syscfg_ur7_e::SA_END_1, 12>,
		ReservedField<4>
	>;

	enum class syscfg_ur8_e
	{
		MEPAD_2,
		MESAD_2,
	};

	using syscfg_ur8_t = Bit32<
		Field<syscfg_ur8_e::MEPAD_2, 1>,
		ReservedField<15>,
		Field<syscfg_ur8_e::MESAD_2, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur9_e
	{
		WRPS_2,
		PA_BEG_2,
	};

	using syscfg_ur9_t = Bit32<
		Field<syscfg_ur9_e::WRPS_2, 8>,
		ReservedField<8>,
		Field<syscfg_ur9_e::PA_BEG_2, 12>,
		ReservedField<4>
	>;

	enum class syscfg_ur10_e
	{
		PA_END_2,
		SA_BEG_2,
	};

	using syscfg_ur10_t = Bit32<
		Field<syscfg_ur10_e::PA_END_2, 12>,
		ReservedField<4>,
		Field<syscfg_ur10_e::SA_BEG_2, 12>,
		ReservedField<4>
	>;

	enum class syscfg_ur11_e
	{
		SA_END_2,
		IWDG1M,
	};

	using syscfg_ur11_t = Bit32<
		Field<syscfg_ur11_e::SA_END_2, 12>,
		ReservedField<4>,
		Field<syscfg_ur11_e::IWDG1M, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur12_e
	{
		IWDG2M,
		SECURE,
	};

	using syscfg_ur12_t = Bit32<
		Field<syscfg_ur12_e::IWDG2M, 1>,
		ReservedField<15>,
		Field<syscfg_ur12_e::SECURE, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur13_e
	{
		SDRS,
		D1SBRST,
	};

	using syscfg_ur13_t = Bit32<
		Field<syscfg_ur13_e::SDRS, 2>,
		ReservedField<14>,
		Field<syscfg_ur13_e::D1SBRST, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur14_e
	{
		D1STPRST,
		D2SBRST,
	};

	using syscfg_ur14_t = Bit32<
		Field<syscfg_ur14_e::D1STPRST, 1>,
		ReservedField<15>,
		Field<syscfg_ur14_e::D2SBRST, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur15_e
	{
		D2STPRST,
		FZIWDGSTB,
	};

	using syscfg_ur15_t = Bit32<
		Field<syscfg_ur15_e::D2STPRST, 1>,
		ReservedField<15>,
		Field<syscfg_ur15_e::FZIWDGSTB, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur16_e
	{
		FZIWDGSTP,
		PKP,
	};

	using syscfg_ur16_t = Bit32<
		Field<syscfg_ur16_e::FZIWDGSTP, 1>,
		ReservedField<15>,
		Field<syscfg_ur16_e::PKP, 1>,
		ReservedField<15>
	>;

	enum class syscfg_ur17_e
	{
		IO_HSLV,
	};

	using syscfg_ur17_t = Bit32<
		Field<syscfg_ur17_e::IO_HSLV, 1>,
		ReservedField<31>
	>;

	struct syscfg_t
	{
		uint32_t reserved_0[1];
		syscfg_pmcr_t PMCR;
		syscfg_exticr1_t EXTICR1;
		syscfg_exticr2_t EXTICR2;
		syscfg_exticr3_t EXTICR3;
		syscfg_exticr4_t EXTICR4;
		syscfg_cfgr_t CFGR;
		uint32_t reserved_1C[1];
		syscfg_cccsr_t CCCSR;
		syscfg_ccvr_t CCVR;
		syscfg_cccr_t CCCR;
		syscfg_pwrcr_t PWRCR;
		uint32_t reserved_30[61];
		syscfg_pkgr_t PKGR;
		uint32_t reserved_128[118];
		syscfg_ur0_t UR0;
		syscfg_ur1_t UR1;
		syscfg_ur2_t UR2;
		syscfg_ur3_t UR3;
		syscfg_ur4_t UR4;
		syscfg_ur5_t UR5;
		syscfg_ur6_t UR6;
		syscfg_ur7_t UR7;
		syscfg_ur8_t UR8;
		syscfg_ur9_t UR9;
		syscfg_ur10_t UR10;
		syscfg_ur11_t UR11;
		syscfg_ur12_t UR12;
		syscfg_ur13_t UR13;
		syscfg_ur14_t UR14;
		syscfg_ur15_t UR15;
		syscfg_ur16_t UR16;
		syscfg_ur17_t UR17;
	};

	static constexpr uintptr_t _SYSCFG = 0x58000400ULL;
	static volatile syscfg_t* const SYSCFG = reinterpret_cast<volatile syscfg_t*>(_SYSCFG);
}
