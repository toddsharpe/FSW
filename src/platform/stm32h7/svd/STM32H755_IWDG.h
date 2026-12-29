#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class iwdg_kr_e
	{
		KEY,
	};

	using iwdg_kr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		Field<iwdg_kr_e::KEY, 16>,
		ReservedField<16>
	>;

	enum class iwdg_pr_e
	{
		PR,
	};

	using iwdg_pr_t = Bit32<
		Field<iwdg_pr_e::PR, 3>,
		ReservedField<29>
	>;

	enum class iwdg_rlr_e
	{
		RL,
	};

	using iwdg_rlr_t = Bit32<
		Field<iwdg_rlr_e::RL, 12>,
		ReservedField<20>
	>;

	enum class iwdg_sr_e
	{
		PVU,
		RVU,
		WVU,
	};

	using iwdg_sr_t = Bit32<
		Field<iwdg_sr_e::PVU, 1>,
		Field<iwdg_sr_e::RVU, 1>,
		Field<iwdg_sr_e::WVU, 1>,
		ReservedField<29>
	>;

	enum class iwdg_winr_e
	{
		WIN,
	};

	using iwdg_winr_t = Bit32<
		Field<iwdg_winr_e::WIN, 12>,
		ReservedField<20>
	>;

	struct iwdg_t
	{
		iwdg_kr_t KR;
		iwdg_pr_t PR;
		iwdg_rlr_t RLR;
		iwdg_sr_t SR;
		iwdg_winr_t WINR;
	};

	static constexpr uintptr_t _IWDG_1 = 0x58004800ULL;
	static constexpr uintptr_t _IWDG_2 = 0x58004C00ULL;
	static volatile iwdg_t* const IWDG_1 = reinterpret_cast<volatile iwdg_t*>(_IWDG_1);
	static volatile iwdg_t* const IWDG_2 = reinterpret_cast<volatile iwdg_t*>(_IWDG_2);
}
