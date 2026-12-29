#pragma once
#include "core/BitFields.h"

namespace Stm32
{
	enum class rcc_cr_e
	{
		HSION,
		HSIKERON,
		HSIRDY,
		HSIDIV,
		HSIDIVF,
		CSION,
		CSIRDY,
		CSIKERON,
		RC48ON,
		RC48RDY,
		D1CKRDY,
		D2CKRDY,
		HSEON,
		HSERDY,
		HSEBYP,
		HSECSSON,
		PLL1ON,
		PLL1RDY,
		PLL2ON,
		PLL2RDY,
		PLL3ON,
		PLL3RDY,
	};

	using rcc_cr_t = Bit32<
		Field<rcc_cr_e::HSION, 1>,
		Field<rcc_cr_e::HSIKERON, 1>,
		Field<rcc_cr_e::HSIRDY, 1>,
		Field<rcc_cr_e::HSIDIV, 2>,
		Field<rcc_cr_e::HSIDIVF, 1>,
		ReservedField<1>,
		Field<rcc_cr_e::CSION, 1>,
		Field<rcc_cr_e::CSIRDY, 1>,
		Field<rcc_cr_e::CSIKERON, 1>,
		ReservedField<2>,
		Field<rcc_cr_e::RC48ON, 1>,
		Field<rcc_cr_e::RC48RDY, 1>,
		Field<rcc_cr_e::D1CKRDY, 1>,
		Field<rcc_cr_e::D2CKRDY, 1>,
		Field<rcc_cr_e::HSEON, 1>,
		Field<rcc_cr_e::HSERDY, 1>,
		Field<rcc_cr_e::HSEBYP, 1>,
		Field<rcc_cr_e::HSECSSON, 1>,
		ReservedField<4>,
		Field<rcc_cr_e::PLL1ON, 1>,
		Field<rcc_cr_e::PLL1RDY, 1>,
		Field<rcc_cr_e::PLL2ON, 1>,
		Field<rcc_cr_e::PLL2RDY, 1>,
		Field<rcc_cr_e::PLL3ON, 1>,
		Field<rcc_cr_e::PLL3RDY, 1>,
		ReservedField<2>
	>;

	enum class rcc_hsicfgr_e
	{
		HSICAL,
		HSITRIM,
	};

	using rcc_hsicfgr_t = Bit32<
		Field<rcc_hsicfgr_e::HSICAL, 12>,
		ReservedField<12>,
		Field<rcc_hsicfgr_e::HSITRIM, 7>,
		ReservedField<1>
	>;

	enum class rcc_crrcr_e
	{
		RC48CAL,
	};

	using rcc_crrcr_t = Bit32<
		Field<rcc_crrcr_e::RC48CAL, 10>,
		ReservedField<22>
	>;

	enum class rcc_csicfgr_e
	{
		CSICAL,
		CSITRIM,
	};

	using rcc_csicfgr_t = Bit32<
		Field<rcc_csicfgr_e::CSICAL, 8>,
		ReservedField<16>,
		Field<rcc_csicfgr_e::CSITRIM, 6>,
		ReservedField<2>
	>;

	enum class rcc_cfgr_e
	{
		SW,
		SWS,
		STOPWUCK,
		STOPKERWUCK,
		RTCPRE,
		HRTIMSEL,
		TIMPRE,
		MCO1PRE,
		MCO1SEL,
		MCO2PRE,
		MCO2SEL,
	};

	using rcc_cfgr_t = Bit32<
		Field<rcc_cfgr_e::SW, 3>,
		Field<rcc_cfgr_e::SWS, 3>,
		Field<rcc_cfgr_e::STOPWUCK, 1>,
		Field<rcc_cfgr_e::STOPKERWUCK, 1>,
		Field<rcc_cfgr_e::RTCPRE, 6>,
		Field<rcc_cfgr_e::HRTIMSEL, 1>,
		Field<rcc_cfgr_e::TIMPRE, 1>,
		ReservedField<2>,
		Field<rcc_cfgr_e::MCO1PRE, 4>,
		Field<rcc_cfgr_e::MCO1SEL, 3>,
		Field<rcc_cfgr_e::MCO2PRE, 4>,
		Field<rcc_cfgr_e::MCO2SEL, 3>
	>;

	enum class rcc_d1cfgr_e
	{
		HPRE,
		D1PPRE,
		D1CPRE,
	};

	using rcc_d1cfgr_t = Bit32<
		Field<rcc_d1cfgr_e::HPRE, 4>,
		Field<rcc_d1cfgr_e::D1PPRE, 3>,
		ReservedField<1>,
		Field<rcc_d1cfgr_e::D1CPRE, 4>,
		ReservedField<20>
	>;

	enum class rcc_d2cfgr_e
	{
		D2PPRE1,
		D2PPRE2,
	};

	using rcc_d2cfgr_t = Bit32<
		ReservedField<4>,
		Field<rcc_d2cfgr_e::D2PPRE1, 3>,
		ReservedField<1>,
		Field<rcc_d2cfgr_e::D2PPRE2, 3>,
		ReservedField<21>
	>;

	enum class rcc_d3cfgr_e
	{
		D3PPRE,
	};

	using rcc_d3cfgr_t = Bit32<
		ReservedField<4>,
		Field<rcc_d3cfgr_e::D3PPRE, 3>,
		ReservedField<25>
	>;

	enum class rcc_pllckselr_e
	{
		PLLSRC,
		DIVM1,
		DIVM2,
		DIVM3,
	};

	using rcc_pllckselr_t = Bit32<
		Field<rcc_pllckselr_e::PLLSRC, 2>,
		ReservedField<2>,
		Field<rcc_pllckselr_e::DIVM1, 6>,
		ReservedField<2>,
		Field<rcc_pllckselr_e::DIVM2, 6>,
		ReservedField<2>,
		Field<rcc_pllckselr_e::DIVM3, 6>,
		ReservedField<6>
	>;

	enum class rcc_pllcfgr_e
	{
		PLL1FRACEN,
		PLL1VCOSEL,
		PLL1RGE,
		PLL2FRACEN,
		PLL2VCOSEL,
		PLL2RGE,
		PLL3FRACEN,
		PLL3VCOSEL,
		PLL3RGE,
		DIVP1EN,
		DIVQ1EN,
		DIVR1EN,
		DIVP2EN,
		DIVQ2EN,
		DIVR2EN,
		DIVP3EN,
		DIVQ3EN,
		DIVR3EN,
	};

	using rcc_pllcfgr_t = Bit32<
		Field<rcc_pllcfgr_e::PLL1FRACEN, 1>,
		Field<rcc_pllcfgr_e::PLL1VCOSEL, 1>,
		Field<rcc_pllcfgr_e::PLL1RGE, 2>,
		Field<rcc_pllcfgr_e::PLL2FRACEN, 1>,
		Field<rcc_pllcfgr_e::PLL2VCOSEL, 1>,
		Field<rcc_pllcfgr_e::PLL2RGE, 2>,
		Field<rcc_pllcfgr_e::PLL3FRACEN, 1>,
		Field<rcc_pllcfgr_e::PLL3VCOSEL, 1>,
		Field<rcc_pllcfgr_e::PLL3RGE, 2>,
		ReservedField<4>,
		Field<rcc_pllcfgr_e::DIVP1EN, 1>,
		Field<rcc_pllcfgr_e::DIVQ1EN, 1>,
		Field<rcc_pllcfgr_e::DIVR1EN, 1>,
		Field<rcc_pllcfgr_e::DIVP2EN, 1>,
		Field<rcc_pllcfgr_e::DIVQ2EN, 1>,
		Field<rcc_pllcfgr_e::DIVR2EN, 1>,
		Field<rcc_pllcfgr_e::DIVP3EN, 1>,
		Field<rcc_pllcfgr_e::DIVQ3EN, 1>,
		Field<rcc_pllcfgr_e::DIVR3EN, 1>,
		ReservedField<7>
	>;

	enum class rcc_pll1divr_e
	{
		DIVN1,
		DIVP1,
		DIVQ1,
		DIVR1,
	};

	using rcc_pll1divr_t = Bit32<
		Field<rcc_pll1divr_e::DIVN1, 9>,
		Field<rcc_pll1divr_e::DIVP1, 7>,
		Field<rcc_pll1divr_e::DIVQ1, 7>,
		ReservedField<1>,
		Field<rcc_pll1divr_e::DIVR1, 7>,
		ReservedField<1>
	>;

	enum class rcc_pll1fracr_e
	{
		FRACN1,
	};

	using rcc_pll1fracr_t = Bit32<
		ReservedField<3>,
		Field<rcc_pll1fracr_e::FRACN1, 13>,
		ReservedField<16>
	>;

	enum class rcc_pll2divr_e
	{
		DIVN2,
		DIVP2,
		DIVQ2,
		DIVR2,
	};

	using rcc_pll2divr_t = Bit32<
		Field<rcc_pll2divr_e::DIVN2, 9>,
		Field<rcc_pll2divr_e::DIVP2, 7>,
		Field<rcc_pll2divr_e::DIVQ2, 7>,
		ReservedField<1>,
		Field<rcc_pll2divr_e::DIVR2, 7>,
		ReservedField<1>
	>;

	enum class rcc_pll2fracr_e
	{
		FRACN2,
	};

	using rcc_pll2fracr_t = Bit32<
		ReservedField<3>,
		Field<rcc_pll2fracr_e::FRACN2, 13>,
		ReservedField<16>
	>;

	enum class rcc_pll3divr_e
	{
		DIVN3,
		DIVP3,
		DIVQ3,
		DIVR3,
	};

	using rcc_pll3divr_t = Bit32<
		Field<rcc_pll3divr_e::DIVN3, 9>,
		Field<rcc_pll3divr_e::DIVP3, 7>,
		Field<rcc_pll3divr_e::DIVQ3, 7>,
		ReservedField<1>,
		Field<rcc_pll3divr_e::DIVR3, 7>,
		ReservedField<1>
	>;

	enum class rcc_pll3fracr_e
	{
		FRACN3,
	};

	using rcc_pll3fracr_t = Bit32<
		ReservedField<3>,
		Field<rcc_pll3fracr_e::FRACN3, 13>,
		ReservedField<16>
	>;

	enum class rcc_d1ccipr_e
	{
		FMCSEL,
		QSPISEL,
		SDMMCSEL,
		CKPERSEL,
	};

	using rcc_d1ccipr_t = Bit32<
		Field<rcc_d1ccipr_e::FMCSEL, 2>,
		ReservedField<2>,
		Field<rcc_d1ccipr_e::QSPISEL, 2>,
		ReservedField<10>,
		Field<rcc_d1ccipr_e::SDMMCSEL, 1>,
		ReservedField<11>,
		Field<rcc_d1ccipr_e::CKPERSEL, 2>,
		ReservedField<2>
	>;

	enum class rcc_d2ccip1r_e
	{
		SAI1SEL,
		SAI23SEL,
		SPI123SEL,
		SPI45SEL,
		SPDIFSEL,
		DFSDM1SEL,
		FDCANSEL,
		SWPSEL,
	};

	using rcc_d2ccip1r_t = Bit32<
		Field<rcc_d2ccip1r_e::SAI1SEL, 3>,
		ReservedField<3>,
		Field<rcc_d2ccip1r_e::SAI23SEL, 3>,
		ReservedField<3>,
		Field<rcc_d2ccip1r_e::SPI123SEL, 3>,
		ReservedField<1>,
		Field<rcc_d2ccip1r_e::SPI45SEL, 3>,
		ReservedField<1>,
		Field<rcc_d2ccip1r_e::SPDIFSEL, 2>,
		ReservedField<2>,
		Field<rcc_d2ccip1r_e::DFSDM1SEL, 1>,
		ReservedField<3>,
		Field<rcc_d2ccip1r_e::FDCANSEL, 2>,
		ReservedField<1>,
		Field<rcc_d2ccip1r_e::SWPSEL, 1>
	>;

	enum class rcc_d2ccip2r_e
	{
		USART234578SEL,
		USART16SEL,
		RNGSEL,
		I2C123SEL,
		USBSEL,
		CECSEL,
		LPTIM1SEL,
	};

	using rcc_d2ccip2r_t = Bit32<
		Field<rcc_d2ccip2r_e::USART234578SEL, 3>,
		Field<rcc_d2ccip2r_e::USART16SEL, 3>,
		ReservedField<2>,
		Field<rcc_d2ccip2r_e::RNGSEL, 2>,
		ReservedField<2>,
		Field<rcc_d2ccip2r_e::I2C123SEL, 2>,
		ReservedField<6>,
		Field<rcc_d2ccip2r_e::USBSEL, 2>,
		Field<rcc_d2ccip2r_e::CECSEL, 2>,
		ReservedField<4>,
		Field<rcc_d2ccip2r_e::LPTIM1SEL, 3>,
		ReservedField<1>
	>;

