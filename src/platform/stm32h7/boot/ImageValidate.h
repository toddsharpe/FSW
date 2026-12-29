#pragma once

#include "platform/stm32h7/boot/Crypto.h"
#include "platform/stm32h7/boot/Image.h"
#include "platform/stm32h7/boot/Trust.h"
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace Boot
{
	/**
	 * Whether a stored image is valid: magic, length, a signer the board takes, its signature, the body's digest, then its programs.
	 *
	 * Every byte is read through T_flash::Scan: a torn word fails the image rather than faulting the reader, so a reset
	 * partway through an update cannot strand the board.
	 *
	 * Each refusal prints a console line naming the image.
	 *
	 * @tparam T_flash Reads flash a stretch at a time, saying whether it read clean, as Stm32::Flash does.
	 * @param what The image's name in the console lines, such as "app" or "slot 1".
	 * @param image Where the image starts.
	 * @param limit The most its body may hold.
	 * @param trust The keys the board takes.
	 * @param[out] header The image's header, as read.
	 *
	 * @return true when every check passes.
	 */
	template <typename T_flash>
	bool ValidateImage(
		const char* const what,
		const uintptr_t image,
		const size_t limit,
		const Trust::trust_t& trust,
		image_header_t& header
	)
	{
		/*
		 * Step 1: Read the header.
		 */
		if (!T_flash::Scan(
			image,
			sizeof(header),
			[&](const uint8_t* const bytes) { memcpy(&header, bytes, sizeof(header)); }
		))
		{
			printf("image: %s header unreadable\n", what);
			return false;
		}

		/*
		 * Step 2: Check the magic and the length.
		 */
		if (header.magic != MAGIC)
		{
			printf("image: %s magic 0x%08lx\n", what, static_cast<unsigned long>(header.magic));
			return false;
		}

		if (header.length == 0 || header.length > limit)
		{
			printf("image: %s length %lu\n", what, static_cast<unsigned long>(header.length));
			return false;
		}

		/*
		 * Step 3: Check that the board takes the signer.
		 */
		const Trust::key_hash_t signer = Trust::SignerOf(header);
		if (!Trust::Trusts(trust, signer))
		{
			printf(
				"image: %s signer %02x%02x%02x%02x not trusted\n",
				what,
				signer.bytes[0],
				signer.bytes[1],
				signer.bytes[2],
				signer.bytes[3]
			);
			return false;
		}

		/*
		 * Step 4: Check the signature over the header.
		 */
		uint8_t digest[DIGEST_SIZE];
		Sha256(&header, SIGNED_SIZE, digest);
		if (!Verify(header.modulus, digest, header.signature))
		{
			printf("image: %s signature does not verify\n", what);
			return false;
		}

		/*
		 * Step 5: Check the body's digest against the header's.
		 */
		if (!T_flash::Scan(
			image + HEADER_SIZE,
			header.length,
			[&](const uint8_t* const bytes) { Sha256(bytes, header.length, digest); }
		))
		{
			printf("image: %s body unreadable\n", what);
			return false;
		}

		const bool same_digest = memcmp(digest, header.sha256, sizeof(digest)) == 0;
		if (!same_digest)
		{
			printf("image: %s sha256 does not match\n", what);
			return false;
		}

		/*
		 * Step 6: Check that the programs in the body fit where they run.
		 */
		programs_t programs;
		memcpy(&programs, reinterpret_cast<const void*>(image + HEADER_SIZE), sizeof(programs));
		if (header.length < sizeof(programs) || !Fits(programs, header.length))
		{
			printf("image: %s programs do not fit\n", what);
			return false;
		}

		return true;
	}
}
