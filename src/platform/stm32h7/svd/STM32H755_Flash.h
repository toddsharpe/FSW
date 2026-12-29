#pragma once
#include "core/BitFields.h"
#include <cstddef>

namespace Stm32
{
	enum class flash_acr_e
	{
		LATENCY,
		WRHIGHFREQ,
	};

	using flash_acr_t = Bit32<
		Field<flash_acr_e::LATENCY, 4>,
		Field<flash_acr_e::WRHIGHFREQ, 2>,
		ReservedField<26>
	>;

	enum class flash_cr_e
	{
		LOCK,
		PG,
		SER,
		BER,
		PSIZE,
		FW,
		START,
		SNB,
		CRC_EN,
		EOPIE,
		WRPERRIE,
		PGSERRIE,
		STRBERRIE,
		INCERRIE,
		OPERRIE,
		RDPERRIE,
		RDSERRIE,
		SNECCERRIE,
		DBECCERRIE,
		CRCENDIE,
		CRCRDERRIE,
	};

	using flash_cr_t = Bit32<
		Field<flash_cr_e::LOCK, 1>,
		Field<flash_cr_e::PG, 1>,
		Field<flash_cr_e::SER, 1>,
		Field<flash_cr_e::BER, 1>,
		Field<flash_cr_e::PSIZE, 2>,
		Field<flash_cr_e::FW, 1>,
		Field<flash_cr_e::START, 1>,
		Field<flash_cr_e::SNB, 3>,
		ReservedField<4>,
		Field<flash_cr_e::CRC_EN, 1>,
		Field<flash_cr_e::EOPIE, 1>,
		Field<flash_cr_e::WRPERRIE, 1>,
		Field<flash_cr_e::PGSERRIE, 1>,
		Field<flash_cr_e::STRBERRIE, 1>,
		ReservedField<1>,
		Field<flash_cr_e::INCERRIE, 1>,
		Field<flash_cr_e::OPERRIE, 1>,
		Field<flash_cr_e::RDPERRIE, 1>,
		Field<flash_cr_e::RDSERRIE, 1>,
		Field<flash_cr_e::SNECCERRIE, 1>,
		Field<flash_cr_e::DBECCERRIE, 1>,
		Field<flash_cr_e::CRCENDIE, 1>,
		Field<flash_cr_e::CRCRDERRIE, 1>,
		ReservedField<3>
	>;

	enum class flash_sr_e
	{
		BSY,
		WBNE,
		QW,
		CRC_BUSY,
		EOP,
		WRPERR,
		PGSERR,
		STRBERR,
		INCERR,
		OPERR,
		RDPERR,
		RDSERR,
		SNECCERR,
		DBECCERR,
		CRCEND,
		CRCRDERR,
	};

	using flash_sr_t = Bit32<
		Field<flash_sr_e::BSY, 1>,
		Field<flash_sr_e::WBNE, 1>,
		Field<flash_sr_e::QW, 1>,
		Field<flash_sr_e::CRC_BUSY, 1>,
		ReservedField<12>,
		Field<flash_sr_e::EOP, 1>,
		Field<flash_sr_e::WRPERR, 1>,
		Field<flash_sr_e::PGSERR, 1>,
		Field<flash_sr_e::STRBERR, 1>,
		ReservedField<1>,
		Field<flash_sr_e::INCERR, 1>,
		Field<flash_sr_e::OPERR, 1>,
		Field<flash_sr_e::RDPERR, 1>,
		Field<flash_sr_e::RDSERR, 1>,
		Field<flash_sr_e::SNECCERR, 1>,
		Field<flash_sr_e::DBECCERR, 1>,
		Field<flash_sr_e::CRCEND, 1>,
		Field<flash_sr_e::CRCRDERR, 1>,
		ReservedField<3>
	>;

	enum class flash_ccr_e
	{
		CLR_EOP,
		CLR_WRPERR,
		CLR_PGSERR,
		CLR_STRBERR,
		CLR_INCERR,
		CLR_OPERR,
		CLR_RDPERR,
		CLR_RDSERR,
		CLR_SNECCERR,
		CLR_DBECCERR,
		CLR_CRCEND,
		CLR_CRCRDERR,
	};