	enum class rcc_d3ccipr_e
	{
		LPUART1SEL,
		I2C4SEL,
		LPTIM2SEL,
		LPTIM345SEL,
		ADCSEL,
		SAI4ASEL,
		SAI4BSEL,
		SPI6SEL,
	};

	using rcc_d3ccipr_t = Bit32<
		Field<rcc_d3ccipr_e::LPUART1SEL, 3>,
		ReservedField<5>,
		Field<rcc_d3ccipr_e::I2C4SEL, 2>,
		Field<rcc_d3ccipr_e::LPTIM2SEL, 3>,
		Field<rcc_d3ccipr_e::LPTIM345SEL, 3>,
		Field<rcc_d3ccipr_e::ADCSEL, 2>,
		ReservedField<3>,
		Field<rcc_d3ccipr_e::SAI4ASEL, 3>,
		Field<rcc_d3ccipr_e::SAI4BSEL, 3>,
		ReservedField<1>,
		Field<rcc_d3ccipr_e::SPI6SEL, 3>,
		ReservedField<1>
	>;

	enum class rcc_cier_e
	{
		LSIRDYIE,
		LSERDYIE,
		HSIRDYIE,
		HSERDYIE,
		CSIRDYIE,
		RC48RDYIE,
		PLL1RDYIE,
		PLL2RDYIE,
		PLL3RDYIE,
		LSECSSIE,
	};

	using rcc_cier_t = Bit32<
		Field<rcc_cier_e::LSIRDYIE, 1>,
		Field<rcc_cier_e::LSERDYIE, 1>,
		Field<rcc_cier_e::HSIRDYIE, 1>,
		Field<rcc_cier_e::HSERDYIE, 1>,
		Field<rcc_cier_e::CSIRDYIE, 1>,
		Field<rcc_cier_e::RC48RDYIE, 1>,
		Field<rcc_cier_e::PLL1RDYIE, 1>,
		Field<rcc_cier_e::PLL2RDYIE, 1>,
		Field<rcc_cier_e::PLL3RDYIE, 1>,
		Field<rcc_cier_e::LSECSSIE, 1>,
		ReservedField<22>
	>;

	enum class rcc_cifr_e
	{
		LSIRDYF,
		LSERDYF,
		HSIRDYF,
		HSERDYF,
		CSIRDY,
		RC48RDYF,
		PLL1RDYF,
		PLL2RDYF,
		PLL3RDYF,
		LSECSSF,
		HSECSSF,
	};

	using rcc_cifr_t = Bit32<
		Field<rcc_cifr_e::LSIRDYF, 1>,
		Field<rcc_cifr_e::LSERDYF, 1>,
		Field<rcc_cifr_e::HSIRDYF, 1>,
		Field<rcc_cifr_e::HSERDYF, 1>,
		Field<rcc_cifr_e::CSIRDY, 1>,
		Field<rcc_cifr_e::RC48RDYF, 1>,
		Field<rcc_cifr_e::PLL1RDYF, 1>,
		Field<rcc_cifr_e::PLL2RDYF, 1>,
		Field<rcc_cifr_e::PLL3RDYF, 1>,
		Field<rcc_cifr_e::LSECSSF, 1>,
		Field<rcc_cifr_e::HSECSSF, 1>,
		ReservedField<21>
	>;

	enum class rcc_cicr_e
	{
		LSIRDYC,
		LSERDYC,
		HSIRDYC,
		HSERDYC,
		HSE_ready_Interrupt_Clear,
		RC48RDYC,
		PLL1RDYC,
		PLL2RDYC,
		PLL3RDYC,
		LSECSSC,
		HSECSSC,
	};

	using rcc_cicr_t = Bit32<
		Field<rcc_cicr_e::LSIRDYC, 1>,
		Field<rcc_cicr_e::LSERDYC, 1>,
		Field<rcc_cicr_e::HSIRDYC, 1>,
		Field<rcc_cicr_e::HSERDYC, 1>,
		Field<rcc_cicr_e::HSE_ready_Interrupt_Clear, 1>,
		Field<rcc_cicr_e::RC48RDYC, 1>,
		Field<rcc_cicr_e::PLL1RDYC, 1>,
		Field<rcc_cicr_e::PLL2RDYC, 1>,
		Field<rcc_cicr_e::PLL3RDYC, 1>,
		Field<rcc_cicr_e::LSECSSC, 1>,
		Field<rcc_cicr_e::HSECSSC, 1>,
		ReservedField<21>
	>;

	enum class rcc_bdcr_e
	{
		LSEON,
		LSERDY,
		LSEBYP,
		LSEDRV,
		LSECSSON,
		LSECSSD,
		RTCSRC,
		RTCEN,
		VSWRST,
	};

	using rcc_bdcr_t = Bit32<
		Field<rcc_bdcr_e::LSEON, 1>,
		Field<rcc_bdcr_e::LSERDY, 1>,
		Field<rcc_bdcr_e::LSEBYP, 1>,
		Field<rcc_bdcr_e::LSEDRV, 2>,
		Field<rcc_bdcr_e::LSECSSON, 1>,
		Field<rcc_bdcr_e::LSECSSD, 1>,
		ReservedField<1>,
		Field<rcc_bdcr_e::RTCSRC, 2>,
		ReservedField<5>,
		Field<rcc_bdcr_e::RTCEN, 1>,
		Field<rcc_bdcr_e::VSWRST, 1>,
		ReservedField<15>
	>;

	enum class rcc_csr_e
	{
		LSION,
		LSIRDY,
	};

	using rcc_csr_t = Bit32<
		Field<rcc_csr_e::LSION, 1>,
		Field<rcc_csr_e::LSIRDY, 1>,
		ReservedField<30>
	>;

	enum class rcc_ahb3rstr_e
	{
		MDMARST,
		DMA2DRST,
		JPGDECRST,
		FMCRST,
		QSPIRST,
		SDMMC1RST,
		CPURST,
	};

	using rcc_ahb3rstr_t = Bit32<
		Field<rcc_ahb3rstr_e::MDMARST, 1>,
		ReservedField<3>,
		Field<rcc_ahb3rstr_e::DMA2DRST, 1>,
		Field<rcc_ahb3rstr_e::JPGDECRST, 1>,
		ReservedField<6>,
		Field<rcc_ahb3rstr_e::FMCRST, 1>,
		ReservedField<1>,
		Field<rcc_ahb3rstr_e::QSPIRST, 1>,
		ReservedField<1>,
		Field<rcc_ahb3rstr_e::SDMMC1RST, 1>,
		ReservedField<14>,
		Field<rcc_ahb3rstr_e::CPURST, 1>
	>;

	enum class rcc_ahb1rstr_e
	{
		DMA1RST,
		DMA2RST,
		ADC12RST,
		ARTRST,
		ETH1MACRST,
		USB1OTGRST,
		USB2OTGRST,
	};

	using rcc_ahb1rstr_t = Bit32<
		Field<rcc_ahb1rstr_e::DMA1RST, 1>,
		Field<rcc_ahb1rstr_e::DMA2RST, 1>,
		ReservedField<3>,
		Field<rcc_ahb1rstr_e::ADC12RST, 1>,
		ReservedField<8>,
		Field<rcc_ahb1rstr_e::ARTRST, 1>,
		Field<rcc_ahb1rstr_e::ETH1MACRST, 1>,
		ReservedField<9>,
		Field<rcc_ahb1rstr_e::USB1OTGRST, 1>,
		ReservedField<1>,
		Field<rcc_ahb1rstr_e::USB2OTGRST, 1>,
		ReservedField<4>
	>;

	enum class rcc_ahb2rstr_e
	{
		CAMITFRST,
		CRYPTRST,
		HASHRST,
		RNGRST,
		SDMMC2RST,
	};

	using rcc_ahb2rstr_t = Bit32<
		Field<rcc_ahb2rstr_e::CAMITFRST, 1>,
		ReservedField<3>,
		Field<rcc_ahb2rstr_e::CRYPTRST, 1>,
		Field<rcc_ahb2rstr_e::HASHRST, 1>,
		Field<rcc_ahb2rstr_e::RNGRST, 1>,
		ReservedField<2>,
		Field<rcc_ahb2rstr_e::SDMMC2RST, 1>,
		ReservedField<22>
	>;

	enum class rcc_ahb4rstr_e
	{
		GPIOARST,
		GPIOBRST,
		GPIOCRST,
		GPIODRST,
		GPIOERST,
		GPIOFRST,
		GPIOGRST,
		GPIOHRST,
		GPIOIRST,
		GPIOJRST,
		GPIOKRST,
		CRCRST,
		BDMARST,
		ADC3RST,
		HSEMRST,
	};

	using rcc_ahb4rstr_t = Bit32<
		Field<rcc_ahb4rstr_e::GPIOARST, 1>,
		Field<rcc_ahb4rstr_e::GPIOBRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOCRST, 1>,
		Field<rcc_ahb4rstr_e::GPIODRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOERST, 1>,
		Field<rcc_ahb4rstr_e::GPIOFRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOGRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOHRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOIRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOJRST, 1>,
		Field<rcc_ahb4rstr_e::GPIOKRST, 1>,
		ReservedField<8>,
		Field<rcc_ahb4rstr_e::CRCRST, 1>,
		ReservedField<1>,
		Field<rcc_ahb4rstr_e::BDMARST, 1>,
		ReservedField<2>,
		Field<rcc_ahb4rstr_e::ADC3RST, 1>,
		Field<rcc_ahb4rstr_e::HSEMRST, 1>,
		ReservedField<6>
	>;

	enum class rcc_apb3rstr_e
	{
		LTDCRST,
	};

	using rcc_apb3rstr_t = Bit32<
		ReservedField<3>,
		Field<rcc_apb3rstr_e::LTDCRST, 1>,
		ReservedField<28>
	>;

	enum class rcc_apb1lrstr_e
	{
		TIM2RST,
		TIM3RST,
		TIM4RST,
		TIM5RST,
		TIM6RST,
		TIM7RST,
		TIM12RST,
		TIM13RST,
		TIM14RST,
		LPTIM1RST,
		SPI2RST,
		SPI3RST,
		SPDIFRXRST,
		USART2RST,
		USART3RST,
		UART4RST,
		UART5RST,
		I2C1RST,
		I2C2RST,
		I2C3RST,
		HDMICECRST,
		DAC12RST,
		USART7RST,
		USART8RST,
	};

	using rcc_apb1lrstr_t = Bit32<
		Field<rcc_apb1lrstr_e::TIM2RST, 1>,
		Field<rcc_apb1lrstr_e::TIM3RST, 1>,
		Field<rcc_apb1lrstr_e::TIM4RST, 1>,
		Field<rcc_apb1lrstr_e::TIM5RST, 1>,
		Field<rcc_apb1lrstr_e::TIM6RST, 1>,
		Field<rcc_apb1lrstr_e::TIM7RST, 1>,
		Field<rcc_apb1lrstr_e::TIM12RST, 1>,
		Field<rcc_apb1lrstr_e::TIM13RST, 1>,
		Field<rcc_apb1lrstr_e::TIM14RST, 1>,
		Field<rcc_apb1lrstr_e::LPTIM1RST, 1>,
		ReservedField<4>,
		Field<rcc_apb1lrstr_e::SPI2RST, 1>,
		Field<rcc_apb1lrstr_e::SPI3RST, 1>,
		Field<rcc_apb1lrstr_e::SPDIFRXRST, 1>,
		Field<rcc_apb1lrstr_e::USART2RST, 1>,
		Field<rcc_apb1lrstr_e::USART3RST, 1>,
		Field<rcc_apb1lrstr_e::UART4RST, 1>,
		Field<rcc_apb1lrstr_e::UART5RST, 1>,
		Field<rcc_apb1lrstr_e::I2C1RST, 1>,
		Field<rcc_apb1lrstr_e::I2C2RST, 1>,
		Field<rcc_apb1lrstr_e::I2C3RST, 1>,
		ReservedField<3>,
		Field<rcc_apb1lrstr_e::HDMICECRST, 1>,
		ReservedField<1>,
		Field<rcc_apb1lrstr_e::DAC12RST, 1>,
		Field<rcc_apb1lrstr_e::USART7RST, 1>,
		Field<rcc_apb1lrstr_e::USART8RST, 1>
	>;

	enum class rcc_apb1hrstr_e
	{
		CRSRST,
		SWPRST,
		OPAMPRST,
		MDIOSRST,
		FDCANRST,
	};

