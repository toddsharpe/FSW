#pragma once

#include <cstdint>

/**
 * What every STM32 board says of itself; each platform's boards define it.
 */
namespace nighthawk::Board
{
	/**
	 * Reads the MCU's unique ID, its 96 bits as bytes, or zeros on a simulated board.
	 */
	void ReadUid(uint8_t (&uid)[12]);
}