	using flash_ccr_t = Bitfields<uint32_t, register_access_t::WRITE_ONLY,
		ReservedField<16>,
		Field<flash_ccr_e::CLR_EOP, 1>,
		Field<flash_ccr_e::CLR_WRPERR, 1>,
		Field<flash_ccr_e::CLR_PGSERR, 1>,
		Field<flash_ccr_e::CLR_STRBERR, 1>,
		ReservedField<1>,
		Field<flash_ccr_e::CLR_INCERR, 1>,
		Field<flash_ccr_e::CLR_OPERR, 1>,
		Field<flash_ccr_e::CLR_RDPERR, 1>,
		Field<flash_ccr_e::CLR_RDSERR, 1>,
		Field<flash_ccr_e::CLR_SNECCERR, 1>,
		Field<flash_ccr_e::CLR_DBECCERR, 1>,
		Field<flash_ccr_e::CLR_CRCEND, 1>,
		Field<flash_ccr_e::CLR_CRCRDERR, 1>,
		ReservedField<3>
	>;

	enum class flash_optcr_e
	{
		OPTLOCK,
		OPTSTART,
		MER,
		OPTCHANGEERRIE,
		SWAP_BANK,
	};

	using flash_optcr_t = Bit32<
		Field<flash_optcr_e::OPTLOCK, 1>,
		Field<flash_optcr_e::OPTSTART, 1>,
		ReservedField<2>,
		Field<flash_optcr_e::MER, 1>,
		ReservedField<25>,
		Field<flash_optcr_e::OPTCHANGEERRIE, 1>,
		Field<flash_optcr_e::SWAP_BANK, 1>
	>;

	enum class flash_optsr_cur_e
	{
		OPT_BUSY,
		BOR_LEV,
		IWDG1_SW,
		IWDG2_SW,
		NRST_STOP_D1,
		NRST_STBY_D1,
		RDP,
		IWDG_FZ_STOP,
		IWDG_FZ_SDBY,
		ST_RAM_SIZE,
		SECURITY,
		BCM4,
		BCM7,
		NRST_STOP_D2,
		NRST_STBY_D2,
		RSS1,
		PERSO_OK,
		IO_HSLV,
		OPTCHANGEERR,
		SWAP_BANK_OPT,
	};

	using flash_optsr_cur_t = Bit32<
		Field<flash_optsr_cur_e::OPT_BUSY, 1>,
		ReservedField<1>,
		Field<flash_optsr_cur_e::BOR_LEV, 2>,
		Field<flash_optsr_cur_e::IWDG1_SW, 1>,
		Field<flash_optsr_cur_e::IWDG2_SW, 1>,
		Field<flash_optsr_cur_e::NRST_STOP_D1, 1>,
		Field<flash_optsr_cur_e::NRST_STBY_D1, 1>,
		Field<flash_optsr_cur_e::RDP, 8>,
		ReservedField<1>,
		Field<flash_optsr_cur_e::IWDG_FZ_STOP, 1>,
		Field<flash_optsr_cur_e::IWDG_FZ_SDBY, 1>,
		Field<flash_optsr_cur_e::ST_RAM_SIZE, 2>,
		Field<flash_optsr_cur_e::SECURITY, 1>,
		Field<flash_optsr_cur_e::BCM4, 1>,
		Field<flash_optsr_cur_e::BCM7, 1>,
		Field<flash_optsr_cur_e::NRST_STOP_D2, 1>,
		Field<flash_optsr_cur_e::NRST_STBY_D2, 1>,
		Field<flash_optsr_cur_e::RSS1, 1>,
		ReservedField<1>,
		Field<flash_optsr_cur_e::PERSO_OK, 1>,
		Field<flash_optsr_cur_e::IO_HSLV, 1>,
		Field<flash_optsr_cur_e::OPTCHANGEERR, 1>,
		Field<flash_optsr_cur_e::SWAP_BANK_OPT, 1>
	>;

	enum class flash_optsr_prg_e
	{
		BOR_LEV,
		IWDG1_SW,
		IWDG2_SW,
		NRST_STOP_D1,
		NRST_STBY_D1,
		RDP,
		IWDG_FZ_STOP,
		IWDG_FZ_SDBY,
		ST_RAM_SIZE,
		SECURITY,
		BCM4,
		BCM7,
		NRST_STOP_D2,
		NRST_STBY_D2,
		RSS1,
		RSS2,
		IO_HSLV,
		SWAP_BANK_OPT,
	};