	using rcc_apb1hrstr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb1hrstr_e::CRSRST, 1>,
		Field<rcc_apb1hrstr_e::SWPRST, 1>,
		ReservedField<1>,
		Field<rcc_apb1hrstr_e::OPAMPRST, 1>,
		Field<rcc_apb1hrstr_e::MDIOSRST, 1>,
		ReservedField<2>,
		Field<rcc_apb1hrstr_e::FDCANRST, 1>,
		ReservedField<23>
	>;

	enum class rcc_apb2rstr_e
	{
		TIM1RST,
		TIM8RST,
		USART1RST,
		USART6RST,
		SPI1RST,
		SPI4RST,
		TIM15RST,
		TIM16RST,
		TIM17RST,
		SPI5RST,
		SAI1RST,
		SAI2RST,
		SAI3RST,
		DFSDM1RST,
		HRTIMRST,
	};

	using rcc_apb2rstr_t = Bit32<
		Field<rcc_apb2rstr_e::TIM1RST, 1>,
		Field<rcc_apb2rstr_e::TIM8RST, 1>,
		ReservedField<2>,
		Field<rcc_apb2rstr_e::USART1RST, 1>,
		Field<rcc_apb2rstr_e::USART6RST, 1>,
		ReservedField<6>,
		Field<rcc_apb2rstr_e::SPI1RST, 1>,
		Field<rcc_apb2rstr_e::SPI4RST, 1>,
		ReservedField<2>,
		Field<rcc_apb2rstr_e::TIM15RST, 1>,
		Field<rcc_apb2rstr_e::TIM16RST, 1>,
		Field<rcc_apb2rstr_e::TIM17RST, 1>,
		ReservedField<1>,
		Field<rcc_apb2rstr_e::SPI5RST, 1>,
		ReservedField<1>,
		Field<rcc_apb2rstr_e::SAI1RST, 1>,
		Field<rcc_apb2rstr_e::SAI2RST, 1>,
		Field<rcc_apb2rstr_e::SAI3RST, 1>,
		ReservedField<3>,
		Field<rcc_apb2rstr_e::DFSDM1RST, 1>,
		Field<rcc_apb2rstr_e::HRTIMRST, 1>,
		ReservedField<2>
	>;

	enum class rcc_apb4rstr_e
	{
		SYSCFGRST,
		LPUART1RST,
		SPI6RST,
		I2C4RST,
		LPTIM2RST,
		LPTIM3RST,
		LPTIM4RST,
		LPTIM5RST,
		COMP12RST,
		VREFRST,
		SAI4RST,
	};

	using rcc_apb4rstr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb4rstr_e::SYSCFGRST, 1>,
		ReservedField<1>,
		Field<rcc_apb4rstr_e::LPUART1RST, 1>,
		ReservedField<1>,
		Field<rcc_apb4rstr_e::SPI6RST, 1>,
		ReservedField<1>,
		Field<rcc_apb4rstr_e::I2C4RST, 1>,
		ReservedField<1>,
		Field<rcc_apb4rstr_e::LPTIM2RST, 1>,
		Field<rcc_apb4rstr_e::LPTIM3RST, 1>,
		Field<rcc_apb4rstr_e::LPTIM4RST, 1>,
		Field<rcc_apb4rstr_e::LPTIM5RST, 1>,
		ReservedField<1>,
		Field<rcc_apb4rstr_e::COMP12RST, 1>,
		Field<rcc_apb4rstr_e::VREFRST, 1>,
		ReservedField<5>,
		Field<rcc_apb4rstr_e::SAI4RST, 1>,
		ReservedField<10>
	>;

	enum class rcc_gcr_e
	{
		WW1RSC,
		WW2RSC,
		BOOT_C1,
		BOOT_C2,
	};

	using rcc_gcr_t = Bit32<
		Field<rcc_gcr_e::WW1RSC, 1>,
		Field<rcc_gcr_e::WW2RSC, 1>,
		Field<rcc_gcr_e::BOOT_C1, 1>,
		Field<rcc_gcr_e::BOOT_C2, 1>,
		ReservedField<28>
	>;

	enum class rcc_d3amr_e
	{
		BDMAAMEN,
		LPUART1AMEN,
		SPI6AMEN,
		I2C4AMEN,
		LPTIM2AMEN,
		LPTIM3AMEN,
		LPTIM4AMEN,
		LPTIM5AMEN,
		COMP12AMEN,
		VREFAMEN,
		RTCAMEN,
		CRCAMEN,
		SAI4AMEN,
		ADC3AMEN,
		BKPSRAMAMEN,
		SRAM4AMEN,
	};

	using rcc_d3amr_t = Bit32<
		Field<rcc_d3amr_e::BDMAAMEN, 1>,
		ReservedField<2>,
		Field<rcc_d3amr_e::LPUART1AMEN, 1>,
		ReservedField<1>,
		Field<rcc_d3amr_e::SPI6AMEN, 1>,
		ReservedField<1>,
		Field<rcc_d3amr_e::I2C4AMEN, 1>,
		ReservedField<1>,
		Field<rcc_d3amr_e::LPTIM2AMEN, 1>,
		Field<rcc_d3amr_e::LPTIM3AMEN, 1>,
		Field<rcc_d3amr_e::LPTIM4AMEN, 1>,
		Field<rcc_d3amr_e::LPTIM5AMEN, 1>,
		ReservedField<1>,
		Field<rcc_d3amr_e::COMP12AMEN, 1>,
		Field<rcc_d3amr_e::VREFAMEN, 1>,
		Field<rcc_d3amr_e::RTCAMEN, 1>,
		ReservedField<2>,
		Field<rcc_d3amr_e::CRCAMEN, 1>,
		ReservedField<1>,
		Field<rcc_d3amr_e::SAI4AMEN, 1>,
		ReservedField<2>,
		Field<rcc_d3amr_e::ADC3AMEN, 1>,
		ReservedField<3>,
		Field<rcc_d3amr_e::BKPSRAMAMEN, 1>,
		Field<rcc_d3amr_e::SRAM4AMEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_rsr_e
	{
		RMVF,
		C1RSTF,
		C2RSTF,
		D1RSTF,
		D2RSTF,
		BORRSTF,
		PINRSTF,
		PORRSTF,
		SFT1RSTF,
		SFT2RSTF,
		IWDG1RSTF,
		IWDG2RSTF,
		WWDG1RSTF,
		WWDG2RSTF,
		LPWR1RSTF,
		LPWR2RSTF,
	};

	using rcc_rsr_t = Bit32<
		ReservedField<16>,
		Field<rcc_rsr_e::RMVF, 1>,
		Field<rcc_rsr_e::C1RSTF, 1>,
		Field<rcc_rsr_e::C2RSTF, 1>,
		Field<rcc_rsr_e::D1RSTF, 1>,
		Field<rcc_rsr_e::D2RSTF, 1>,
		Field<rcc_rsr_e::BORRSTF, 1>,
		Field<rcc_rsr_e::PINRSTF, 1>,
		Field<rcc_rsr_e::PORRSTF, 1>,
		Field<rcc_rsr_e::SFT1RSTF, 1>,
		Field<rcc_rsr_e::SFT2RSTF, 1>,
		Field<rcc_rsr_e::IWDG1RSTF, 1>,
		Field<rcc_rsr_e::IWDG2RSTF, 1>,
		Field<rcc_rsr_e::WWDG1RSTF, 1>,
		Field<rcc_rsr_e::WWDG2RSTF, 1>,
		Field<rcc_rsr_e::LPWR1RSTF, 1>,
		Field<rcc_rsr_e::LPWR2RSTF, 1>
	>;

	enum class rcc_ahb3enr_e
	{
		MDMAEN,
		DMA2DEN,
		JPGDECEN,
		FLITFEN,
		FMCEN,
		QSPIEN,
		SDMMC1EN,
		DTCM1EN,
		DTCM2EN,
		ITCM1EN,
		AXISRAMEN,
	};

	using rcc_ahb3enr_t = Bit32<
		Field<rcc_ahb3enr_e::MDMAEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb3enr_e::DMA2DEN, 1>,
		Field<rcc_ahb3enr_e::JPGDECEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb3enr_e::FLITFEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb3enr_e::FMCEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb3enr_e::QSPIEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb3enr_e::SDMMC1EN, 1>,
		ReservedField<11>,
		Field<rcc_ahb3enr_e::DTCM1EN, 1>,
		Field<rcc_ahb3enr_e::DTCM2EN, 1>,
		Field<rcc_ahb3enr_e::ITCM1EN, 1>,
		Field<rcc_ahb3enr_e::AXISRAMEN, 1>
	>;

	enum class rcc_ahb1enr_e
	{
		DMA1EN,
		DMA2EN,
		ADC12EN,
		ARTEN,
		ETH1MACEN,
		ETH1TXEN,
		ETH1RXEN,
		USB1OTGHSEN,
		USB1OTGHSULPIEN,
		USB2OTGHSEN,
		USB2OTGHSULPIEN,
	};

	using rcc_ahb1enr_t = Bit32<
		Field<rcc_ahb1enr_e::DMA1EN, 1>,
		Field<rcc_ahb1enr_e::DMA2EN, 1>,
		ReservedField<3>,
		Field<rcc_ahb1enr_e::ADC12EN, 1>,
		ReservedField<8>,
		Field<rcc_ahb1enr_e::ARTEN, 1>,
		Field<rcc_ahb1enr_e::ETH1MACEN, 1>,
		Field<rcc_ahb1enr_e::ETH1TXEN, 1>,
		Field<rcc_ahb1enr_e::ETH1RXEN, 1>,
		ReservedField<7>,
		Field<rcc_ahb1enr_e::USB1OTGHSEN, 1>,
		Field<rcc_ahb1enr_e::USB1OTGHSULPIEN, 1>,
		Field<rcc_ahb1enr_e::USB2OTGHSEN, 1>,
		Field<rcc_ahb1enr_e::USB2OTGHSULPIEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_ahb2enr_e
	{
		DCMIEN,
		CRYPTEN,
		HASHEN,
		RNGEN,
		SDMMC2EN,
		SRAM1EN,
		SRAM2EN,
		SRAM3EN,
	};

	using rcc_ahb2enr_t = Bit32<
		Field<rcc_ahb2enr_e::DCMIEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb2enr_e::CRYPTEN, 1>,
		Field<rcc_ahb2enr_e::HASHEN, 1>,
		Field<rcc_ahb2enr_e::RNGEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb2enr_e::SDMMC2EN, 1>,
		ReservedField<19>,
		Field<rcc_ahb2enr_e::SRAM1EN, 1>,
		Field<rcc_ahb2enr_e::SRAM2EN, 1>,
		Field<rcc_ahb2enr_e::SRAM3EN, 1>
	>;

	enum class rcc_ahb4enr_e
	{
		GPIOAEN,
		GPIOBEN,
		GPIOCEN,
		GPIODEN,
		GPIOEEN,
		GPIOFEN,
		GPIOGEN,
		GPIOHEN,
		GPIOIEN,
		GPIOJEN,
		GPIOKEN,
		CRCEN,
		BDMAEN,
		ADC3EN,
		HSEMEN,
		BKPRAMEN,
	};

	using rcc_ahb4enr_t = Bit32<
		Field<rcc_ahb4enr_e::GPIOAEN, 1>,
		Field<rcc_ahb4enr_e::GPIOBEN, 1>,
		Field<rcc_ahb4enr_e::GPIOCEN, 1>,
		Field<rcc_ahb4enr_e::GPIODEN, 1>,
		Field<rcc_ahb4enr_e::GPIOEEN, 1>,
		Field<rcc_ahb4enr_e::GPIOFEN, 1>,
		Field<rcc_ahb4enr_e::GPIOGEN, 1>,
		Field<rcc_ahb4enr_e::GPIOHEN, 1>,
		Field<rcc_ahb4enr_e::GPIOIEN, 1>,
		Field<rcc_ahb4enr_e::GPIOJEN, 1>,
		Field<rcc_ahb4enr_e::GPIOKEN, 1>,
		ReservedField<8>,
		Field<rcc_ahb4enr_e::CRCEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb4enr_e::BDMAEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb4enr_e::ADC3EN, 1>,
		Field<rcc_ahb4enr_e::HSEMEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb4enr_e::BKPRAMEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_apb3enr_e
	{
		LTDCEN,
		WWDG1EN,
	};

	using rcc_apb3enr_t = Bit32<
		ReservedField<3>,
		Field<rcc_apb3enr_e::LTDCEN, 1>,
		ReservedField<2>,
		Field<rcc_apb3enr_e::WWDG1EN, 1>,
		ReservedField<25>
	>;

	enum class rcc_apb1lenr_e
	{
		TIM2EN,
		TIM3EN,
		TIM4EN,
		TIM5EN,
		TIM6EN,
		TIM7EN,
		TIM12EN,
		TIM13EN,
		TIM14EN,
		LPTIM1EN,
		WWDG2EN,
		SPI2EN,
		SPI3EN,
		SPDIFRXEN,
		USART2EN,
		USART3EN,
		UART4EN,
		UART5EN,
		I2C1EN,
		I2C2EN,
		I2C3EN,
		HDMICECEN,
		DAC12EN,
		USART7EN,
		USART8EN,
	};

