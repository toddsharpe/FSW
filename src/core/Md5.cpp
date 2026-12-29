#include "core/Md5.h"
#include <cstring>

namespace
{
	/**
	 * The table T[1 ... 64], the integer part of 4294967296 times abs(sin(i)) (RFC 1321 3.4).
	 */
	constexpr uint32_t K[64] =
	{
		0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
		0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
		0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
		0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
		0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
		0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
		0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
		0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
	};

	/**
	 * Each operation's rotate amount s, sixteen to a round (RFC 1321 3.4).
	 */
	constexpr uint32_t S[64] =
	{
		7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
		5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
		4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
		6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
	};

	/**
	 * Rotates a word left, the X <<< s of RFC 1321 (RFC 1321 2).
	 *
	 * @param x The word.
	 * @param n The bits to rotate by, which must be from 1 to 31.
	 *
	 * @return x rotated left by n bits.
	 */
	uint32_t rotl(const uint32_t x, const uint32_t n)
	{
		return (x << n) | (x >> (32 - n));
	}

	/**
	 * Folds one 64-byte block into the running state (RFC 1321 3.4).
	 *
	 * The block is sixteen words, each read low-order byte first (RFC 1321 2). The 64 operations take F, G, H and I in
	 * turn, sixteen each, with each round's order of words.
	 *
	 * @param[in,out] state The words A, B, C and D.
	 * @param in The block, 64 bytes.
	 */
	void block(uint32_t state[4], const uint8_t* const in)
	{
		/*
		 * Step 1: Read the block as sixteen words, low-order byte first.
		 */
		uint32_t m[16];
		for (size_t i = 0; i < 16; i++)
			m[i] = in[i * 4] | (in[i * 4 + 1] << 8) | (in[i * 4 + 2] << 16) | (static_cast<uint32_t>(in[i * 4 + 3]) << 24);

		/*
		 * Step 2: Run the 64 operations on a copy of the state.
		 */
		uint32_t a = state[0];
		uint32_t b = state[1];
		uint32_t c = state[2];
		uint32_t d = state[3];
		for (uint32_t i = 0; i < 64; i++)
		{
			uint32_t f;
			uint32_t g;
			if (i < 16)
			{
				f = (b & c) | (~b & d);
				g = i;
			}
			else if (i < 32)
			{
				f = (d & b) | (~d & c);
				g = (5 * i + 1) % 16;
			}
			else if (i < 48)
			{
				f = b ^ c ^ d;
				g = (3 * i + 5) % 16;
			}
			else
			{
				f = c ^ (b | ~d);
				g = (7 * i) % 16;
			}

			const uint32_t next = d;
			d = c;
			c = b;
			b = b + rotl(a + f + K[i] + m[g], S[i]);
			a = next;
		}

		/*
		 * Step 3: Add the result into the state.
		 */
		state[0] += a;
		state[1] += b;
		state[2] += c;
		state[3] += d;
	}
}

/**
 * Hashes the whole blocks where they lie, then pads the tail in a buffer of two blocks: a one bit, zeros to eight bytes
 * short of a block, and the message's length in bits, low-order byte first (RFC 1321 3.1, 3.2).
 */
void Md5::Compute(const void* const data, const size_t length, uint8_t digest[DIGEST_SIZE])
{
	/*
	 * Step 1: Start A, B, C and D at their initial values (RFC 1321 3.3).
	 */
	uint32_t state[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
	const uint8_t* bytes = static_cast<const uint8_t*>(data);

	/*
	 * Step 2: Fold in each whole block.
	 */
	size_t left = length;
	while (left >= 64)
	{
		block(state, bytes);
		bytes += 64;
		left -= 64;
	}

	/*
	 * Step 3: Pad the tail with a one bit, zeros and the bit length, and fold it in (RFC 1321 3.1, 3.2).
	 */
	uint8_t tail[128] = {};
	memcpy(tail, bytes, left);
	tail[left] = 0x80;
	const size_t blocks = left < 56 ? 1 : 2;
	const uint64_t bits = static_cast<uint64_t>(length) * 8;
	for (size_t i = 0; i < 8; i++)
		tail[blocks * 64 - 8 + i] = static_cast<uint8_t>(bits >> (8 * i));
	for (size_t i = 0; i < blocks; i++)
		block(state, tail + i * 64);

	/*
	 * Step 4: Write out A to D, each low-order byte first (RFC 1321 3.5).
	 */
	for (size_t i = 0; i < 4; i++)
		for (size_t j = 0; j < 4; j++)
			digest[i * 4 + j] = static_cast<uint8_t>(state[i] >> (8 * j));
}