	using flash_optsr_prg_t = Bit32<
		ReservedField<2>,
		Field<flash_optsr_prg_e::BOR_LEV, 2>,
		Field<flash_optsr_prg_e::IWDG1_SW, 1>,
		Field<flash_optsr_prg_e::IWDG2_SW, 1>,
		Field<flash_optsr_prg_e::NRST_STOP_D1, 1>,
		Field<flash_optsr_prg_e::NRST_STBY_D1, 1>,
		Field<flash_optsr_prg_e::RDP, 8>,
		ReservedField<1>,
		Field<flash_optsr_prg_e::IWDG_FZ_STOP, 1>,
		Field<flash_optsr_prg_e::IWDG_FZ_SDBY, 1>,
		Field<flash_optsr_prg_e::ST_RAM_SIZE, 2>,
		Field<flash_optsr_prg_e::SECURITY, 1>,
		Field<flash_optsr_prg_e::BCM4, 1>,
		Field<flash_optsr_prg_e::BCM7, 1>,
		Field<flash_optsr_prg_e::NRST_STOP_D2, 1>,
		Field<flash_optsr_prg_e::NRST_STBY_D2, 1>,
		Field<flash_optsr_prg_e::RSS1, 1>,
		Field<flash_optsr_prg_e::RSS2, 1>,
		ReservedField<1>,
		Field<flash_optsr_prg_e::IO_HSLV, 1>,
		ReservedField<1>,
		Field<flash_optsr_prg_e::SWAP_BANK_OPT, 1>
	>;

	enum class flash_optccr_e
	{
		CLR_OPTCHANGEERR,
	};

	using flash_optccr_t = Bit32<
		ReservedField<30>,
		Field<flash_optccr_e::CLR_OPTCHANGEERR, 1>,
		ReservedField<1>
	>;

	enum class flash_prar_cur_e
	{
		PROT_AREA_START,
		PROT_AREA_END,
		DMEP,
	};

	using flash_prar_cur_t = Bit32<
		Field<flash_prar_cur_e::PROT_AREA_START, 12>,
		ReservedField<4>,
		Field<flash_prar_cur_e::PROT_AREA_END, 12>,
		ReservedField<3>,
		Field<flash_prar_cur_e::DMEP, 1>
	>;

	enum class flash_prar_prg_e
	{
		PROT_AREA_START,
		PROT_AREA_END,
		DMEP,
	};

	using flash_prar_prg_t = Bit32<
		Field<flash_prar_prg_e::PROT_AREA_START, 12>,
		ReservedField<4>,
		Field<flash_prar_prg_e::PROT_AREA_END, 12>,
		ReservedField<3>,
		Field<flash_prar_prg_e::DMEP, 1>
	>;

	enum class flash_scar_cur_e
	{
		SEC_AREA_START,
		SEC_AREA_END,
		DMES,
	};

	using flash_scar_cur_t = Bit32<
		Field<flash_scar_cur_e::SEC_AREA_START, 12>,
		ReservedField<4>,
		Field<flash_scar_cur_e::SEC_AREA_END, 12>,
		ReservedField<3>,
		Field<flash_scar_cur_e::DMES, 1>
	>;

	enum class flash_scar_prg_e
	{
		SEC_AREA_START,
		SEC_AREA_END,
		DMES,
	};

	using flash_scar_prg_t = Bit32<
		Field<flash_scar_prg_e::SEC_AREA_START, 12>,
		ReservedField<4>,
		Field<flash_scar_prg_e::SEC_AREA_END, 12>,
		ReservedField<3>,
		Field<flash_scar_prg_e::DMES, 1>
	>;

	enum class flash_wpsn_curr_e
	{
		WRPSn,
	};

	using flash_wpsn_curr_t = Bit32<
		Field<flash_wpsn_curr_e::WRPSn, 8>,
		ReservedField<24>
	>;

	enum class flash_wpsn_prgr_e
	{
		WRPSn,
	};

	using flash_wpsn_prgr_t = Bit32<
		Field<flash_wpsn_prgr_e::WRPSn, 8>,
		ReservedField<24>
	>;

	enum class flash_boot7_curr_e
	{
		BCM7_ADD0,
		BCM7_ADD1,
	};

	using flash_boot7_curr_t = Bit32<
		Field<flash_boot7_curr_e::BCM7_ADD0, 16>,
		Field<flash_boot7_curr_e::BCM7_ADD1, 16>
	>;

	enum class flash_boot7_prgr_e
	{
		BCM7_ADD0,
		BCM7_ADD1,
	};