	using rcc_apb1lenr_t = Bit32<
		Field<rcc_apb1lenr_e::TIM2EN, 1>,
		Field<rcc_apb1lenr_e::TIM3EN, 1>,
		Field<rcc_apb1lenr_e::TIM4EN, 1>,
		Field<rcc_apb1lenr_e::TIM5EN, 1>,
		Field<rcc_apb1lenr_e::TIM6EN, 1>,
		Field<rcc_apb1lenr_e::TIM7EN, 1>,
		Field<rcc_apb1lenr_e::TIM12EN, 1>,
		Field<rcc_apb1lenr_e::TIM13EN, 1>,
		Field<rcc_apb1lenr_e::TIM14EN, 1>,
		Field<rcc_apb1lenr_e::LPTIM1EN, 1>,
		ReservedField<1>,
		Field<rcc_apb1lenr_e::WWDG2EN, 1>,
		ReservedField<2>,
		Field<rcc_apb1lenr_e::SPI2EN, 1>,
		Field<rcc_apb1lenr_e::SPI3EN, 1>,
		Field<rcc_apb1lenr_e::SPDIFRXEN, 1>,
		Field<rcc_apb1lenr_e::USART2EN, 1>,
		Field<rcc_apb1lenr_e::USART3EN, 1>,
		Field<rcc_apb1lenr_e::UART4EN, 1>,
		Field<rcc_apb1lenr_e::UART5EN, 1>,
		Field<rcc_apb1lenr_e::I2C1EN, 1>,
		Field<rcc_apb1lenr_e::I2C2EN, 1>,
		Field<rcc_apb1lenr_e::I2C3EN, 1>,
		ReservedField<3>,
		Field<rcc_apb1lenr_e::HDMICECEN, 1>,
		ReservedField<1>,
		Field<rcc_apb1lenr_e::DAC12EN, 1>,
		Field<rcc_apb1lenr_e::USART7EN, 1>,
		Field<rcc_apb1lenr_e::USART8EN, 1>
	>;

	enum class rcc_apb1henr_e
	{
		CRSEN,
		SWPEN,
		OPAMPEN,
		MDIOSEN,
		FDCANEN,
	};

	using rcc_apb1henr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb1henr_e::CRSEN, 1>,
		Field<rcc_apb1henr_e::SWPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb1henr_e::OPAMPEN, 1>,
		Field<rcc_apb1henr_e::MDIOSEN, 1>,
		ReservedField<2>,
		Field<rcc_apb1henr_e::FDCANEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_apb2enr_e
	{
		TIM1EN,
		TIM8EN,
		USART1EN,
		USART6EN,
		SPI1EN,
		SPI4EN,
		TIM15EN,
		TIM16EN,
		TIM17EN,
		SPI5EN,
		SAI1EN,
		SAI2EN,
		SAI3EN,
		DFSDM1EN,
		HRTIMEN,
	};

	using rcc_apb2enr_t = Bit32<
		Field<rcc_apb2enr_e::TIM1EN, 1>,
		Field<rcc_apb2enr_e::TIM8EN, 1>,
		ReservedField<2>,
		Field<rcc_apb2enr_e::USART1EN, 1>,
		Field<rcc_apb2enr_e::USART6EN, 1>,
		ReservedField<6>,
		Field<rcc_apb2enr_e::SPI1EN, 1>,
		Field<rcc_apb2enr_e::SPI4EN, 1>,
		ReservedField<2>,
		Field<rcc_apb2enr_e::TIM15EN, 1>,
		Field<rcc_apb2enr_e::TIM16EN, 1>,
		Field<rcc_apb2enr_e::TIM17EN, 1>,
		ReservedField<1>,
		Field<rcc_apb2enr_e::SPI5EN, 1>,
		ReservedField<1>,
		Field<rcc_apb2enr_e::SAI1EN, 1>,
		Field<rcc_apb2enr_e::SAI2EN, 1>,
		Field<rcc_apb2enr_e::SAI3EN, 1>,
		ReservedField<3>,
		Field<rcc_apb2enr_e::DFSDM1EN, 1>,
		Field<rcc_apb2enr_e::HRTIMEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_apb4enr_e
	{
		SYSCFGEN,
		LPUART1EN,
		SPI6EN,
		I2C4EN,
		LPTIM2EN,
		LPTIM3EN,
		LPTIM4EN,
		LPTIM5EN,
		COMP12EN,
		VREFEN,
		RTCAPBEN,
		SAI4EN,
	};

	using rcc_apb4enr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb4enr_e::SYSCFGEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4enr_e::LPUART1EN, 1>,
		ReservedField<1>,
		Field<rcc_apb4enr_e::SPI6EN, 1>,
		ReservedField<1>,
		Field<rcc_apb4enr_e::I2C4EN, 1>,
		ReservedField<1>,
		Field<rcc_apb4enr_e::LPTIM2EN, 1>,
		Field<rcc_apb4enr_e::LPTIM3EN, 1>,
		Field<rcc_apb4enr_e::LPTIM4EN, 1>,
		Field<rcc_apb4enr_e::LPTIM5EN, 1>,
		ReservedField<1>,
		Field<rcc_apb4enr_e::COMP12EN, 1>,
		Field<rcc_apb4enr_e::VREFEN, 1>,
		Field<rcc_apb4enr_e::RTCAPBEN, 1>,
		ReservedField<4>,
		Field<rcc_apb4enr_e::SAI4EN, 1>,
		ReservedField<10>
	>;

	enum class rcc_ahb3lpenr_e
	{
		MDMALPEN,
		DMA2DLPEN,
		JPGDECLPEN,
		FLITFLPEN,
		FMCLPEN,
		QSPILPEN,
		SDMMC1LPEN,
		D1DTCM1LPEN,
		DTCM2LPEN,
		ITCMLPEN,
		AXISRAMLPEN,
	};

	using rcc_ahb3lpenr_t = Bit32<
		Field<rcc_ahb3lpenr_e::MDMALPEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb3lpenr_e::DMA2DLPEN, 1>,
		Field<rcc_ahb3lpenr_e::JPGDECLPEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb3lpenr_e::FLITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb3lpenr_e::FMCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb3lpenr_e::QSPILPEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb3lpenr_e::SDMMC1LPEN, 1>,
		ReservedField<11>,
		Field<rcc_ahb3lpenr_e::D1DTCM1LPEN, 1>,
		Field<rcc_ahb3lpenr_e::DTCM2LPEN, 1>,
		Field<rcc_ahb3lpenr_e::ITCMLPEN, 1>,
		Field<rcc_ahb3lpenr_e::AXISRAMLPEN, 1>
	>;

	enum class rcc_ahb1lpenr_e
	{
		DMA1LPEN,
		DMA2LPEN,
		ADC12LPEN,
		ARTLPEN,
		ETH1MACLPEN,
		ETH1TXLPEN,
		ETH1RXLPEN,
		USB1OTGLPEN,
		USB1ULPILPEN,
		USB2OTGLPEN,
		USB2ULPILPEN,
	};

	using rcc_ahb1lpenr_t = Bit32<
		Field<rcc_ahb1lpenr_e::DMA1LPEN, 1>,
		Field<rcc_ahb1lpenr_e::DMA2LPEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb1lpenr_e::ADC12LPEN, 1>,
		ReservedField<8>,
		Field<rcc_ahb1lpenr_e::ARTLPEN, 1>,
		Field<rcc_ahb1lpenr_e::ETH1MACLPEN, 1>,
		Field<rcc_ahb1lpenr_e::ETH1TXLPEN, 1>,
		Field<rcc_ahb1lpenr_e::ETH1RXLPEN, 1>,
		ReservedField<7>,
		Field<rcc_ahb1lpenr_e::USB1OTGLPEN, 1>,
		Field<rcc_ahb1lpenr_e::USB1ULPILPEN, 1>,
		Field<rcc_ahb1lpenr_e::USB2OTGLPEN, 1>,
		Field<rcc_ahb1lpenr_e::USB2ULPILPEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_ahb2lpenr_e
	{
		CAMITFLPEN,
		CRYPTLPEN,
		HASHLPEN,
		RNGLPEN,
		SDMMC2LPEN,
		SRAM1LPEN,
		SRAM2LPEN,
		SRAM3LPEN,
	};

	using rcc_ahb2lpenr_t = Bit32<
		Field<rcc_ahb2lpenr_e::CAMITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb2lpenr_e::CRYPTLPEN, 1>,
		Field<rcc_ahb2lpenr_e::HASHLPEN, 1>,
		Field<rcc_ahb2lpenr_e::RNGLPEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb2lpenr_e::SDMMC2LPEN, 1>,
		ReservedField<19>,
		Field<rcc_ahb2lpenr_e::SRAM1LPEN, 1>,
		Field<rcc_ahb2lpenr_e::SRAM2LPEN, 1>,
		Field<rcc_ahb2lpenr_e::SRAM3LPEN, 1>
	>;

	enum class rcc_ahb4lpenr_e
	{
		GPIOALPEN,
		GPIOBLPEN,
		GPIOCLPEN,
		GPIODLPEN,
		GPIOELPEN,
		GPIOFLPEN,
		GPIOGLPEN,
		GPIOHLPEN,
		GPIOILPEN,
		GPIOJLPEN,
		GPIOKLPEN,
		CRCLPEN,
		BDMALPEN,
		ADC3LPEN,
		BKPRAMLPEN,
		SRAM4LPEN,
	};

	using rcc_ahb4lpenr_t = Bit32<
		Field<rcc_ahb4lpenr_e::GPIOALPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOBLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOCLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIODLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOELPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOFLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOGLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOHLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOILPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOJLPEN, 1>,
		Field<rcc_ahb4lpenr_e::GPIOKLPEN, 1>,
		ReservedField<8>,
		Field<rcc_ahb4lpenr_e::CRCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_ahb4lpenr_e::BDMALPEN, 1>,
		ReservedField<2>,
		Field<rcc_ahb4lpenr_e::ADC3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_ahb4lpenr_e::BKPRAMLPEN, 1>,
		Field<rcc_ahb4lpenr_e::SRAM4LPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_apb3lpenr_e
	{
		LTDCLPEN,
		WWDG1LPEN,
	};

	using rcc_apb3lpenr_t = Bit32<
		ReservedField<3>,
		Field<rcc_apb3lpenr_e::LTDCLPEN, 1>,
		ReservedField<2>,
		Field<rcc_apb3lpenr_e::WWDG1LPEN, 1>,
		ReservedField<25>
	>;

	enum class rcc_apb1llpenr_e
	{
		TIM2LPEN,
		TIM3LPEN,
		TIM4LPEN,
		TIM5LPEN,
		TIM6LPEN,
		TIM7LPEN,
		TIM12LPEN,
		TIM13LPEN,
		TIM14LPEN,
		LPTIM1LPEN,
		WWDG2LPEN,
		SPI2LPEN,
		SPI3LPEN,
		SPDIFRXLPEN,
		USART2LPEN,
		USART3LPEN,
		UART4LPEN,
		UART5LPEN,
		I2C1LPEN,
		I2C2LPEN,
		I2C3LPEN,
		HDMICECLPEN,
		DAC12LPEN,
		USART7LPEN,
		USART8LPEN,
	};

	using rcc_apb1llpenr_t = Bit32<
		Field<rcc_apb1llpenr_e::TIM2LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM3LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM4LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM5LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM6LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM7LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM12LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM13LPEN, 1>,
		Field<rcc_apb1llpenr_e::TIM14LPEN, 1>,
		Field<rcc_apb1llpenr_e::LPTIM1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb1llpenr_e::WWDG2LPEN, 1>,
		ReservedField<2>,
		Field<rcc_apb1llpenr_e::SPI2LPEN, 1>,
		Field<rcc_apb1llpenr_e::SPI3LPEN, 1>,
		Field<rcc_apb1llpenr_e::SPDIFRXLPEN, 1>,
		Field<rcc_apb1llpenr_e::USART2LPEN, 1>,
		Field<rcc_apb1llpenr_e::USART3LPEN, 1>,
		Field<rcc_apb1llpenr_e::UART4LPEN, 1>,
		Field<rcc_apb1llpenr_e::UART5LPEN, 1>,
		Field<rcc_apb1llpenr_e::I2C1LPEN, 1>,
		Field<rcc_apb1llpenr_e::I2C2LPEN, 1>,
		Field<rcc_apb1llpenr_e::I2C3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_apb1llpenr_e::HDMICECLPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb1llpenr_e::DAC12LPEN, 1>,
		Field<rcc_apb1llpenr_e::USART7LPEN, 1>,
		Field<rcc_apb1llpenr_e::USART8LPEN, 1>
	>;

