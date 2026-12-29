#include "platform/stm32h7/boot/Crypto.h"
#include "bearssl_hash.h"
#include "bearssl_rsa.h"
#include <cstring>

void Boot::Sha256(const void* const data, const size_t length, uint8_t digest[DIGEST_SIZE])
{
	br_sha256_context context;
	br_sha256_init(&context);
	br_sha256_update(&context, data, length);
	br_sha256_out(&context, digest);
}

/**
 * BearSSL's key takes plain pointers but only reads through them, so casting away const is safe.
 */
bool Boot::Verify(const uint8_t modulus[KEY_SIZE], const uint8_t digest[DIGEST_SIZE], const uint8_t signature[KEY_SIZE])
{
	/*
	 * Step 1: Recover the digest the signature carries under the key.
	 */
	static constexpr unsigned char Exponent[] = { 0x01, 0x00, 0x01 };
	const br_rsa_public_key key = {
		const_cast<unsigned char*>(modulus),
		KEY_SIZE,
		const_cast<unsigned char*>(Exponent),
		sizeof(Exponent)
	};
	uint8_t signed_digest[DIGEST_SIZE];
	if (br_rsa_i31_pkcs1_vrfy(signature, KEY_SIZE, BR_HASH_OID_SHA256, sizeof(signed_digest), &key, signed_digest) != 1)
		return false;

	/*
	 * Step 2: Compare it with the digest asked about.
	 */
	return memcmp(signed_digest, digest, sizeof(signed_digest)) == 0;
}
