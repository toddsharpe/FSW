#pragma once

#include <cstddef>
#include <cstdint>

namespace Boot
{
	/**
	 * A SHA-256 digest's size in bytes.
	 */
	static constexpr size_t DIGEST_SIZE = 32;

	/**
	 * An RSA-4096 key's size in bytes.
	 */
	static constexpr size_t KEY_SIZE = 512;

	/**
	 * The SHA-256 (FIPS 180-4) of a buffer, through BearSSL.
	 *
	 * @param data The bytes.
	 * @param length How many bytes.
	 * @param[out] digest The digest.
	 */
	void Sha256(const void* const data, const size_t length, uint8_t digest[DIGEST_SIZE]);

	/**
	 * Whether a signature is a key's over a digest: RSASSA-PKCS1-v1_5 with SHA-256 (RFC 8017 8.2.2), through BearSSL.
	 *
	 * It is the signature scripts/Signing.py makes.
	 *
	 * @param modulus The key's public modulus, big-endian, with exponent 65537.
	 * @param digest The digest the signature should carry.
	 * @param signature The signature.
	 *
	 * @return true when the signature verifies under the key and carries the digest.
	 */
	bool Verify(const uint8_t modulus[KEY_SIZE], const uint8_t digest[DIGEST_SIZE], const uint8_t signature[KEY_SIZE]);
}