	enum class rcc_apb1hlpenr_e
	{
		CRSLPEN,
		SWPLPEN,
		OPAMPLPEN,
		MDIOSLPEN,
		FDCANLPEN,
	};

	using rcc_apb1hlpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb1hlpenr_e::CRSLPEN, 1>,
		Field<rcc_apb1hlpenr_e::SWPLPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb1hlpenr_e::OPAMPLPEN, 1>,
		Field<rcc_apb1hlpenr_e::MDIOSLPEN, 1>,
		ReservedField<2>,
		Field<rcc_apb1hlpenr_e::FDCANLPEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_apb2lpenr_e
	{
		TIM1LPEN,
		TIM8LPEN,
		USART1LPEN,
		USART6LPEN,
		SPI1LPEN,
		SPI4LPEN,
		TIM15LPEN,
		TIM16LPEN,
		TIM17LPEN,
		SPI5LPEN,
		SAI1LPEN,
		SAI2LPEN,
		SAI3LPEN,
		DFSDM1LPEN,
		HRTIMLPEN,
	};

	using rcc_apb2lpenr_t = Bit32<
		Field<rcc_apb2lpenr_e::TIM1LPEN, 1>,
		Field<rcc_apb2lpenr_e::TIM8LPEN, 1>,
		ReservedField<2>,
		Field<rcc_apb2lpenr_e::USART1LPEN, 1>,
		Field<rcc_apb2lpenr_e::USART6LPEN, 1>,
		ReservedField<6>,
		Field<rcc_apb2lpenr_e::SPI1LPEN, 1>,
		Field<rcc_apb2lpenr_e::SPI4LPEN, 1>,
		ReservedField<2>,
		Field<rcc_apb2lpenr_e::TIM15LPEN, 1>,
		Field<rcc_apb2lpenr_e::TIM16LPEN, 1>,
		Field<rcc_apb2lpenr_e::TIM17LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb2lpenr_e::SPI5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb2lpenr_e::SAI1LPEN, 1>,
		Field<rcc_apb2lpenr_e::SAI2LPEN, 1>,
		Field<rcc_apb2lpenr_e::SAI3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_apb2lpenr_e::DFSDM1LPEN, 1>,
		Field<rcc_apb2lpenr_e::HRTIMLPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_apb4lpenr_e
	{
		SYSCFGLPEN,
		LPUART1LPEN,
		SPI6LPEN,
		I2C4LPEN,
		LPTIM2LPEN,
		LPTIM3LPEN,
		LPTIM4LPEN,
		LPTIM5LPEN,
		COMP12LPEN,
		VREFLPEN,
		RTCAPBLPEN,
		SAI4LPEN,
	};

	using rcc_apb4lpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::SYSCFGLPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::LPUART1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::SPI6LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::I2C4LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::LPTIM2LPEN, 1>,
		Field<rcc_apb4lpenr_e::LPTIM3LPEN, 1>,
		Field<rcc_apb4lpenr_e::LPTIM4LPEN, 1>,
		Field<rcc_apb4lpenr_e::LPTIM5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_apb4lpenr_e::COMP12LPEN, 1>,
		Field<rcc_apb4lpenr_e::VREFLPEN, 1>,
		Field<rcc_apb4lpenr_e::RTCAPBLPEN, 1>,
		ReservedField<4>,
		Field<rcc_apb4lpenr_e::SAI4LPEN, 1>,
		ReservedField<10>
	>;

	enum class rcc_c1_rsr_e
	{
		RMVF,
		C1RSTF,
		C2RSTF,
		D1RSTF,
		D2RSTF,
		BORRSTF,
		PINRSTF,
		PORRSTF,
		SFT1RSTF,
		SFT2RSTF,
		IWDG1RSTF,
		IWDG2RSTF,
		WWDG1RSTF,
		WWDG2RSTF,
		LPWR1RSTF,
		LPWR2RSTF,
	};

	using rcc_c1_rsr_t = Bit32<
		ReservedField<16>,
		Field<rcc_c1_rsr_e::RMVF, 1>,
		Field<rcc_c1_rsr_e::C1RSTF, 1>,
		Field<rcc_c1_rsr_e::C2RSTF, 1>,
		Field<rcc_c1_rsr_e::D1RSTF, 1>,
		Field<rcc_c1_rsr_e::D2RSTF, 1>,
		Field<rcc_c1_rsr_e::BORRSTF, 1>,
		Field<rcc_c1_rsr_e::PINRSTF, 1>,
		Field<rcc_c1_rsr_e::PORRSTF, 1>,
		Field<rcc_c1_rsr_e::SFT1RSTF, 1>,
		Field<rcc_c1_rsr_e::SFT2RSTF, 1>,
		Field<rcc_c1_rsr_e::IWDG1RSTF, 1>,
		Field<rcc_c1_rsr_e::IWDG2RSTF, 1>,
		Field<rcc_c1_rsr_e::WWDG1RSTF, 1>,
		Field<rcc_c1_rsr_e::WWDG2RSTF, 1>,
		Field<rcc_c1_rsr_e::LPWR1RSTF, 1>,
		Field<rcc_c1_rsr_e::LPWR2RSTF, 1>
	>;

	enum class rcc_c1_ahb3enr_e
	{
		MDMAEN,
		DMA2DEN,
		JPGDECEN,
		FLITFEN,
		FMCEN,
		QSPIEN,
		SDMMC1EN,
		DTCM1EN,
		DTCM2EN,
		ITCM1EN,
		AXISRAMEN,
	};

	using rcc_c1_ahb3enr_t = Bit32<
		Field<rcc_c1_ahb3enr_e::MDMAEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb3enr_e::DMA2DEN, 1>,
		Field<rcc_c1_ahb3enr_e::JPGDECEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb3enr_e::FLITFEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb3enr_e::FMCEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb3enr_e::QSPIEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb3enr_e::SDMMC1EN, 1>,
		ReservedField<11>,
		Field<rcc_c1_ahb3enr_e::DTCM1EN, 1>,
		Field<rcc_c1_ahb3enr_e::DTCM2EN, 1>,
		Field<rcc_c1_ahb3enr_e::ITCM1EN, 1>,
		Field<rcc_c1_ahb3enr_e::AXISRAMEN, 1>
	>;

	enum class rcc_c1_ahb1enr_e
	{
		DMA1EN,
		DMA2EN,
		ADC12EN,
		ARTEN,
		ETH1MACEN,
		ETH1TXEN,
		ETH1RXEN,
		USB1OTGHSEN,
		USB1OTGHSULPIEN,
		USB2OTGHSEN,
		USB2OTGHSULPIEN,
	};

	using rcc_c1_ahb1enr_t = Bit32<
		Field<rcc_c1_ahb1enr_e::DMA1EN, 1>,
		Field<rcc_c1_ahb1enr_e::DMA2EN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb1enr_e::ADC12EN, 1>,
		ReservedField<8>,
		Field<rcc_c1_ahb1enr_e::ARTEN, 1>,
		Field<rcc_c1_ahb1enr_e::ETH1MACEN, 1>,
		Field<rcc_c1_ahb1enr_e::ETH1TXEN, 1>,
		Field<rcc_c1_ahb1enr_e::ETH1RXEN, 1>,
		ReservedField<7>,
		Field<rcc_c1_ahb1enr_e::USB1OTGHSEN, 1>,
		Field<rcc_c1_ahb1enr_e::USB1OTGHSULPIEN, 1>,
		Field<rcc_c1_ahb1enr_e::USB2OTGHSEN, 1>,
		Field<rcc_c1_ahb1enr_e::USB2OTGHSULPIEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c1_ahb2enr_e
	{
		DCMIEN,
		CRYPTEN,
		HASHEN,
		RNGEN,
		SDMMC2EN,
		SRAM1EN,
		SRAM2EN,
		SRAM3EN,
	};

	using rcc_c1_ahb2enr_t = Bit32<
		Field<rcc_c1_ahb2enr_e::DCMIEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb2enr_e::CRYPTEN, 1>,
		Field<rcc_c1_ahb2enr_e::HASHEN, 1>,
		Field<rcc_c1_ahb2enr_e::RNGEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb2enr_e::SDMMC2EN, 1>,
		ReservedField<19>,
		Field<rcc_c1_ahb2enr_e::SRAM1EN, 1>,
		Field<rcc_c1_ahb2enr_e::SRAM2EN, 1>,
		Field<rcc_c1_ahb2enr_e::SRAM3EN, 1>
	>;

	enum class rcc_c1_ahb4enr_e
	{
		GPIOAEN,
		GPIOBEN,
		GPIOCEN,
		GPIODEN,
		GPIOEEN,
		GPIOFEN,
		GPIOGEN,
		GPIOHEN,
		GPIOIEN,
		GPIOJEN,
		GPIOKEN,
		CRCEN,
		BDMAEN,
		ADC3EN,
		HSEMEN,
		BKPRAMEN,
	};

	using rcc_c1_ahb4enr_t = Bit32<
		Field<rcc_c1_ahb4enr_e::GPIOAEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOBEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOCEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIODEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOEEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOFEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOGEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOHEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOIEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOJEN, 1>,
		Field<rcc_c1_ahb4enr_e::GPIOKEN, 1>,
		ReservedField<8>,
		Field<rcc_c1_ahb4enr_e::CRCEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb4enr_e::BDMAEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb4enr_e::ADC3EN, 1>,
		Field<rcc_c1_ahb4enr_e::HSEMEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb4enr_e::BKPRAMEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c1_apb3enr_e
	{
		LTDCEN,
		WWDG1EN,
	};

	using rcc_c1_apb3enr_t = Bit32<
		ReservedField<3>,
		Field<rcc_c1_apb3enr_e::LTDCEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb3enr_e::WWDG1EN, 1>,
		ReservedField<25>
	>;

	enum class rcc_c1_apb1lenr_e
	{
		TIM2EN,
		TIM3EN,
		TIM4EN,
		TIM5EN,
		TIM6EN,
		TIM7EN,
		TIM12EN,
		TIM13EN,
		TIM14EN,
		LPTIM1EN,
		WWDG2EN,
		SPI2EN,
		SPI3EN,
		SPDIFRXEN,
		USART2EN,
		USART3EN,
		UART4EN,
		UART5EN,
		I2C1EN,
		I2C2EN,
		I2C3EN,
		HDMICECEN,
		DAC12EN,
		USART7EN,
		USART8EN,
	};

	using rcc_c1_apb1lenr_t = Bit32<
		Field<rcc_c1_apb1lenr_e::TIM2EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM3EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM4EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM5EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM6EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM7EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM12EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM13EN, 1>,
		Field<rcc_c1_apb1lenr_e::TIM14EN, 1>,
		Field<rcc_c1_apb1lenr_e::LPTIM1EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1lenr_e::WWDG2EN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb1lenr_e::SPI2EN, 1>,
		Field<rcc_c1_apb1lenr_e::SPI3EN, 1>,
		Field<rcc_c1_apb1lenr_e::SPDIFRXEN, 1>,
		Field<rcc_c1_apb1lenr_e::USART2EN, 1>,
		Field<rcc_c1_apb1lenr_e::USART3EN, 1>,
		Field<rcc_c1_apb1lenr_e::UART4EN, 1>,
		Field<rcc_c1_apb1lenr_e::UART5EN, 1>,
		Field<rcc_c1_apb1lenr_e::I2C1EN, 1>,
		Field<rcc_c1_apb1lenr_e::I2C2EN, 1>,
		Field<rcc_c1_apb1lenr_e::I2C3EN, 1>,
		ReservedField<3>,
		Field<rcc_c1_apb1lenr_e::HDMICECEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1lenr_e::DAC12EN, 1>,
		Field<rcc_c1_apb1lenr_e::USART7EN, 1>,
		Field<rcc_c1_apb1lenr_e::USART8EN, 1>
	>;

	enum class rcc_c1_apb1henr_e
	{
		CRSEN,
		SWPEN,
		OPAMPEN,
		MDIOSEN,
		FDCANEN,
	};

	using rcc_c1_apb1henr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c1_apb1henr_e::CRSEN, 1>,
		Field<rcc_c1_apb1henr_e::SWPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1henr_e::OPAMPEN, 1>,
		Field<rcc_c1_apb1henr_e::MDIOSEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb1henr_e::FDCANEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_c1_apb2enr_e
	{
		TIM1EN,
		TIM8EN,
		USART1EN,
		USART6EN,
		SPI1EN,
		SPI4EN,
		TIM15EN,
		TIM16EN,
		TIM17EN,
		SPI5EN,
		SAI1EN,
		SAI2EN,
		SAI3EN,
		DFSDM1EN,
		HRTIMEN,
	};

