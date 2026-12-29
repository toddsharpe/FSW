#pragma once

#include <cstdint>
#include <cstddef>

/**
 * The MD5 message digest of a buffer, in one shot.
 *
 * The digest is what an image header carries, and what a frame's schema hash is.
 *
 * Reference: RFC 1321.
 */
class Md5
{
	Md5() = delete;

public:
	/**
	 * The digest's length in bytes, the four words A to D (3.5).
	 */
	static constexpr size_t DIGEST_SIZE = 16;

	/**
	 * Computes the digest of a buffer.
	 *
	 * @param data The bytes to hash.
	 * @param length The buffer's length in bytes.
	 * @param[out] digest The digest, from the low-order byte of A to the high-order byte of D (3.5).
	 */
	static void Compute(const void* const data, const size_t length, uint8_t digest[DIGEST_SIZE]);
};
