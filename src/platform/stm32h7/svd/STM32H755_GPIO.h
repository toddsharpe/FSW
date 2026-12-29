#pragma once
#include "core/BitFields.h"
#include "core/BitArray.h"

namespace Stm32
{
	using gpio_moder_t = BitArray<uint32_t, 2>;

	using gpio_otyper_t = BitArray<uint32_t>;

	using gpio_ospeedr_t = BitArray<uint32_t, 2>;

	using gpio_pupdr_t = BitArray<uint32_t, 2>;

	using gpio_idr_t = BitArray<uint32_t>;

	using gpio_odr_t = BitArray<uint32_t>;

	using gpio_bsrr_t = BitArray<uint32_t, 1, register_access_t::WRITE_ONLY>;

	using gpio_lckr_t = BitArray<uint32_t>;

	using gpio_afr_t = BitArray<uint32_t, 4>;

	struct gpio_t
	{
		gpio_moder_t MODER;
		gpio_otyper_t OTYPER;
		gpio_ospeedr_t OSPEEDR;
		gpio_pupdr_t PUPDR;
		gpio_idr_t IDR;
		gpio_odr_t ODR;
		gpio_bsrr_t BSRR;
		gpio_lckr_t LCKR;
		gpio_afr_t AFRL;
		gpio_afr_t AFRH;
	};

	static constexpr uintptr_t _GPIOA = 0x58020000ULL;
	static constexpr uintptr_t _GPIOB = 0x58020400ULL;
	static constexpr uintptr_t _GPIOC = 0x58020800ULL;
	static constexpr uintptr_t _GPIOD = 0x58020C00ULL;
	static constexpr uintptr_t _GPIOE = 0x58021000ULL;
	static constexpr uintptr_t _GPIOF = 0x58021400ULL;
	static constexpr uintptr_t _GPIOG = 0x58021800ULL;
	static constexpr uintptr_t _GPIOH = 0x58021C00ULL;
	static constexpr uintptr_t _GPIOI = 0x58022000ULL;
	static constexpr uintptr_t _GPIOJ = 0x58022400ULL;
	static constexpr uintptr_t _GPIOK = 0x58022800ULL;
	static volatile gpio_t* const GPIOA = reinterpret_cast<volatile gpio_t*>(_GPIOA);
	static volatile gpio_t* const GPIOB = reinterpret_cast<volatile gpio_t*>(_GPIOB);
	static volatile gpio_t* const GPIOC = reinterpret_cast<volatile gpio_t*>(_GPIOC);
	static volatile gpio_t* const GPIOD = reinterpret_cast<volatile gpio_t*>(_GPIOD);
	static volatile gpio_t* const GPIOE = reinterpret_cast<volatile gpio_t*>(_GPIOE);
	static volatile gpio_t* const GPIOF = reinterpret_cast<volatile gpio_t*>(_GPIOF);
	static volatile gpio_t* const GPIOG = reinterpret_cast<volatile gpio_t*>(_GPIOG);
	static volatile gpio_t* const GPIOH = reinterpret_cast<volatile gpio_t*>(_GPIOH);
	static volatile gpio_t* const GPIOI = reinterpret_cast<volatile gpio_t*>(_GPIOI);
	static volatile gpio_t* const GPIOJ = reinterpret_cast<volatile gpio_t*>(_GPIOJ);
	static volatile gpio_t* const GPIOK = reinterpret_cast<volatile gpio_t*>(_GPIOK);
}