	using rcc_c1_apb2enr_t = Bit32<
		Field<rcc_c1_apb2enr_e::TIM1EN, 1>,
		Field<rcc_c1_apb2enr_e::TIM8EN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb2enr_e::USART1EN, 1>,
		Field<rcc_c1_apb2enr_e::USART6EN, 1>,
		ReservedField<6>,
		Field<rcc_c1_apb2enr_e::SPI1EN, 1>,
		Field<rcc_c1_apb2enr_e::SPI4EN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb2enr_e::TIM15EN, 1>,
		Field<rcc_c1_apb2enr_e::TIM16EN, 1>,
		Field<rcc_c1_apb2enr_e::TIM17EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb2enr_e::SPI5EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb2enr_e::SAI1EN, 1>,
		Field<rcc_c1_apb2enr_e::SAI2EN, 1>,
		Field<rcc_c1_apb2enr_e::SAI3EN, 1>,
		ReservedField<3>,
		Field<rcc_c1_apb2enr_e::DFSDM1EN, 1>,
		Field<rcc_c1_apb2enr_e::HRTIMEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c1_apb4enr_e
	{
		SYSCFGEN,
		LPUART1EN,
		SPI6EN,
		I2C4EN,
		LPTIM2EN,
		LPTIM3EN,
		LPTIM4EN,
		LPTIM5EN,
		COMP12EN,
		VREFEN,
		RTCAPBEN,
		SAI4EN,
	};

	using rcc_c1_apb4enr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::SYSCFGEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::LPUART1EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::SPI6EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::I2C4EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::LPTIM2EN, 1>,
		Field<rcc_c1_apb4enr_e::LPTIM3EN, 1>,
		Field<rcc_c1_apb4enr_e::LPTIM4EN, 1>,
		Field<rcc_c1_apb4enr_e::LPTIM5EN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4enr_e::COMP12EN, 1>,
		Field<rcc_c1_apb4enr_e::VREFEN, 1>,
		Field<rcc_c1_apb4enr_e::RTCAPBEN, 1>,
		ReservedField<4>,
		Field<rcc_c1_apb4enr_e::SAI4EN, 1>,
		ReservedField<10>
	>;

	enum class rcc_c1_ahb3lpenr_e
	{
		MDMALPEN,
		DMA2DLPEN,
		JPGDECLPEN,
		FLITFLPEN,
		FMCLPEN,
		QSPILPEN,
		SDMMC1LPEN,
		D1DTCM1LPEN,
		DTCM2LPEN,
		ITCMLPEN,
		AXISRAMLPEN,
	};

	using rcc_c1_ahb3lpenr_t = Bit32<
		Field<rcc_c1_ahb3lpenr_e::MDMALPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb3lpenr_e::DMA2DLPEN, 1>,
		Field<rcc_c1_ahb3lpenr_e::JPGDECLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb3lpenr_e::FLITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb3lpenr_e::FMCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb3lpenr_e::QSPILPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb3lpenr_e::SDMMC1LPEN, 1>,
		ReservedField<11>,
		Field<rcc_c1_ahb3lpenr_e::D1DTCM1LPEN, 1>,
		Field<rcc_c1_ahb3lpenr_e::DTCM2LPEN, 1>,
		Field<rcc_c1_ahb3lpenr_e::ITCMLPEN, 1>,
		Field<rcc_c1_ahb3lpenr_e::AXISRAMLPEN, 1>
	>;

	enum class rcc_c1_ahb1lpenr_e
	{
		DMA1LPEN,
		DMA2LPEN,
		ADC12LPEN,
		ARTLPEN,
		ETH1MACLPEN,
		ETH1TXLPEN,
		ETH1RXLPEN,
		USB1OTGLPEN,
		USB1ULPILPEN,
		USB2OTGLPEN,
		USB2ULPILPEN,
	};

	using rcc_c1_ahb1lpenr_t = Bit32<
		Field<rcc_c1_ahb1lpenr_e::DMA1LPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::DMA2LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb1lpenr_e::ADC12LPEN, 1>,
		ReservedField<8>,
		Field<rcc_c1_ahb1lpenr_e::ARTLPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::ETH1MACLPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::ETH1TXLPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::ETH1RXLPEN, 1>,
		ReservedField<7>,
		Field<rcc_c1_ahb1lpenr_e::USB1OTGLPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::USB1ULPILPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::USB2OTGLPEN, 1>,
		Field<rcc_c1_ahb1lpenr_e::USB2ULPILPEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c1_ahb2lpenr_e
	{
		CAMITFLPEN,
		CRYPTLPEN,
		HASHLPEN,
		RNGLPEN,
		SDMMC2LPEN,
		SRAM1LPEN,
		SRAM2LPEN,
		SRAM3LPEN,
	};

	using rcc_c1_ahb2lpenr_t = Bit32<
		Field<rcc_c1_ahb2lpenr_e::CAMITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb2lpenr_e::CRYPTLPEN, 1>,
		Field<rcc_c1_ahb2lpenr_e::HASHLPEN, 1>,
		Field<rcc_c1_ahb2lpenr_e::RNGLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb2lpenr_e::SDMMC2LPEN, 1>,
		ReservedField<19>,
		Field<rcc_c1_ahb2lpenr_e::SRAM1LPEN, 1>,
		Field<rcc_c1_ahb2lpenr_e::SRAM2LPEN, 1>,
		Field<rcc_c1_ahb2lpenr_e::SRAM3LPEN, 1>
	>;

	enum class rcc_c1_ahb4lpenr_e
	{
		GPIOALPEN,
		GPIOBLPEN,
		GPIOCLPEN,
		GPIODLPEN,
		GPIOELPEN,
		GPIOFLPEN,
		GPIOGLPEN,
		GPIOHLPEN,
		GPIOILPEN,
		GPIOJLPEN,
		GPIOKLPEN,
		CRCLPEN,
		BDMALPEN,
		ADC3LPEN,
		BKPRAMLPEN,
		SRAM4LPEN,
	};

	using rcc_c1_ahb4lpenr_t = Bit32<
		Field<rcc_c1_ahb4lpenr_e::GPIOALPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOBLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOCLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIODLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOELPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOFLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOGLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOHLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOILPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOJLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::GPIOKLPEN, 1>,
		ReservedField<8>,
		Field<rcc_c1_ahb4lpenr_e::CRCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_ahb4lpenr_e::BDMALPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_ahb4lpenr_e::ADC3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_ahb4lpenr_e::BKPRAMLPEN, 1>,
		Field<rcc_c1_ahb4lpenr_e::SRAM4LPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c1_apb3lpenr_e
	{
		LTDCLPEN,
		WWDG1LPEN,
	};

	using rcc_c1_apb3lpenr_t = Bit32<
		ReservedField<3>,
		Field<rcc_c1_apb3lpenr_e::LTDCLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb3lpenr_e::WWDG1LPEN, 1>,
		ReservedField<25>
	>;

	enum class rcc_c1_apb1llpenr_e
	{
		TIM2LPEN,
		TIM3LPEN,
		TIM4LPEN,
		TIM5LPEN,
		TIM6LPEN,
		TIM7LPEN,
		TIM12LPEN,
		TIM13LPEN,
		TIM14LPEN,
		LPTIM1LPEN,
		WWDG2LPEN,
		SPI2LPEN,
		SPI3LPEN,
		SPDIFRXLPEN,
		USART2LPEN,
		USART3LPEN,
		UART4LPEN,
		UART5LPEN,
		I2C1LPEN,
		I2C2LPEN,
		I2C3LPEN,
		HDMICECLPEN,
		DAC12LPEN,
		USART7LPEN,
		USART8LPEN,
	};

	using rcc_c1_apb1llpenr_t = Bit32<
		Field<rcc_c1_apb1llpenr_e::TIM2LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM3LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM4LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM5LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM6LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM7LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM12LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM13LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::TIM14LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::LPTIM1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1llpenr_e::WWDG2LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb1llpenr_e::SPI2LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::SPI3LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::SPDIFRXLPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::USART2LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::USART3LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::UART4LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::UART5LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::I2C1LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::I2C2LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::I2C3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_apb1llpenr_e::HDMICECLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1llpenr_e::DAC12LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::USART7LPEN, 1>,
		Field<rcc_c1_apb1llpenr_e::USART8LPEN, 1>
	>;

	enum class rcc_c1_apb1hlpenr_e
	{
		CRSLPEN,
		SWPLPEN,
		OPAMPLPEN,
		MDIOSLPEN,
		FDCANLPEN,
	};

	using rcc_c1_apb1hlpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c1_apb1hlpenr_e::CRSLPEN, 1>,
		Field<rcc_c1_apb1hlpenr_e::SWPLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb1hlpenr_e::OPAMPLPEN, 1>,
		Field<rcc_c1_apb1hlpenr_e::MDIOSLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb1hlpenr_e::FDCANLPEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_c1_apb2lpenr_e
	{
		TIM1LPEN,
		TIM8LPEN,
		USART1LPEN,
		USART6LPEN,
		SPI1LPEN,
		SPI4LPEN,
		TIM15LPEN,
		TIM16LPEN,
		TIM17LPEN,
		SPI5LPEN,
		SAI1LPEN,
		SAI2LPEN,
		SAI3LPEN,
		DFSDM1LPEN,
		HRTIMLPEN,
	};

	using rcc_c1_apb2lpenr_t = Bit32<
		Field<rcc_c1_apb2lpenr_e::TIM1LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::TIM8LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb2lpenr_e::USART1LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::USART6LPEN, 1>,
		ReservedField<6>,
		Field<rcc_c1_apb2lpenr_e::SPI1LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::SPI4LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c1_apb2lpenr_e::TIM15LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::TIM16LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::TIM17LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb2lpenr_e::SPI5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb2lpenr_e::SAI1LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::SAI2LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::SAI3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c1_apb2lpenr_e::DFSDM1LPEN, 1>,
		Field<rcc_c1_apb2lpenr_e::HRTIMLPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c1_apb4lpenr_e
	{
		SYSCFGLPEN,
		LPUART1LPEN,
		SPI6LPEN,
		I2C4LPEN,
		LPTIM2LPEN,
		LPTIM3LPEN,
		LPTIM4LPEN,
		LPTIM5LPEN,
		COMP12LPEN,
		VREFLPEN,
		RTCAPBLPEN,
		SAI4LPEN,
	};

	using rcc_c1_apb4lpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::SYSCFGLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::LPUART1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::SPI6LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::I2C4LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::LPTIM2LPEN, 1>,
		Field<rcc_c1_apb4lpenr_e::LPTIM3LPEN, 1>,
		Field<rcc_c1_apb4lpenr_e::LPTIM4LPEN, 1>,
		Field<rcc_c1_apb4lpenr_e::LPTIM5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c1_apb4lpenr_e::COMP12LPEN, 1>,
		Field<rcc_c1_apb4lpenr_e::VREFLPEN, 1>,
		Field<rcc_c1_apb4lpenr_e::RTCAPBLPEN, 1>,
		ReservedField<4>,
		Field<rcc_c1_apb4lpenr_e::SAI4LPEN, 1>,
		ReservedField<10>
	>;

	enum class rcc_c2_rsr_e
	{
		RMVF,
		C1RSTF,
		C2RSTF,
		D1RSTF,
		D2RSTF,
		BORRSTF,
		PINRSTF,
		PORRSTF,
		SFT1RSTF,
		SFT2RSTF,
		IWDG1RSTF,
		IWDG2RSTF,
		WWDG1RSTF,
		WWDG2RSTF,
		LPWR1RSTF,
		LPWR2RSTF,
	};

	using rcc_c2_rsr_t = Bit32<
		ReservedField<16>,
		Field<rcc_c2_rsr_e::RMVF, 1>,
		Field<rcc_c2_rsr_e::C1RSTF, 1>,
		Field<rcc_c2_rsr_e::C2RSTF, 1>,
		Field<rcc_c2_rsr_e::D1RSTF, 1>,
		Field<rcc_c2_rsr_e::D2RSTF, 1>,
		Field<rcc_c2_rsr_e::BORRSTF, 1>,
		Field<rcc_c2_rsr_e::PINRSTF, 1>,
		Field<rcc_c2_rsr_e::PORRSTF, 1>,
		Field<rcc_c2_rsr_e::SFT1RSTF, 1>,
		Field<rcc_c2_rsr_e::SFT2RSTF, 1>,
		Field<rcc_c2_rsr_e::IWDG1RSTF, 1>,
		Field<rcc_c2_rsr_e::IWDG2RSTF, 1>,
		Field<rcc_c2_rsr_e::WWDG1RSTF, 1>,
		Field<rcc_c2_rsr_e::WWDG2RSTF, 1>,
		Field<rcc_c2_rsr_e::LPWR1RSTF, 1>,
		Field<rcc_c2_rsr_e::LPWR2RSTF, 1>
	>;

