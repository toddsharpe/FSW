#pragma once

#include "platform/stm32h7/svd/STM32H755_RCC.h"
#include "platform/stm32h7/svd/STM32H755_Flash.h"
#include "platform/stm32h7/mcu/Pwr.h"
#include "platform/stm32h7/mcu/SysCfg.h"
#include <array>
#include <cstdint>

namespace Stm32
{
	enum class pll_src_t
	{
		HSI = 0b00,

		CSI = 0b01,

		HSE = 0b10,

		NONE = 0b11,
	};

	struct pll_config_t
	{
		bool enabled;

		uint32_t div_m;

		uint32_t div_n;

		uint32_t div_p;

		uint32_t div_q;

		uint32_t div_r;
	};

	enum class sys_clk_t
	{
		DIV1 = 0
	};

	enum class hpb_clk_t
	{
		DIV1 = 0,

		DIV2 = 0b1000,

		DIV4 = 0b1001,
	};

	enum class apb_div_t
	{
		DIV1 = 0,

		DIV2 = 0b100,
	};

	enum class sys_src_t
	{
		HSI = 0,

		CSI = 1,

		HSE = 2,

		PLL1 = 3
	};

	enum class i2c_src_t
	{
		PCLK1,

		PLL3R,

		HSI,

		CSI
	};

	struct sys_clock_t
	{
		sys_src_t src;

		sys_clk_t sys_clk_div;

		hpb_clk_t hpb_clk_div;

		apb_div_t apb3_div;

		apb_div_t apb1_div;

		apb_div_t apb2_div;

		apb_div_t apb4_div;
	};

	struct rcc_config_t
	{
		pwr_supply_t supply;

		pll_src_t pll_source;

		uint32_t hse;

		bool hse_bypass;

		pll_config_t pll1;

		pll_config_t pll2;

		pll_config_t pll3;

		sys_clock_t sys;

		i2c_src_t i2c_123;

		uint32_t flash_latency;
	};

	static constexpr uint32_t CalculateRge(const uint32_t freq)
	{
		if (freq > 8'000'000)
			return 3;
		else if (freq > 4'000'000)
			return 2;
		else if (freq > 2'000'000)
			return 1;
		else
			return 0;
	}

	static constexpr uint32_t CalculateVcoSel(const uint32_t freq)
	{
		return freq <= 2'000'000 ? 1 : 0;
	}

	static constexpr bool VcoInRange(const uint32_t vco_sel, const uint64_t vco)
	{
		if (vco_sel == 1)
			return vco >= 150'000'000 && vco <= 420'000'000;
		return vco >= 192'000'000 && vco <= 960'000'000;
	}

	static constexpr uint32_t GetAhbFreq(const uint32_t sysClk, const uint32_t prescaler)
	{
		constexpr uint8_t AhbPrescTable[16] =
		{
			0, 0, 0, 0, 0, 0, 0, 0,
			1, 2, 3, 4, 6, 7, 8, 9
		};
		return (sysClk >> AhbPrescTable[prescaler]);
	}

	static constexpr uint32_t GetScaledClkFreq(const uint32_t sysClk, const uint32_t prescaler)
	{
		constexpr uint8_t D1CorePrescTable[16] = {0, 0, 0, 0, 1, 2, 3, 4, 1, 2, 3, 4, 6, 7, 8, 9};

		return (sysClk >> D1CorePrescTable[prescaler]);
	}

	static constexpr uint32_t HSI_FREQ = 64'000'000;

	constexpr uint32_t GetScale(const sys_clk_t div)
	{
		return static_cast<uint32_t>(div) + 1;
	}

	template <rcc_config_t config>
	constexpr uint32_t CalcSysClk()
	{
		constexpr uint32_t sys_clk_mux = config.hse / config.pll1.div_m * config.pll1.div_n / config.pll1.div_p;

		switch (config.sys.src)
		{
			case sys_src_t::HSI:
				return HSI_FREQ / GetScale(config.sys.sys_clk_div);

			case sys_src_t::HSE:
				return config.hse / GetScale(config.sys.sys_clk_div);

			case sys_src_t::PLL1:
				return sys_clk_mux / GetScale(config.sys.sys_clk_div);

			default:
				return 0;
		}
	}

