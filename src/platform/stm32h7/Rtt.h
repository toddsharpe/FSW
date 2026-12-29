#pragma once

#include "core/Types.h"

/**
 * SEGGER's RTT: a ring in SRAM2 that a debug probe reads over SWD while the core runs. Any host that knows the layout reads it, such as RttView, J-Link, OpenOCD or probe-rs.
 *
 * The bootrom, the bootloader and the app keep it at one address and go on with what the last one wrote, so a probe reads a boot as one log.
 */
namespace Control::Stm32h7::Rtt
{
	/**
	 * Starts the ring empty.
	 */
	void Reset();

	/**
	 * Writes text to the ring, or drops all of it when the ring has no room, as when no probe reads.
	 *
	 * @param text The text.
	 */
	void Write(const ro_buffer_t text);
}