	enum class rcc_c2_ahb3enr_e
	{
		MDMAEN,
		DMA2DEN,
		JPGDECEN,
		FLITFEN,
		FMCEN,
		QSPIEN,
		SDMMC1EN,
		DTCM1EN,
		DTCM2EN,
		ITCM1EN,
		AXISRAMEN,
	};

	using rcc_c2_ahb3enr_t = Bit32<
		Field<rcc_c2_ahb3enr_e::MDMAEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb3enr_e::DMA2DEN, 1>,
		Field<rcc_c2_ahb3enr_e::JPGDECEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb3enr_e::FLITFEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb3enr_e::FMCEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb3enr_e::QSPIEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb3enr_e::SDMMC1EN, 1>,
		ReservedField<11>,
		Field<rcc_c2_ahb3enr_e::DTCM1EN, 1>,
		Field<rcc_c2_ahb3enr_e::DTCM2EN, 1>,
		Field<rcc_c2_ahb3enr_e::ITCM1EN, 1>,
		Field<rcc_c2_ahb3enr_e::AXISRAMEN, 1>
	>;

	enum class rcc_c2_ahb1enr_e
	{
		DMA1EN,
		DMA2EN,
		ADC12EN,
		ARTEN,
		ETH1MACEN,
		ETH1TXEN,
		ETH1RXEN,
		USB1OTGHSEN,
		USB1OTGHSULPIEN,
		USB2OTGHSEN,
		USB2OTGHSULPIEN,
	};

	using rcc_c2_ahb1enr_t = Bit32<
		Field<rcc_c2_ahb1enr_e::DMA1EN, 1>,
		Field<rcc_c2_ahb1enr_e::DMA2EN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb1enr_e::ADC12EN, 1>,
		ReservedField<8>,
		Field<rcc_c2_ahb1enr_e::ARTEN, 1>,
		Field<rcc_c2_ahb1enr_e::ETH1MACEN, 1>,
		Field<rcc_c2_ahb1enr_e::ETH1TXEN, 1>,
		Field<rcc_c2_ahb1enr_e::ETH1RXEN, 1>,
		ReservedField<7>,
		Field<rcc_c2_ahb1enr_e::USB1OTGHSEN, 1>,
		Field<rcc_c2_ahb1enr_e::USB1OTGHSULPIEN, 1>,
		Field<rcc_c2_ahb1enr_e::USB2OTGHSEN, 1>,
		Field<rcc_c2_ahb1enr_e::USB2OTGHSULPIEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c2_ahb2enr_e
	{
		DCMIEN,
		CRYPTEN,
		HASHEN,
		RNGEN,
		SDMMC2EN,
		SRAM1EN,
		SRAM2EN,
		SRAM3EN,
	};

	using rcc_c2_ahb2enr_t = Bit32<
		Field<rcc_c2_ahb2enr_e::DCMIEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb2enr_e::CRYPTEN, 1>,
		Field<rcc_c2_ahb2enr_e::HASHEN, 1>,
		Field<rcc_c2_ahb2enr_e::RNGEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb2enr_e::SDMMC2EN, 1>,
		ReservedField<19>,
		Field<rcc_c2_ahb2enr_e::SRAM1EN, 1>,
		Field<rcc_c2_ahb2enr_e::SRAM2EN, 1>,
		Field<rcc_c2_ahb2enr_e::SRAM3EN, 1>
	>;

	enum class rcc_c2_ahb4enr_e
	{
		GPIOAEN,
		GPIOBEN,
		GPIOCEN,
		GPIODEN,
		GPIOEEN,
		GPIOFEN,
		GPIOGEN,
		GPIOHEN,
		GPIOIEN,
		GPIOJEN,
		GPIOKEN,
		CRCEN,
		BDMAEN,
		ADC3EN,
		HSEMEN,
		BKPRAMEN,
	};

	using rcc_c2_ahb4enr_t = Bit32<
		Field<rcc_c2_ahb4enr_e::GPIOAEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOBEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOCEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIODEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOEEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOFEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOGEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOHEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOIEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOJEN, 1>,
		Field<rcc_c2_ahb4enr_e::GPIOKEN, 1>,
		ReservedField<8>,
		Field<rcc_c2_ahb4enr_e::CRCEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb4enr_e::BDMAEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb4enr_e::ADC3EN, 1>,
		Field<rcc_c2_ahb4enr_e::HSEMEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb4enr_e::BKPRAMEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c2_apb3enr_e
	{
		LTDCEN,
		WWDG1EN,
	};

	using rcc_c2_apb3enr_t = Bit32<
		ReservedField<3>,
		Field<rcc_c2_apb3enr_e::LTDCEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb3enr_e::WWDG1EN, 1>,
		ReservedField<25>
	>;

	enum class rcc_c2_apb1lenr_e
	{
		TIM2EN,
		TIM3EN,
		TIM4EN,
		TIM5EN,
		TIM6EN,
		TIM7EN,
		TIM12EN,
		TIM13EN,
		TIM14EN,
		LPTIM1EN,
		WWDG2EN,
		SPI2EN,
		SPI3EN,
		SPDIFRXEN,
		USART2EN,
		USART3EN,
		UART4EN,
		UART5EN,
		I2C1EN,
		I2C2EN,
		I2C3EN,
		HDMICECEN,
		DAC12EN,
		USART7EN,
		USART8EN,
	};

	using rcc_c2_apb1lenr_t = Bit32<
		Field<rcc_c2_apb1lenr_e::TIM2EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM3EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM4EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM5EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM6EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM7EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM12EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM13EN, 1>,
		Field<rcc_c2_apb1lenr_e::TIM14EN, 1>,
		Field<rcc_c2_apb1lenr_e::LPTIM1EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1lenr_e::WWDG2EN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb1lenr_e::SPI2EN, 1>,
		Field<rcc_c2_apb1lenr_e::SPI3EN, 1>,
		Field<rcc_c2_apb1lenr_e::SPDIFRXEN, 1>,
		Field<rcc_c2_apb1lenr_e::USART2EN, 1>,
		Field<rcc_c2_apb1lenr_e::USART3EN, 1>,
		Field<rcc_c2_apb1lenr_e::UART4EN, 1>,
		Field<rcc_c2_apb1lenr_e::UART5EN, 1>,
		Field<rcc_c2_apb1lenr_e::I2C1EN, 1>,
		Field<rcc_c2_apb1lenr_e::I2C2EN, 1>,
		Field<rcc_c2_apb1lenr_e::I2C3EN, 1>,
		ReservedField<3>,
		Field<rcc_c2_apb1lenr_e::HDMICECEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1lenr_e::DAC12EN, 1>,
		Field<rcc_c2_apb1lenr_e::USART7EN, 1>,
		Field<rcc_c2_apb1lenr_e::USART8EN, 1>
	>;

	enum class rcc_c2_apb1henr_e
	{
		CRSEN,
		SWPEN,
		OPAMPEN,
		MDIOSEN,
		FDCANEN,
	};

	using rcc_c2_apb1henr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c2_apb1henr_e::CRSEN, 1>,
		Field<rcc_c2_apb1henr_e::SWPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1henr_e::OPAMPEN, 1>,
		Field<rcc_c2_apb1henr_e::MDIOSEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb1henr_e::FDCANEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_c2_apb2enr_e
	{
		TIM1EN,
		TIM8EN,
		USART1EN,
		USART6EN,
		SPI1EN,
		SPI4EN,
		TIM15EN,
		TIM16EN,
		TIM17EN,
		SPI5EN,
		SAI1EN,
		SAI2EN,
		SAI3EN,
		DFSDM1EN,
		HRTIMEN,
	};

	using rcc_c2_apb2enr_t = Bit32<
		Field<rcc_c2_apb2enr_e::TIM1EN, 1>,
		Field<rcc_c2_apb2enr_e::TIM8EN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb2enr_e::USART1EN, 1>,
		Field<rcc_c2_apb2enr_e::USART6EN, 1>,
		ReservedField<6>,
		Field<rcc_c2_apb2enr_e::SPI1EN, 1>,
		Field<rcc_c2_apb2enr_e::SPI4EN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb2enr_e::TIM15EN, 1>,
		Field<rcc_c2_apb2enr_e::TIM16EN, 1>,
		Field<rcc_c2_apb2enr_e::TIM17EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb2enr_e::SPI5EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb2enr_e::SAI1EN, 1>,
		Field<rcc_c2_apb2enr_e::SAI2EN, 1>,
		Field<rcc_c2_apb2enr_e::SAI3EN, 1>,
		ReservedField<3>,
		Field<rcc_c2_apb2enr_e::DFSDM1EN, 1>,
		Field<rcc_c2_apb2enr_e::HRTIMEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c2_apb4enr_e
	{
		SYSCFGEN,
		LPUART1EN,
		SPI6EN,
		I2C4EN,
		LPTIM2EN,
		LPTIM3EN,
		LPTIM4EN,
		LPTIM5EN,
		COMP12EN,
		VREFEN,
		RTCAPBEN,
		SAI4EN,
	};

	using rcc_c2_apb4enr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::SYSCFGEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::LPUART1EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::SPI6EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::I2C4EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::LPTIM2EN, 1>,
		Field<rcc_c2_apb4enr_e::LPTIM3EN, 1>,
		Field<rcc_c2_apb4enr_e::LPTIM4EN, 1>,
		Field<rcc_c2_apb4enr_e::LPTIM5EN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4enr_e::COMP12EN, 1>,
		Field<rcc_c2_apb4enr_e::VREFEN, 1>,
		Field<rcc_c2_apb4enr_e::RTCAPBEN, 1>,
		ReservedField<4>,
		Field<rcc_c2_apb4enr_e::SAI4EN, 1>,
		ReservedField<10>
	>;

	enum class rcc_c2_ahb3lpenr_e
	{
		MDMALPEN,
		DMA2DLPEN,
		JPGDECLPEN,
		FLITFLPEN,
		FMCLPEN,
		QSPILPEN,
		SDMMC1LPEN,
		D1DTCM1LPEN,
		DTCM2LPEN,
		ITCMLPEN,
		AXISRAMLPEN,
	};

	using rcc_c2_ahb3lpenr_t = Bit32<
		Field<rcc_c2_ahb3lpenr_e::MDMALPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb3lpenr_e::DMA2DLPEN, 1>,
		Field<rcc_c2_ahb3lpenr_e::JPGDECLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb3lpenr_e::FLITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb3lpenr_e::FMCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb3lpenr_e::QSPILPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb3lpenr_e::SDMMC1LPEN, 1>,
		ReservedField<11>,
		Field<rcc_c2_ahb3lpenr_e::D1DTCM1LPEN, 1>,
		Field<rcc_c2_ahb3lpenr_e::DTCM2LPEN, 1>,
		Field<rcc_c2_ahb3lpenr_e::ITCMLPEN, 1>,
		Field<rcc_c2_ahb3lpenr_e::AXISRAMLPEN, 1>
	>;

	enum class rcc_c2_ahb1lpenr_e
	{
		DMA1LPEN,
		DMA2LPEN,
		ADC12LPEN,
		ARTLPEN,
		ETH1MACLPEN,
		ETH1TXLPEN,
		ETH1RXLPEN,
		USB1OTGLPEN,
		USB1ULPILPEN,
		USB2OTGLPEN,
		USB2ULPILPEN,
	};

	using rcc_c2_ahb1lpenr_t = Bit32<
		Field<rcc_c2_ahb1lpenr_e::DMA1LPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::DMA2LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb1lpenr_e::ADC12LPEN, 1>,
		ReservedField<8>,
		Field<rcc_c2_ahb1lpenr_e::ARTLPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::ETH1MACLPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::ETH1TXLPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::ETH1RXLPEN, 1>,
		ReservedField<7>,
		Field<rcc_c2_ahb1lpenr_e::USB1OTGLPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::USB1ULPILPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::USB2OTGLPEN, 1>,
		Field<rcc_c2_ahb1lpenr_e::USB2ULPILPEN, 1>,
		ReservedField<3>
	>;

	enum class rcc_c2_ahb2lpenr_e
	{
		CAMITFLPEN,
		CRYPTLPEN,
		HASHLPEN,
		RNGLPEN,
		SDMMC2LPEN,
		SRAM1LPEN,
		SRAM2LPEN,
		SRAM3LPEN,
	};