	template <rcc_config_t config>
	constexpr uint32_t GetHbpClk()
	{
		constexpr uint32_t sysClk = CalcSysClk<config>();
		return GetAhbFreq(sysClk, static_cast<uint32_t>(config.sys.hpb_clk_div));
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb1Clk()
	{
		constexpr uint32_t hbp_clk = GetHbpClk<config>();
		return GetScaledClkFreq(hbp_clk, static_cast<uint32_t>(config.sys.apb1_div));
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb1TimerClk()
	{
		constexpr uint32_t apb1_clk = GetApb1Clk<config>();
		return (config.sys.apb1_div == apb_div_t::DIV1) ? apb1_clk : apb1_clk * 2;
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb2Clk()
	{
		constexpr uint32_t hbp_clk = GetHbpClk<config>();
		return GetScaledClkFreq(hbp_clk, static_cast<uint32_t>(config.sys.apb2_div));
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb2TimerClk()
	{
		constexpr uint32_t apb2_clk = GetApb2Clk<config>();
		return (config.sys.apb2_div == apb_div_t::DIV1) ? apb2_clk : apb2_clk * 2;
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb3Clk()
	{
		constexpr uint32_t hbp_clk = GetHbpClk<config>();
		return GetScaledClkFreq(hbp_clk, static_cast<uint32_t>(config.sys.apb3_div));
	}

	template <rcc_config_t config>
	constexpr uint32_t GetApb4Clk()
	{
		constexpr uint32_t hbp_clk = GetHbpClk<config>();
		return GetScaledClkFreq(hbp_clk, static_cast<uint32_t>(config.sys.apb4_div));
	}

	static constexpr uint32_t MAX_VOLTAGE_SCALE_3 = 200'000'000;

	static constexpr uint32_t MAX_VOLTAGE_SCALE_1 = 400'000'000;

	enum class vos_t
	{
		SCALE3,

		SCALE1,

		SCALE0
	};

	constexpr vos_t RequiredVos(const uint32_t sys_clk)
	{
		if (sys_clk > MAX_VOLTAGE_SCALE_1)
			return vos_t::SCALE0;
		if (sys_clk > MAX_VOLTAGE_SCALE_3)
			return vos_t::SCALE1;
		return vos_t::SCALE3;
	}

	struct clocks_t
	{
		uint32_t sys_clk;

		uint32_t hbp_clk;

		uint32_t apb1_clk;

		uint32_t apb1_timer_clk;

		uint32_t apb2_clk;

		uint32_t apb2_timer_clk;

		uint32_t apb3_clk;

		uint32_t apb4_clk;
	};

	template <rcc_config_t config>
	constexpr clocks_t GetClocks()
	{
		constexpr uint32_t sys_clk = CalcSysClk<config>();
		static_assert(sys_clk != 0);

		constexpr uint32_t hbp_clk = GetHbpClk<config>();
		constexpr uint32_t apb1_clk = GetApb1Clk<config>();
		constexpr uint32_t apb1_timer_clk = GetApb1TimerClk<config>();
		constexpr uint32_t apb2_clk = GetApb2Clk<config>();
		constexpr uint32_t apb2_timer_clk = GetApb2TimerClk<config>();
		constexpr uint32_t apb3_clk = GetApb3Clk<config>();
		constexpr uint32_t apb4_clk = GetApb4Clk<config>();

		return
		{
			sys_clk,
			hbp_clk,
			apb1_clk,
			apb1_timer_clk,
			apb2_clk,
			apb2_timer_clk,
			apb3_clk,
			apb4_clk
		};
	}

	enum class reset_reason_t
	{
		UNKNOWN,

		POWER_ON,

		BROWN_OUT,

		LOW_POWER,

		WATCHDOG,

		WINDOW_WATCHDOG,

		SOFTWARE,

		PIN,

		CPU
	};

	class RccBase
	{
	public:
		static reset_reason_t GetResetReason()
		{
			const rcc_rsr_t rsr = RCC->RSR.Value();
			if (rsr.IsSet<rcc_rsr_e::PORRSTF>())
				return reset_reason_t::POWER_ON;
			if (rsr.IsSet<rcc_rsr_e::BORRSTF>())
				return reset_reason_t::BROWN_OUT;
			if (rsr.IsSet<rcc_rsr_e::LPWR1RSTF>())
				return reset_reason_t::LOW_POWER;
			if (rsr.IsSet<rcc_rsr_e::IWDG1RSTF>() || rsr.IsSet<rcc_rsr_e::IWDG2RSTF>())
				return reset_reason_t::WATCHDOG;
			if (rsr.IsSet<rcc_rsr_e::WWDG1RSTF>())
				return reset_reason_t::WINDOW_WATCHDOG;
			if (rsr.IsSet<rcc_rsr_e::SFT1RSTF>())
				return reset_reason_t::SOFTWARE;
			if (rsr.IsSet<rcc_rsr_e::PINRSTF>())
				return reset_reason_t::PIN;
			if (rsr.IsSet<rcc_rsr_e::C1RSTF>())
				return reset_reason_t::CPU;
			return reset_reason_t::UNKNOWN;
		}

		static void ClearResetReason()
		{
			RCC->RSR.Set<rcc_rsr_e::RMVF>();
		}
	};

	template <rcc_config_t config>
	class Rcc : public RccBase
	{
	public:
		static void Init()
		{
			static_assert(config.pll_source == pll_src_t::HSE, "Only HSE PLL source supported");

			constexpr uint32_t ref_freq = config.hse / config.pll1.div_m;
			constexpr uint64_t vco_freq = static_cast<uint64_t>(ref_freq) * config.pll1.div_n;
			static_assert(ref_freq >= 1'000'000 && ref_freq <= 16'000'000, "PLL1's reference is 1 to 16 MHz");
			static_assert(VcoInRange(CalculateVcoSel(ref_freq), vco_freq), "PLL1's VCO is out of its VCO's range");

			Pwr::WaitForReady();

			constexpr vos_t vos = RequiredVos(CalcSysClk<config>());
			static_assert(config.supply == pwr_supply_t::LDO || vos != vos_t::SCALE0, "VOS0 needs the LDO");
			if constexpr (vos != vos_t::SCALE3)
				Pwr::SelectVoltageScale(pwr_vscale_t::SCALE1);
			if constexpr (vos == vos_t::SCALE0)
			{
				SysCfg::EnableOverdrive();
				Pwr::WaitForScale();
				Pwr::WaitForReady();
			}

			RCC->CR.Set(rcc_cr_t::value_t<rcc_cr_e::HSEBYP>(config.hse_bypass));

			RCC->CR.Set<rcc_cr_e::HSEON>();
			while (RCC->CR.IsClear<rcc_cr_e::HSERDY>())
			{
			};

			configure<1>();
			static_assert(!config.pll2.enabled);
			static_assert(!config.pll3.enabled);

			FLASH->bank1.ACR.Set(
				flash_acr_t::value_t<flash_acr_e::LATENCY>(config.flash_latency));

			RCC->D1CFGR.Set(
				rcc_d1cfgr_t::value_t<rcc_d1cfgr_e::D1PPRE>(static_cast<uint32_t>(config.sys.apb3_div)),
				rcc_d1cfgr_t::value_t<rcc_d1cfgr_e::HPRE>(static_cast<uint32_t>(config.sys.hpb_clk_div)),
				rcc_d1cfgr_t::value_t<rcc_d1cfgr_e::D1CPRE>(static_cast<uint32_t>(config.sys.sys_clk_div)));
			RCC->D2CFGR.Set(
				rcc_d2cfgr_t::value_t<rcc_d2cfgr_e::D2PPRE1>(static_cast<uint32_t>(config.sys.apb1_div)),
				rcc_d2cfgr_t::value_t<rcc_d2cfgr_e::D2PPRE2>(static_cast<uint32_t>(config.sys.apb2_div)));
			RCC->D3CFGR.Set(
				rcc_d3cfgr_t::value_t<rcc_d3cfgr_e::D3PPRE>(static_cast<uint32_t>(config.sys.apb4_div)));

			RCC->D2CCIP2R.Set(rcc_d2ccip2r_t::value_t<rcc_d2ccip2r_e::I2C123SEL>(static_cast<uint32_t>(config.i2c_123)));

			RCC->CFGR.Set(rcc_cfgr_t::value_t<rcc_cfgr_e::SW>(static_cast<uint32_t>(config.sys.src)));

			while (RCC->CFGR.GetItem<rcc_cfgr_e::SWS>() != (uint32_t)config.sys.src)
			{
			}
		}

	private:
		template <size_t N>
		static void configure()
		{
			if constexpr (N == 1)
			{
				constexpr pll_config_t pll = config.pll1;
				constexpr uint32_t ref_freq = config.hse / pll.div_m;

				RCC->CR.Clear<rcc_cr_e::PLL1ON>();
				while (RCC->CR.IsSet<rcc_cr_e::PLL1RDY>())
				{
				}

				RCC->PLLCKSELR.Set(
					rcc_pllckselr_t::value_t<rcc_pllckselr_e::PLLSRC>(static_cast<uint32_t>(config.pll_source)),
					rcc_pllckselr_t::value_t<rcc_pllckselr_e::DIVM1>(pll.div_m));

				RCC->PLLCFGR.Set(
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::PLL1VCOSEL>(CalculateVcoSel(ref_freq)),
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::PLL1RGE>(CalculateRge(ref_freq)),
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::PLL1FRACEN>(0),
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::DIVP1EN>(1),
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::DIVQ1EN>(1),
					rcc_pllcfgr_t::value_t<rcc_pllcfgr_e::DIVR1EN>(1));

				RCC->PLL1DIVR = rcc_pll1divr_t::Build(
					rcc_pll1divr_t::value_t<rcc_pll1divr_e::DIVN1>(pll.div_n - 1),
					rcc_pll1divr_t::value_t<rcc_pll1divr_e::DIVP1>(pll.div_p - 1),
					rcc_pll1divr_t::value_t<rcc_pll1divr_e::DIVQ1>(pll.div_q - 1),
					rcc_pll1divr_t::value_t<rcc_pll1divr_e::DIVR1>(pll.div_r - 1));

				RCC->CR.Set<rcc_cr_e::PLL1ON>();

				while (RCC->CR.IsClear<rcc_cr_e::PLL1RDY>())
					;
			} else static_assert(false);
		}
	};
}
