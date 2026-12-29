#pragma once

#include "platform/stm32h7/svd/STM32H755_GPIO.h"
#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/mcu/RccClock.h"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

namespace Stm32
{
	enum gpio_mode_t : uint8_t
	{
		INPUT = 0b00,

		OUTPUT = 0b01,

		ALTERNATE = 0b10,

		ANALOG = 0b11
	};

	enum gpio_output_t : uint8_t
	{
		PUSH_PULL = 0b0,

		OPEN_DRAIN = 0b1
	};

	enum gpio_pull_t
	{
		NONE = 0b00,

		PULL_UP = 0b01,

		PULL_DOWN = 0b10,

		RESERVED = 0b11
	};

	enum gpio_speed_t
	{
		LOW = 0b00,

		MEDIUM = 0b01,

		HIGH = 0b10,

		VERY_HIGH = 0b11
	};

	using gpio_alt_func_t = uint8_t;

	struct gpio_config_t
	{
		gpio_mode_t mode;

		gpio_output_t output_type;

		gpio_pull_t pull_type;

		gpio_speed_t speed;

		bool init_state;

		gpio_alt_func_t alt_func;
	};

	struct gpio_output_config_t
	{
		gpio_output_t output_type;

		gpio_pull_t pull_type;

		gpio_speed_t speed;
	};

	struct gpio_input_config_t
	{
		gpio_pull_t pull_type;
	};

	static constexpr gpio_output_config_t GPIO_OUTPUT =
	{
		.output_type = gpio_output_t::PUSH_PULL,
		.pull_type = gpio_pull_t::NONE,
		.speed = gpio_speed_t::LOW,
	};

	static constexpr gpio_input_config_t GPIO_INPUT =
	{
		.pull_type = gpio_pull_t::NONE
	};

	static constexpr gpio_input_config_t GPIO_INPUT_PULL_UP =
	{
		.pull_type = gpio_pull_t::PULL_UP
	};

	static constexpr gpio_input_config_t GPIO_INPUT_PULL_DOWN =
	{
		.pull_type = gpio_pull_t::PULL_DOWN
	};

	enum class gpio_port_t
	{
		A,

		B,

		C,

		D,

		E,

		F,

		G,

		H,

		I,

		J,

		K
	};

	using gpio_pin_t = uint8_t;

	static constexpr gpio_pin_t GPIO_PINS = 16;

	struct gpio_pin_setup_t
	{
		gpio_port_t port;

		gpio_pin_t pin;

		gpio_config_t config;
	};

	static constexpr rcc_ahb4enr_e GPIO_CLOCKS[] =
	{
		rcc_ahb4enr_e::GPIOAEN,
		rcc_ahb4enr_e::GPIOBEN,
		rcc_ahb4enr_e::GPIOCEN,
		rcc_ahb4enr_e::GPIODEN,
		rcc_ahb4enr_e::GPIOEEN,
		rcc_ahb4enr_e::GPIOFEN,
		rcc_ahb4enr_e::GPIOGEN,
		rcc_ahb4enr_e::GPIOHEN,
		rcc_ahb4enr_e::GPIOIEN,
		rcc_ahb4enr_e::GPIOJEN,
		rcc_ahb4enr_e::GPIOKEN
	};

	template <gpio_port_t T_port>
	inline volatile gpio_t* GpioRegisters()
	{
		if constexpr (T_port == gpio_port_t::A) return GPIOA;
		else if constexpr (T_port == gpio_port_t::B) return GPIOB;
		else if constexpr (T_port == gpio_port_t::C) return GPIOC;
		else if constexpr (T_port == gpio_port_t::D) return GPIOD;
		else if constexpr (T_port == gpio_port_t::E) return GPIOE;
		else if constexpr (T_port == gpio_port_t::F) return GPIOF;
		else if constexpr (T_port == gpio_port_t::G) return GPIOG;
		else if constexpr (T_port == gpio_port_t::H) return GPIOH;
		else if constexpr (T_port == gpio_port_t::I) return GPIOI;
		else if constexpr (T_port == gpio_port_t::J) return GPIOJ;
		else if constexpr (T_port == gpio_port_t::K) return GPIOK;
		else static_assert(false);
	}

	constexpr uint32_t GpioBsrr(const gpio_pin_t pin, const bool level)
	{
		return level ? (1u << pin) : (1u << (pin + GPIO_PINS));
	}

	static constexpr gpio_output_config_t GPIO_I2C =
	{
		.output_type = gpio_output_t::OPEN_DRAIN,
		.pull_type = gpio_pull_t::PULL_UP,
		.speed = gpio_speed_t::VERY_HIGH,
	};

