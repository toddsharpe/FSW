#include "platform/stm32h7/boot/NvStore.h"
#include "platform/stm32h7/boot/BootLog.h"

namespace Boot
{
	/**
	 * The store's storage, in the .nvstore section the linker puts at the start of SRAM2.
	 *
	 * Defined here rather than inline in the header, since LTO privatizes an inline variable and loses its section.
	 */
	volatile nv_store_t nv_store __attribute__((section(".nvstore")));

	/**
	 * The boot log's storage (Boot/BootLog.h), in the .bootlog section right after nv_store.
	 *
	 * Defined out of line beside nv_store, for the same reason.
	 */
	volatile boot_log_t boot_log __attribute__((section(".bootlog")));
}