	using rcc_c2_ahb2lpenr_t = Bit32<
		Field<rcc_c2_ahb2lpenr_e::CAMITFLPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb2lpenr_e::CRYPTLPEN, 1>,
		Field<rcc_c2_ahb2lpenr_e::HASHLPEN, 1>,
		Field<rcc_c2_ahb2lpenr_e::RNGLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb2lpenr_e::SDMMC2LPEN, 1>,
		ReservedField<19>,
		Field<rcc_c2_ahb2lpenr_e::SRAM1LPEN, 1>,
		Field<rcc_c2_ahb2lpenr_e::SRAM2LPEN, 1>,
		Field<rcc_c2_ahb2lpenr_e::SRAM3LPEN, 1>
	>;

	enum class rcc_c2_ahb4lpenr_e
	{
		GPIOALPEN,
		GPIOBLPEN,
		GPIOCLPEN,
		GPIODLPEN,
		GPIOELPEN,
		GPIOFLPEN,
		GPIOGLPEN,
		GPIOHLPEN,
		GPIOILPEN,
		GPIOJLPEN,
		GPIOKLPEN,
		CRCLPEN,
		BDMALPEN,
		ADC3LPEN,
		BKPRAMLPEN,
		SRAM4LPEN,
	};

	using rcc_c2_ahb4lpenr_t = Bit32<
		Field<rcc_c2_ahb4lpenr_e::GPIOALPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOBLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOCLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIODLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOELPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOFLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOGLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOHLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOILPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOJLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::GPIOKLPEN, 1>,
		ReservedField<8>,
		Field<rcc_c2_ahb4lpenr_e::CRCLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_ahb4lpenr_e::BDMALPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_ahb4lpenr_e::ADC3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_ahb4lpenr_e::BKPRAMLPEN, 1>,
		Field<rcc_c2_ahb4lpenr_e::SRAM4LPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c2_apb3lpenr_e
	{
		LTDCLPEN,
		WWDG1LPEN,
	};

	using rcc_c2_apb3lpenr_t = Bit32<
		ReservedField<3>,
		Field<rcc_c2_apb3lpenr_e::LTDCLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb3lpenr_e::WWDG1LPEN, 1>,
		ReservedField<25>
	>;

	enum class rcc_c2_apb1llpenr_e
	{
		TIM2LPEN,
		TIM3LPEN,
		TIM4LPEN,
		TIM5LPEN,
		TIM6LPEN,
		TIM7LPEN,
		TIM12LPEN,
		TIM13LPEN,
		TIM14LPEN,
		LPTIM1LPEN,
		WWDG2LPEN,
		SPI2LPEN,
		SPI3LPEN,
		SPDIFRXLPEN,
		USART2LPEN,
		USART3LPEN,
		UART4LPEN,
		UART5LPEN,
		I2C1LPEN,
		I2C2LPEN,
		I2C3LPEN,
		HDMICECLPEN,
		DAC12LPEN,
		USART7LPEN,
		USART8LPEN,
	};

	using rcc_c2_apb1llpenr_t = Bit32<
		Field<rcc_c2_apb1llpenr_e::TIM2LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM3LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM4LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM5LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM6LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM7LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM12LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM13LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::TIM14LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::LPTIM1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1llpenr_e::WWDG2LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb1llpenr_e::SPI2LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::SPI3LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::SPDIFRXLPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::USART2LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::USART3LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::UART4LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::UART5LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::I2C1LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::I2C2LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::I2C3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_apb1llpenr_e::HDMICECLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1llpenr_e::DAC12LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::USART7LPEN, 1>,
		Field<rcc_c2_apb1llpenr_e::USART8LPEN, 1>
	>;

	enum class rcc_c2_apb1hlpenr_e
	{
		CRSLPEN,
		SWPLPEN,
		OPAMPLPEN,
		MDIOSLPEN,
		FDCANLPEN,
	};

	using rcc_c2_apb1hlpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c2_apb1hlpenr_e::CRSLPEN, 1>,
		Field<rcc_c2_apb1hlpenr_e::SWPLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb1hlpenr_e::OPAMPLPEN, 1>,
		Field<rcc_c2_apb1hlpenr_e::MDIOSLPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb1hlpenr_e::FDCANLPEN, 1>,
		ReservedField<23>
	>;

	enum class rcc_c2_apb2lpenr_e
	{
		TIM1LPEN,
		TIM8LPEN,
		USART1LPEN,
		USART6LPEN,
		SPI1LPEN,
		SPI4LPEN,
		TIM15LPEN,
		TIM16LPEN,
		TIM17LPEN,
		SPI5LPEN,
		SAI1LPEN,
		SAI2LPEN,
		SAI3LPEN,
		DFSDM1LPEN,
		HRTIMLPEN,
	};

	using rcc_c2_apb2lpenr_t = Bit32<
		Field<rcc_c2_apb2lpenr_e::TIM1LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::TIM8LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb2lpenr_e::USART1LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::USART6LPEN, 1>,
		ReservedField<6>,
		Field<rcc_c2_apb2lpenr_e::SPI1LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::SPI4LPEN, 1>,
		ReservedField<2>,
		Field<rcc_c2_apb2lpenr_e::TIM15LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::TIM16LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::TIM17LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb2lpenr_e::SPI5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb2lpenr_e::SAI1LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::SAI2LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::SAI3LPEN, 1>,
		ReservedField<3>,
		Field<rcc_c2_apb2lpenr_e::DFSDM1LPEN, 1>,
		Field<rcc_c2_apb2lpenr_e::HRTIMLPEN, 1>,
		ReservedField<2>
	>;

	enum class rcc_c2_apb4lpenr_e
	{
		SYSCFGLPEN,
		LPUART1LPEN,
		SPI6LPEN,
		I2C4LPEN,
		LPTIM2LPEN,
		LPTIM3LPEN,
		LPTIM4LPEN,
		LPTIM5LPEN,
		COMP12LPEN,
		VREFLPEN,
		RTCAPBLPEN,
		SAI4LPEN,
	};

	using rcc_c2_apb4lpenr_t = Bit32<
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::SYSCFGLPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::LPUART1LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::SPI6LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::I2C4LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::LPTIM2LPEN, 1>,
		Field<rcc_c2_apb4lpenr_e::LPTIM3LPEN, 1>,
		Field<rcc_c2_apb4lpenr_e::LPTIM4LPEN, 1>,
		Field<rcc_c2_apb4lpenr_e::LPTIM5LPEN, 1>,
		ReservedField<1>,
		Field<rcc_c2_apb4lpenr_e::COMP12LPEN, 1>,
		Field<rcc_c2_apb4lpenr_e::VREFLPEN, 1>,
		Field<rcc_c2_apb4lpenr_e::RTCAPBLPEN, 1>,
		ReservedField<4>,
		Field<rcc_c2_apb4lpenr_e::SAI4LPEN, 1>,
		ReservedField<10>
	>;

	struct rcc_t
	{
		rcc_cr_t CR;
		rcc_hsicfgr_t HSICFGR;
		rcc_crrcr_t CRRCR;
		rcc_csicfgr_t CSICFGR;
		rcc_cfgr_t CFGR;
		uint32_t reserved_14[1];
		rcc_d1cfgr_t D1CFGR;
		rcc_d2cfgr_t D2CFGR;
		rcc_d3cfgr_t D3CFGR;
		uint32_t reserved_24[1];
		rcc_pllckselr_t PLLCKSELR;
		rcc_pllcfgr_t PLLCFGR;
		rcc_pll1divr_t PLL1DIVR;
		rcc_pll1fracr_t PLL1FRACR;
		rcc_pll2divr_t PLL2DIVR;
		rcc_pll2fracr_t PLL2FRACR;
		rcc_pll3divr_t PLL3DIVR;
		rcc_pll3fracr_t PLL3FRACR;
		uint32_t reserved_48[1];
		rcc_d1ccipr_t D1CCIPR;
		rcc_d2ccip1r_t D2CCIP1R;
		rcc_d2ccip2r_t D2CCIP2R;
		rcc_d3ccipr_t D3CCIPR;
		uint32_t reserved_5C[1];
		rcc_cier_t CIER;
		rcc_cifr_t CIFR;
		rcc_cicr_t CICR;
		uint32_t reserved_6C[1];
		rcc_bdcr_t BDCR;
		rcc_csr_t CSR;
		uint32_t reserved_78[1];
		rcc_ahb3rstr_t AHB3RSTR;
		rcc_ahb1rstr_t AHB1RSTR;
		rcc_ahb2rstr_t AHB2RSTR;
		rcc_ahb4rstr_t AHB4RSTR;
		rcc_apb3rstr_t APB3RSTR;
		rcc_apb1lrstr_t APB1LRSTR;
		rcc_apb1hrstr_t APB1HRSTR;
		rcc_apb2rstr_t APB2RSTR;
		rcc_apb4rstr_t APB4RSTR;
		rcc_gcr_t GCR;
		uint32_t reserved_A4[1];
		rcc_d3amr_t D3AMR;
		uint32_t reserved_AC[9];
		rcc_rsr_t RSR;
		rcc_ahb3enr_t AHB3ENR;
		rcc_ahb1enr_t AHB1ENR;
		rcc_ahb2enr_t AHB2ENR;
		rcc_ahb4enr_t AHB4ENR;
		rcc_apb3enr_t APB3ENR;
		rcc_apb1lenr_t APB1LENR;
		rcc_apb1henr_t APB1HENR;
		rcc_apb2enr_t APB2ENR;
		rcc_apb4enr_t APB4ENR;
		uint32_t reserved_F8[1];
		rcc_ahb3lpenr_t AHB3LPENR;
		rcc_ahb1lpenr_t AHB1LPENR;
		rcc_ahb2lpenr_t AHB2LPENR;
		rcc_ahb4lpenr_t AHB4LPENR;
		rcc_apb3lpenr_t APB3LPENR;
		rcc_apb1llpenr_t APB1LLPENR;
		rcc_apb1hlpenr_t APB1HLPENR;
		rcc_apb2lpenr_t APB2LPENR;
		rcc_apb4lpenr_t APB4LPENR;
		uint32_t reserved_120[4];
		rcc_c1_rsr_t C1_RSR;
		rcc_c1_ahb3enr_t C1_AHB3ENR;
		rcc_c1_ahb1enr_t C1_AHB1ENR;
		rcc_c1_ahb2enr_t C1_AHB2ENR;
		rcc_c1_ahb4enr_t C1_AHB4ENR;
		rcc_c1_apb3enr_t C1_APB3ENR;
		rcc_c1_apb1lenr_t C1_APB1LENR;
		rcc_c1_apb1henr_t C1_APB1HENR;
		rcc_c1_apb2enr_t C1_APB2ENR;
		rcc_c1_apb4enr_t C1_APB4ENR;
		uint32_t reserved_158[1];
		rcc_c1_ahb3lpenr_t C1_AHB3LPENR;
		rcc_c1_ahb1lpenr_t C1_AHB1LPENR;
		rcc_c1_ahb2lpenr_t C1_AHB2LPENR;
		rcc_c1_ahb4lpenr_t C1_AHB4LPENR;
		rcc_c1_apb3lpenr_t C1_APB3LPENR;
		rcc_c1_apb1llpenr_t C1_APB1LLPENR;
		rcc_c1_apb1hlpenr_t C1_APB1HLPENR;
		rcc_c1_apb2lpenr_t C1_APB2LPENR;
		rcc_c1_apb4lpenr_t C1_APB4LPENR;
		uint32_t reserved_180[4];
		rcc_c2_rsr_t C2_RSR;
		rcc_c2_ahb3enr_t C2_AHB3ENR;
		rcc_c2_ahb1enr_t C2_AHB1ENR;
		rcc_c2_ahb2enr_t C2_AHB2ENR;
		rcc_c2_ahb4enr_t C2_AHB4ENR;
		rcc_c2_apb3enr_t C2_APB3ENR;
		rcc_c2_apb1lenr_t C2_APB1LENR;
		rcc_c2_apb1henr_t C2_APB1HENR;
		rcc_c2_apb2enr_t C2_APB2ENR;
		rcc_c2_apb4enr_t C2_APB4ENR;
		uint32_t reserved_1B8[1];
		rcc_c2_ahb3lpenr_t C2_AHB3LPENR;
		rcc_c2_ahb1lpenr_t C2_AHB1LPENR;
		rcc_c2_ahb2lpenr_t C2_AHB2LPENR;
		rcc_c2_ahb4lpenr_t C2_AHB4LPENR;
		rcc_c2_apb3lpenr_t C2_APB3LPENR;
		rcc_c2_apb1llpenr_t C2_APB1LLPENR;
		rcc_c2_apb1hlpenr_t C2_APB1HLPENR;
		rcc_c2_apb2lpenr_t C2_APB2LPENR;
		rcc_c2_apb4lpenr_t C2_APB4LPENR;
	};

	static constexpr uintptr_t _RCC = 0x58024400ULL;
	static volatile rcc_t* const RCC = reinterpret_cast<volatile rcc_t*>(_RCC);
}
