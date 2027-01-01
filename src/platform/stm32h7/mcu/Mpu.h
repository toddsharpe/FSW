#pragma once

#include "core/BitFields.h"
#include "platform/stm32h7/mcu/Stm32h7.h"

namespace Stm32
{
	enum class mpu_ctrl_e
	{
		ENABLE,

		HFNMIENA,

		PRIVDEFENA,
	};

	using mpu_ctrl_t = Bit32<
		Field<mpu_ctrl_e::ENABLE, 1>,
		Field<mpu_ctrl_e::HFNMIENA, 1>,
		Field<mpu_ctrl_e::PRIVDEFENA, 1>,
		ReservedField<29>
	>;

	enum class mpu_rnr_e
	{
		REGION,
	};

	using mpu_rnr_t = Bit32<
		Field<mpu_rnr_e::REGION, 8>,
		ReservedField<24>
	>;

	enum class mpu_rbar_e
	{
		REGION,

		VALID,

		ADDR,
	};

	using mpu_rbar_t = Bit32<
		Field<mpu_rbar_e::REGION, 4>,
		Field<mpu_rbar_e::VALID, 1>,
		Field<mpu_rbar_e::ADDR, 27>
	>;

	enum class mpu_rasr_e
	{
		ENABLE,

		SIZE,

		SRD,

		B,

		C,

		S,

		TEX,

		AP,

		XN,
	};

	using mpu_rasr_t = Bit32<
		Field<mpu_rasr_e::ENABLE, 1>,
		Field<mpu_rasr_e::SIZE, 5>,
		ReservedField<2>,
		Field<mpu_rasr_e::SRD, 8>,
		Field<mpu_rasr_e::B, 1>,
		Field<mpu_rasr_e::C, 1>,
		Field<mpu_rasr_e::S, 1>,
		Field<mpu_rasr_e::TEX, 3>,
		ReservedField<2>,
		Field<mpu_rasr_e::AP, 3>,
		ReservedField<1>,
		Field<mpu_rasr_e::XN, 1>,
		ReservedField<3>
	>;

	struct mpu_t
	{
		uint32_t TYPE;

		mpu_ctrl_t CTRL;

		mpu_rnr_t RNR;

		mpu_rbar_t RBAR;

		mpu_rasr_t RASR;
	};

	static constexpr uintptr_t _MPU = 0xE000ED90ULL;

	static volatile mpu_t* const MPU = reinterpret_cast<volatile mpu_t*>(_MPU);

	static constexpr uint32_t DMA_MEMORY_BASE = 0x30020000;

	static constexpr uint32_t DMA_MEMORY_SIZE = 128 * 1024;

	static constexpr uint32_t SYSTEM_MEMORY_BASE = 0x1FF00000;

	static constexpr uint32_t SYSTEM_MEMORY_SIZE = 512 * 1024;

	#define STM32_DMA_MEMORY __attribute__((section(".sram2")))

	class Mpu
	{
	public:
		static constexpr uint8_t REGIONS = 16;

		static void Enable()
		{
			__DMB();
			MPU->CTRL.Set<mpu_ctrl_e::PRIVDEFENA, mpu_ctrl_e::HFNMIENA, mpu_ctrl_e::ENABLE>();
			__DSB();
			__ISB();
		}
	};

	template <uint32_t T_start, uint32_t T_length, uint8_t T_region = 0>
	class MpuRegion
	{
		static_assert(T_length >= 32 && (T_length & (T_length - 1)) == 0, "a region is a power of two of at least 32 bytes");
		static_assert(T_start % T_length == 0, "a region is aligned to its own size");
		static_assert(T_region < Mpu::REGIONS, "the Cortex-M7 has sixteen regions");

		static constexpr uint32_t size_field()
		{
			uint32_t bits = 0;
			for (uint32_t n = T_length; n > 1; n >>= 1)
				bits++;
			return bits - 1;
		}

		static void mark(const uint32_t tex, const uint32_t ap)
		{
			MPU->RNR = mpu_rnr_t::Build(mpu_rnr_t::value_t<mpu_rnr_e::REGION>(T_region));
			MPU->RBAR = mpu_rbar_t::Build(
				mpu_rbar_t::value_t<mpu_rbar_e::ADDR>(T_start >> 5),
				mpu_rbar_t::value_t<mpu_rbar_e::VALID>(0),
				mpu_rbar_t::value_t<mpu_rbar_e::REGION>(0));

			MPU->RASR = mpu_rasr_t::Build(
				mpu_rasr_t::value_t<mpu_rasr_e::XN>(1),
				mpu_rasr_t::value_t<mpu_rasr_e::AP>(ap),
				mpu_rasr_t::value_t<mpu_rasr_e::TEX>(tex),
				mpu_rasr_t::value_t<mpu_rasr_e::S>(1),
				mpu_rasr_t::value_t<mpu_rasr_e::C>(0),
				mpu_rasr_t::value_t<mpu_rasr_e::B>(0),
				mpu_rasr_t::value_t<mpu_rasr_e::SRD>(0),
				mpu_rasr_t::value_t<mpu_rasr_e::SIZE>(size_field()),
				mpu_rasr_t::value_t<mpu_rasr_e::ENABLE>(1));
		}

	public:
		//Normal memory that is never cached, for what a DMA or the other core also uses
		static void MarkUncached()
		{
			mark(1, 3);
		}

		//Strongly ordered and read-only, so the core reads it only when the program does
		static void MarkUnspeculated()
		{
			mark(0, 5);
		}
	};
}