	static constexpr gpio_output_config_t GPIO_UART =
	{
		.output_type = gpio_output_t::PUSH_PULL,
		.pull_type = gpio_pull_t::NONE,
		.speed = gpio_speed_t::LOW,
	};

	static constexpr gpio_output_config_t GPIO_PWM =
	{
		.output_type = gpio_output_t::PUSH_PULL,
		.pull_type = gpio_pull_t::NONE,
		.speed = gpio_speed_t::LOW,
	};

	static constexpr gpio_output_config_t GPIO_SPI =
	{
		.output_type = gpio_output_t::PUSH_PULL,
		.pull_type = gpio_pull_t::NONE,
		.speed = gpio_speed_t::VERY_HIGH,
	};

	static constexpr gpio_output_config_t GPIO_ETH =
	{
		.output_type = gpio_output_t::PUSH_PULL,
		.pull_type = gpio_pull_t::NONE,
		.speed = gpio_speed_t::VERY_HIGH,
	};

	static constexpr gpio_alt_func_t AF4_I2C1 = 4;

	static constexpr gpio_alt_func_t AF7_UART3 = 7;

	static constexpr gpio_alt_func_t AF7_UART7 = 7;

	static constexpr gpio_alt_func_t AF5_SPI1 = 5;

	static constexpr gpio_alt_func_t AF5_SPI2 = 5;

	static constexpr gpio_alt_func_t AF5_SPI4 = 5;

	static constexpr gpio_alt_func_t AF6_SPI3 = 6;

	static constexpr gpio_alt_func_t AF6_UART4 = 6;

	static constexpr gpio_alt_func_t AF8_UART4 = 8;

	static constexpr gpio_alt_func_t AF8_UART8 = 8;

	static constexpr gpio_alt_func_t AF11_ETH = 11;

	static constexpr gpio_alt_func_t AF14_UART5 = 14;

	static constexpr gpio_alt_func_t AF3_TIM8 = 3;

	static constexpr gpio_alt_func_t AF9_QUADSPI = 9;

	static constexpr gpio_alt_func_t AF10_QUADSPI = 10;

	template <gpio_port_t T_port, gpio_pin_t T_pin>
	class GpioPin
	{
		static_assert(T_pin < GPIO_PINS, "a port has sixteen pins");

		GpioPin() = delete;

	public:
		static constexpr gpio_port_t PORT = T_port;

		static constexpr gpio_pin_t PIN = T_pin;

	protected:
		template <gpio_mode_t T_mode>
		static void init(const gpio_config_t& config)
		{
			EnablePeripheralClock<GPIO_CLOCKS[static_cast<size_t>(T_port)]>(RCC->AHB4ENR);

			volatile gpio_t* const gpio = GpioRegisters<T_port>();
			if constexpr (T_mode == gpio_mode_t::OUTPUT)
				gpio->BSRR = GpioBsrr(T_pin, config.init_state);
			if constexpr (T_mode == gpio_mode_t::OUTPUT || T_mode == gpio_mode_t::ALTERNATE)
			{
				gpio->OTYPER.Set<T_pin>(config.output_type);
				gpio->OSPEEDR.Set<T_pin>(config.speed);
			}
			gpio->PUPDR.Set<T_pin>(config.pull_type);
			if constexpr (T_mode == gpio_mode_t::ALTERNATE && T_pin < gpio_afr_t::COUNT)
				gpio->AFRL.Set<T_pin>(config.alt_func);
			if constexpr (T_mode == gpio_mode_t::ALTERNATE && T_pin >= gpio_afr_t::COUNT)
				gpio->AFRH.Set<T_pin - gpio_afr_t::COUNT>(config.alt_func);
			gpio->MODER.Set<T_pin, static_cast<uint32_t>(T_mode)>();
		}
	};

	template <gpio_port_t T_port, gpio_pin_t T_pin, bool T_active_low = false>
	class OutputPin : public GpioPin<T_port, T_pin>
	{
		using base_t = GpioPin<T_port, T_pin>;
		OutputPin() = delete;

	public:
		static void Init(const bool init = false)
		{
			Init(GPIO_OUTPUT, init);
		}

		static void Init(const gpio_output_config_t& config, const bool init = false)
		{
			base_t::template init<gpio_mode_t::OUTPUT>(Setup(config, init).config);
		}

		static constexpr gpio_pin_setup_t Setup(const bool init = false)
		{
			return Setup(GPIO_OUTPUT, init);
		}

		static constexpr gpio_pin_setup_t Setup(const gpio_output_config_t& config, const bool init = false)
		{
			return
			{
				.port = T_port,
				.pin = T_pin,
				.config =
				{
					.mode = gpio_mode_t::OUTPUT,
					.output_type = config.output_type,
					.pull_type = config.pull_type,
					.speed = config.speed,
					.init_state = T_active_low ? !init : init,
					.alt_func = {}
				}
			};
		}

