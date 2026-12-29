#pragma once

#include "core/Error.h"
#include "core/ByteSwap.h"

#include <cstdint>
#include <cstddef>
#include <cstring>

/**
 * Reads big-endian values from a buffer in order, as the wire formats carry them.
 *
 * Every read asserts that it stays inside the buffer, so a short packet stops the program rather than reading past its end.
 */
class Deserializer
{
public:
	/**
	 * Starts reading at the buffer's first byte.
	 *
	 * @param buffer The bytes to read, which must outlive the reader.
	 * @param length The buffer's length in bytes.
	 */
	Deserializer(const uint8_t* const buffer, const size_t length) :
		buffer(buffer),
		length(length),
		offset()
	{

	}

	/**
	 * Reads one big-endian value and swaps it to host order.
	 *
	 * @tparam T A type ByteSwap takes.
	 *
	 * @return The value.
	 */
	template <typename T>
	T Read()
	{
		constexpr size_t size = sizeof(T);
		DebugAssert(size <= length && offset <= length - size);

		T temp = {};
		memcpy(&temp, &buffer[offset], size);
		offset += size;
		return ByteSwap<T>(temp);
	}

	/**
	 * Reads one byte.
	 *
	 * @return The byte.
	 */
	uint8_t ReadU8()
	{
		DebugAssert(offset < length);

		uint8_t ret = buffer[offset];
		offset++;

		return ret;
	}

	/**
	 * Reads a big-endian 16-bit word.
	 *
	 * @return The word in host order.
	 */
	uint16_t ReadU16()
	{
		constexpr size_t size = sizeof(uint16_t);
		DebugAssert(size <= length && offset <= length - size);

		uint16_t temp = {};
		memcpy(&temp, &buffer[offset], size);
		offset += size;
		temp = __builtin_bswap16(temp);

		return temp;
	}

	/**
	 * Reads a big-endian signed 16-bit word.
	 *
	 * @return The word in host order.
	 */
	int16_t ReadI16()
	{
		constexpr size_t size = sizeof(int16_t);
		DebugAssert(size <= length && offset <= length - size);

		int16_t temp = {};
		memcpy(&temp, &buffer[offset], size);
		offset += size;
		temp = __builtin_bswap16(temp);

		return temp;
	}

	/**
	 * Reads a big-endian 32-bit word.
	 *
	 * @return The word in host order.
	 */
	uint32_t ReadU32()
	{
		constexpr size_t size = sizeof(uint32_t);
		DebugAssert(size <= length && offset <= length - size);

		uint32_t temp = {};
		memcpy(&temp, &buffer[offset], size);
		offset += size;
		temp = __builtin_bswap32(temp);

		return temp;
	}

	/**
	 * Reads a big-endian signed 64-bit word.
	 *
	 * @return The word in host order.
	 */
	int64_t ReadI64()
	{
		constexpr size_t size = sizeof(int64_t);
		DebugAssert(size <= length && offset <= length - size);

		int64_t temp = {};
		memcpy(&temp, &buffer[offset], size);
		offset += size;
		temp = __builtin_bswap64(temp);

		return temp;
	}

	/**
	 * Reads N bytes as one big-endian value, reversing them into host order as Read swaps a scalar.
	 *
	 * @tparam N The field's length in bytes.
	 * @param[out] dest The field, its bytes reversed.
	 */
	template <size_t N>
	void Read(uint8_t (&dest)[N])
	{
		/*
		 * Step 1: Copy the field.
		 */
		DebugAssert(N <= length && offset <= length - N);

		memcpy(dest, &buffer[offset], N);
		offset += N;

		/*
		 * Step 2: Reverse its bytes into host order.
		 */
		for (size_t i = 0; i < N / 2; i++)
		{
			uint8_t temp = dest[i];
			dest[i] = dest[N - i - 1];
			dest[N - i - 1] = temp;
		}
	}

	/**
	 * Reads N bytes as they lie, with no swap.
	 *
	 * @tparam N The field's length in bytes.
	 * @param[out] dest The bytes.
	 */
	template <size_t N>
	void ReadBytes(uint8_t (&dest)[N])
	{
		ReadBytes(dest, N);
	}

	/**
	 * Reads bytes as they lie, with no swap.
	 *
	 * @param[out] to Where the bytes go, at least bytes long.
	 * @param bytes How many bytes to read.
	 */
	void ReadBytes(void* const to, const size_t bytes)
	{
		DebugAssert(bytes <= length && offset <= length - bytes);

		memcpy(to, &buffer[offset], bytes);
		offset += bytes;
	}

	/**
	 * Steps over bytes without reading them.
	 *
	 * @param size How many bytes to skip.
	 */
	void Skip(const size_t size)
	{
		DebugAssert(size <= length && offset <= length - size);
		offset += size;
	}

	/**
	 * The next byte to read, for handing the rest of the buffer on without copying.
	 *
	 * @return A pointer to the next byte; Remaining bytes follow it.
	 */
	const uint8_t* Peek() const
	{
		return &buffer[offset];
	}

	/**
	 * The bytes not yet read.
	 *
	 * @return The buffer's length less the bytes read or skipped.
	 */
	size_t Remaining() const
	{
		return length - offset;
	}

private:
	/**
	 * The bytes read from.
	 */
	const uint8_t* const buffer;

	/**
	 * The buffer's length in bytes.
	 */
	const size_t length;

	/**
	 * The next byte to read.
	 */
	size_t offset;
};
