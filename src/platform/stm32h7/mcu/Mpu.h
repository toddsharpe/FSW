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

	//What each means with C and B at 0, as MpuRegion leaves them
	enum class mpu_tex_t
	{
		STRONGLY_ORDERED = 0b000,

		NORMAL_UNCACHED = 0b001,

		DEVICE = 0b010,
	};

	//PRIV is privileged code, which all of ours is, and USER the rest
	enum class mpu_ap_t
	{
		NO_ACCESS = 0b000,

		PRIV_RW = 0b001,

		PRIV_RW_USER_RO = 0b010,

		ALL_RW = 0b011,

		PRIV_RO = 0b101,

		ALL_RO = 0b110,
	};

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

		static void mark(const mpu_tex_t tex, const mpu_ap_t ap)
		{
			MPU->RNR = mpu_rnr_t::Build(mpu_rnr_t::value_t<mpu_rnr_e::REGION>(T_region));
			MPU->RBAR = mpu_rbar_t::Build(
				mpu_rbar_t::value_t<mpu_rbar_e::ADDR>(T_start >> 5),
				mpu_rbar_t::value_t<mpu_rbar_e::VALID>(0),
				mpu_rbar_t::value_t<mpu_rbar_e::REGION>(0));

			MPU->RASR = mpu_rasr_t::Build(
				mpu_rasr_t::value_t<mpu_rasr_e::XN>(1),
				mpu_rasr_t::value_t<mpu_rasr_e::AP>(static_cast<uint32_t>(ap)),
				mpu_rasr_t::value_t<mpu_rasr_e::TEX>(static_cast<uint32_t>(tex)),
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
			mark(mpu_tex_t::NORMAL_UNCACHED, mpu_ap_t::ALL_RW);
		}

		//Strongly ordered and read-only, so the core reads it only when the program does
		static void MarkUnspeculated()
		{
			mark(mpu_tex_t::STRONGLY_ORDERED, mpu_ap_t::PRIV_RO);
		}
	};
}
