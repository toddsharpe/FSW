#pragma once

/**
 * What a register lets software do with its bits, as BitArray and Bitfields take it.
 *
 * It matters only through a volatile pointer, on a register: a plain value is memory and reads back what was written.
 */
enum class register_access_t
{
	/**
	 * Read and written: writing a field reads the register, replaces the field and stores the word back.
	 */
	READ_WRITE,

	/**
	 * Written only: the register reads as nothing, so writing a field starts from zero and stores once, with no load,
	 * and nothing reads it.
	 */
	WRITE_ONLY
};