		static void Set(const bool value)
		{
			GpioRegisters<T_port>()->BSRR = GpioBsrr(T_pin, T_active_low ? !value : value);
		}
	};

	template <gpio_port_t T_port, gpio_pin_t T_pin>
	class InputPin : public GpioPin<T_port, T_pin>
	{
		using base_t = GpioPin<T_port, T_pin>;
		InputPin() = delete;

	public:
		static void Init()
		{
			Init(GPIO_INPUT);
		}

		static void Init(const gpio_input_config_t& config)
		{
			base_t::template init<gpio_mode_t::INPUT>(Setup(config).config);
		}

		static constexpr gpio_pin_setup_t Setup()
		{
			return Setup(GPIO_INPUT);
		}

		static constexpr gpio_pin_setup_t Setup(const gpio_input_config_t& config)
		{
			return
			{
				.port = T_port,
				.pin = T_pin,
				.config =
				{
					.mode = gpio_mode_t::INPUT,
					.output_type = {},
					.pull_type = config.pull_type,
					.speed = {},
					.init_state = {},
					.alt_func = {}
				}
			};
		}

		static bool Read()
		{
			volatile gpio_t* const gpio = GpioRegisters<T_port>();
			return gpio->IDR.Get<T_pin>() == 1;
		}
	};

	template <gpio_port_t T_port, gpio_pin_t T_pin>
	class AnalogPin : public GpioPin<T_port, T_pin>
	{
		using base_t = GpioPin<T_port, T_pin>;
		AnalogPin() = delete;

	public:
		static void Init()
		{
			base_t::template init<gpio_mode_t::ANALOG>(Setup().config);
		}

		static constexpr gpio_pin_setup_t Setup()
		{
			return
			{
				.port = T_port,
				.pin = T_pin,
				.config =
				{
					.mode = gpio_mode_t::ANALOG,
					.output_type = {},
					.pull_type = gpio_pull_t::NONE,
					.speed = {},
					.init_state = {},
					.alt_func = {}
				}
			};
		}
	};

	template <gpio_port_t T_port, gpio_pin_t T_pin, gpio_alt_func_t T_alt_func>
	class AlternatePin : public GpioPin<T_port, T_pin>
	{
		using base_t = GpioPin<T_port, T_pin>;
		AlternatePin() = delete;

	public:
		static void Init(const gpio_output_config_t& config)
		{
			base_t::template init<gpio_mode_t::ALTERNATE>(Setup(config).config);
		}

		static constexpr gpio_pin_setup_t Setup(const gpio_output_config_t& config)
		{
			return
			{
				.port = T_port,
				.pin = T_pin,
				.config =
				{
					.mode = gpio_mode_t::ALTERNATE,
					.output_type = config.output_type,
					.pull_type = config.pull_type,
					.speed = config.speed,
					.init_state = {},
					.alt_func = T_alt_func
				}
			};
		}

		static void Disconnect()
		{
			volatile gpio_t* const gpio = GpioRegisters<T_port>();
			gpio->MODER.Set<T_pin, static_cast<uint32_t>(gpio_mode_t::ANALOG)>();
		}

		static void Connect()
		{
			volatile gpio_t* const gpio = GpioRegisters<T_port>();
			gpio->MODER.Set<T_pin, static_cast<uint32_t>(gpio_mode_t::ALTERNATE)>();
		}
	};

	template <gpio_pin_setup_t... T_setups>
	class GpioPins
	{
		GpioPins() = delete;

	public:
		static void Init()
		{
			init(std::make_index_sequence<PORTS.count>());
		}

	private:
		static constexpr gpio_pin_setup_t SETUPS[] = { T_setups... };

		static_assert(
			[]
			{
				bool valid = true;
				for (const gpio_pin_setup_t& setup : SETUPS)
					valid &= setup.pin < GPIO_PINS && setup.config.pull_type != gpio_pull_t::RESERVED;
				return valid;
			}(),
			"a pin is 0 to 15, with a pull PUPDR has");

		static_assert(
			[]
			{
				bool unique = true;
				for (size_t i = 0; i < std::size(SETUPS); i++)
				{
					for (size_t j = 0; j < i; j++)
						unique &= SETUPS[i].port != SETUPS[j].port || SETUPS[i].pin != SETUPS[j].pin;
				}
				return unique;
			}(),
			"a pin has one setup");

		static_assert(
			[]
			{
				bool clear = true;
				for (const gpio_pin_setup_t& setup : SETUPS)
					clear &= setup.port != gpio_port_t::A || (setup.pin != 13 && setup.pin != 14);
				return clear;
			}(),
			"PA13 and PA14 are SWD's");

