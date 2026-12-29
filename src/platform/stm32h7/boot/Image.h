#pragma once

#include "platform/stm32h7/boot/Crypto.h"
#include "platform/stm32h7/boot/Layout.h"
#include <cstddef>
#include <cstdint>

/**
 * What a boot slot and the app's bank hold: a signed header of HEADER_SIZE bytes, then the body, which is a table of its programs and the programs themselves.
 */
namespace Boot
{
	/**
	 * "FSWB", as the little-endian word an image starts with.
	 */
	inline constexpr uint32_t MAGIC = 0x42575346;

	/**
	 * What leads an image. scripts/MakeImage.py signs it with the test key, SignImage.py signs it again with another, and the bootrom checks it before it runs a byte of the body.
	 */
	struct image_header_t
	{
		/**
		 * MAGIC, or this is no image.
		 */
		uint32_t magic;

		/**
		 * The body's length in bytes.
		 */
		uint32_t length;

		/**
		 * The body's SHA-256.
		 */
		uint8_t sha256[DIGEST_SIZE];

		/**
		 * The signer's public modulus, big-endian, its exponent 65537. A board trusts a signer by this field's SHA-256.
		 */
		uint8_t modulus[KEY_SIZE];

		/**
		 * The hash of the key the signer hands trust to, or zeros for none. Only a bootloader's moves the trust log.
		 */
		uint8_t next_key_hash[DIGEST_SIZE];

		/**
		 * RSASSA-PKCS1-v1_5 with SHA-256 over the fields above, the body's hash among them.
		 */
		uint8_t signature[KEY_SIZE];
	};

	/**
	 * How many bytes the signature is over: every field before it.
	 */
	inline constexpr size_t SIGNED_SIZE = offsetof(image_header_t, signature);

	static_assert(offsetof(image_header_t, length) == 4 && offsetof(image_header_t, sha256) == 8 && offsetof(image_header_t, modulus) == 40 && offsetof(image_header_t, next_key_hash) == 552 && SIGNED_SIZE == 584, "Signing.py packs '<II32s512s32s', and the signature after it");
	static_assert(sizeof(image_header_t) == 1096 && sizeof(image_header_t) <= HEADER_SIZE, "the fields fit the header");

	/**
	 * What a body starts with: how long the M7's program after it is, then the M4's, 0 for none. Each is padded to PROGRAM_ALIGN, so the RAM is written in whole words.
	 */
	struct programs_t
	{
		uint32_t m7_length;
		uint32_t m4_length;
		uint32_t reserved[6];
	};

	inline constexpr size_t PROGRAM_ALIGN = 32;
	static_assert(sizeof(programs_t) == PROGRAM_ALIGN, "Signing.py packs '<II24x'");

	/**
	 * Checks that a body's programs are the whole of it, and that each fits the RAM it runs from.
	 *
	 * @param programs What the body starts with.
	 * @param length The body's length.
	 *
	 * @return true when they do.
	 */
	constexpr bool Fits(const programs_t& programs, const uint32_t length)
	{
		return programs.m7_length > 0 && programs.m7_length <= M7_SIZE && programs.m7_length % PROGRAM_ALIGN == 0 &&
			programs.m4_length <= M4_SIZE && programs.m4_length % PROGRAM_ALIGN == 0 &&
			length == sizeof(programs_t) + programs.m7_length + programs.m4_length;
	}
}
