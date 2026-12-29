#include "platform/stm32h7/mcu/Scb.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

extern "C" int _write(int, char*, int);

extern "C" [[noreturn, gnu::used]] void Fault(const uint32_t* const frame, const uint32_t ipsr)
{
	char text[160];
	const int length = snprintf(text, sizeof(text), "fault %lu: pc 0x%08lx lr 0x%08lx cfsr 0x%08lx hfsr 0x%08lx mmfar 0x%08lx bfar 0x%08lx\n",
		static_cast<unsigned long>(ipsr & 0x1FF), static_cast<unsigned long>(frame[6]), static_cast<unsigned long>(frame[5]),
		static_cast<unsigned long>(Stm32::SCB->CFSR), static_cast<unsigned long>(Stm32::SCB->HFSR),
		static_cast<unsigned long>(Stm32::SCB->MMFAR), static_cast<unsigned long>(Stm32::SCB->BFAR));
	if (length > 0)
		_write(1, text, static_cast<size_t>(length) < sizeof(text) ? length : static_cast<int>(sizeof(text) - 1));
	_exit(EXIT_FAILURE);
}

extern "C" [[gnu::naked]] void FaultEntry()
{
	asm volatile(
		"tst lr, #4\n"
		"ite eq\n"
		"mrseq r0, msp\n"
		"mrsne r0, psp\n"
		"mrs r1, ipsr\n"
		"b Fault\n");
}

extern "C" void NMI_Handler() noexcept __attribute__((alias("FaultEntry")));
extern "C" void HardFault_Handler() noexcept __attribute__((alias("FaultEntry")));
extern "C" void MemManage_Handler() noexcept __attribute__((alias("FaultEntry")));
extern "C" void BusFault_Handler() noexcept __attribute__((alias("FaultEntry")));
extern "C" void UsageFault_Handler() noexcept __attribute__((alias("FaultEntry")));