		struct ports_t
		{
			gpio_port_t port[std::size(GPIO_CLOCKS)];

			size_t count;
		};

		static constexpr ports_t PORTS = []
		{
			ports_t ports = {};
			for (const gpio_pin_setup_t& setup : SETUPS)
			{
				bool named = false;
				for (size_t i = 0; i < ports.count; i++)
					named |= ports.port[i] == setup.port;
				if (!named)
					ports.port[ports.count++] = setup.port;
			}
			return ports;
		}();

		struct port_masks_t
		{
			uint32_t bsrr;

			uint32_t otyper_clear;

			uint32_t otyper_set;

			uint32_t ospeedr_clear;

			uint32_t ospeedr_set;

			uint32_t pupdr_clear;

			uint32_t pupdr_set;

			uint32_t afrl_clear;

			uint32_t afrl_set;

			uint32_t afrh_clear;

			uint32_t afrh_set;

			uint32_t output_clear;

			uint32_t output_set;

			uint32_t mode_clear;

			uint32_t mode_set;
		};

		static constexpr port_masks_t masks(const gpio_port_t port)
		{
			port_masks_t m = {};
			for (const gpio_pin_setup_t& setup : SETUPS)
			{
				if (setup.port != port)
					continue;

				const gpio_config_t& c = setup.config;
				const size_t pin = setup.pin;
				const bool output = c.mode == gpio_mode_t::OUTPUT;
				const bool alternate = c.mode == gpio_mode_t::ALTERNATE;
				if (output)
					m.bsrr |= GpioBsrr(setup.pin, c.init_state);
				if (output || alternate)
				{
					m.otyper_clear |= gpio_otyper_t::Mask(pin);
					m.otyper_set |= gpio_otyper_t::Bits(pin, c.output_type);
					m.ospeedr_clear |= gpio_ospeedr_t::Mask(pin);
					m.ospeedr_set |= gpio_ospeedr_t::Bits(pin, c.speed);
				}
				m.pupdr_clear |= gpio_pupdr_t::Mask(pin);
				m.pupdr_set |= gpio_pupdr_t::Bits(pin, c.pull_type);
				if (alternate && pin < gpio_afr_t::COUNT)
				{
					m.afrl_clear |= gpio_afr_t::Mask(pin);
					m.afrl_set |= gpio_afr_t::Bits(pin, c.alt_func);
				}
				if (alternate && pin >= gpio_afr_t::COUNT)
				{
					m.afrh_clear |= gpio_afr_t::Mask(pin - gpio_afr_t::COUNT);
					m.afrh_set |= gpio_afr_t::Bits(pin - gpio_afr_t::COUNT, c.alt_func);
				}
				if (output)
				{
					m.output_clear |= gpio_moder_t::Mask(pin);
					m.output_set |= gpio_moder_t::Bits(pin, c.mode);
				}
				else
				{
					m.mode_clear |= gpio_moder_t::Mask(pin);
					m.mode_set |= gpio_moder_t::Bits(pin, c.mode);
				}
			}
			return m;
		}

		template <size_t... T_places>
		static void init(std::index_sequence<T_places...>)
		{
			EnablePeripheralClock<GPIO_CLOCKS[static_cast<size_t>(PORTS.port[T_places])]...>(RCC->AHB4ENR);

			(configure<PORTS.port[T_places]>(), ...);

			(set_modes<PORTS.port[T_places]>(), ...);
		}

		template <gpio_port_t T_port>
		static void configure()
		{
			constexpr port_masks_t m = masks(T_port);
			volatile gpio_t* const gpio = GpioRegisters<T_port>();

			if constexpr (m.bsrr != 0)
				gpio->BSRR = m.bsrr;

			if constexpr (m.otyper_clear != 0)
				gpio->OTYPER.Modify(m.otyper_clear, m.otyper_set);
			if constexpr (m.ospeedr_clear != 0)
				gpio->OSPEEDR.Modify(m.ospeedr_clear, m.ospeedr_set);
			gpio->PUPDR.Modify(m.pupdr_clear, m.pupdr_set);
			if constexpr (m.afrl_clear != 0)
				gpio->AFRL.Modify(m.afrl_clear, m.afrl_set);
			if constexpr (m.afrh_clear != 0)
				gpio->AFRH.Modify(m.afrh_clear, m.afrh_set);

			if constexpr (m.output_clear != 0)
				gpio->MODER.Modify(m.output_clear, m.output_set);
		}

		template <gpio_port_t T_port>
		static void set_modes()
		{
			constexpr port_masks_t m = masks(T_port);
			if constexpr (m.mode_clear != 0)
				GpioRegisters<T_port>()->MODER.Modify(m.mode_clear, m.mode_set);
		}
	};
}