	using flash_boot7_prgr_t = Bit32<
		Field<flash_boot7_prgr_e::BCM7_ADD0, 16>,
		Field<flash_boot7_prgr_e::BCM7_ADD1, 16>
	>;

	enum class flash_boot4_curr_e
	{
		BCM4_ADD0,
		BCM4_ADD1,
	};

	using flash_boot4_curr_t = Bit32<
		Field<flash_boot4_curr_e::BCM4_ADD0, 16>,
		Field<flash_boot4_curr_e::BCM4_ADD1, 16>
	>;

	enum class flash_boot4_prgr_e
	{
		BCM4_ADD0,
		BCM4_ADD1,
	};

	using flash_boot4_prgr_t = Bit32<
		Field<flash_boot4_prgr_e::BCM4_ADD0, 16>,
		Field<flash_boot4_prgr_e::BCM4_ADD1, 16>
	>;

	enum class flash_crccr_e
	{
		CRC_SECT,
		ALL_BANK,
		CRC_BY_SECT,
		ADD_SECT,
		CLEAN_SECT,
		START_CRC,
		CLEAN_CRC,
		CRC_BURST,
	};

	using flash_crccr_t = Bit32<
		Field<flash_crccr_e::CRC_SECT, 3>,
		ReservedField<4>,
		Field<flash_crccr_e::ALL_BANK, 1>,
		Field<flash_crccr_e::CRC_BY_SECT, 1>,
		Field<flash_crccr_e::ADD_SECT, 1>,
		Field<flash_crccr_e::CLEAN_SECT, 1>,
		ReservedField<5>,
		Field<flash_crccr_e::START_CRC, 1>,
		Field<flash_crccr_e::CLEAN_CRC, 1>,
		ReservedField<2>,
		Field<flash_crccr_e::CRC_BURST, 2>,
		ReservedField<10>
	>;

	enum class flash_crcsaddr_e
	{
		CRC_START_ADDR,
	};

	using flash_crcsaddr_t = Bit32<
		Field<flash_crcsaddr_e::CRC_START_ADDR, 32>
	>;

	enum class flash_crceaddr_e
	{
		CRC_END_ADDR,
	};

	using flash_crceaddr_t = Bit32<
		Field<flash_crceaddr_e::CRC_END_ADDR, 32>
	>;

	enum class flash_ecc_far_e
	{
		FAIL_ECC_ADDR,
	};

	using flash_ecc_far_t = Bit32<
		Field<flash_ecc_far_e::FAIL_ECC_ADDR, 15>,
		ReservedField<17>
	>;

	struct flash_bank_t
	{
		flash_acr_t ACR;
		uint32_t KEYR;
		uint32_t OPTKEYR;
		flash_cr_t CR;
		flash_sr_t SR;
		flash_ccr_t CCR;
		flash_optcr_t OPTCR;
		flash_optsr_cur_t OPTSR_CUR;
		flash_optsr_prg_t OPTSR_PRG;
		flash_optccr_t OPTCCR;
		flash_prar_cur_t PRAR_CUR;
		flash_prar_prg_t PRAR_PRG;
		flash_scar_cur_t SCAR_CUR;
		flash_scar_prg_t SCAR_PRG;
		flash_wpsn_curr_t WPSN_CURR;
		flash_wpsn_prgr_t WPSN_PRGR;
		flash_boot7_curr_t BOOT7_CURR;
		flash_boot7_prgr_t BOOT7_PRGR;
		flash_boot4_curr_t BOOT4_CURR;
		flash_boot4_prgr_t BOOT4_PRGR;
		flash_crccr_t CRCCR;
		flash_crcsaddr_t CRCSADDR;
		flash_crceaddr_t CRCEADDR;
		uint32_t CRCDATAR;
		flash_ecc_far_t ECC_FAR;
	};

	struct flash_t
	{
		flash_bank_t bank1;
		uint32_t reserved_64[39];
		flash_bank_t bank2;
	};
	static_assert(sizeof(flash_bank_t) == 0x64, "a bank's registers end at ECC_FAR");
	static_assert(offsetof(flash_t, bank2) == 0x100, "the second bank sits at 0x100");

	static constexpr uintptr_t _Flash = 0x52002000ULL;
	static volatile flash_t* const FLASH = reinterpret_cast<volatile flash_t*>(_Flash);
}
