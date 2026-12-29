#pragma once

#include "core/Error.h"
#include "core/ByteSwap.h"
#include <cstdint>
#include <cstddef>

/**
 * Writes big-endian values into a buffer in order, as the wire formats carry them.
 *
 * Every write asserts that it stays inside the buffer, so an oversized packet stops the program rather than writing
 * past its end.
 *
 * An open idea: take a buffer and track the bytes written in a count.
 */
class Serializer
{
public:
	/**
	 * Starts writing at the array's first byte.
	 *
	 * @tparam N The array's length in bytes.
	 * @param buffer The bytes to write, which must outlive the writer.
	 */
	template <size_t N>
	Serializer(uint8_t (&buffer)[N]) : buffer(buffer), length(N), offset()
	{

	}

	/**
	 * Starts writing at the buffer's first byte.
	 *
	 * @param buffer The bytes to write, which must outlive the writer.
	 * @param length The buffer's length in bytes.
	 */
	Serializer(uint8_t* const buffer, const size_t length) : buffer(buffer), length(length), offset()
	{

	}

	/**
	 * Writes one value, swapped from host order to big-endian.
	 *
	 * @tparam T A type ByteSwap takes.
	 * @param value The value.
	 */
	template <typename T>
	void Write(const T value)
	{
		constexpr size_t size = sizeof(T);
		DebugAssert(size <= length && offset <= length - size);

		const T swapped = ByteSwap<T>(value);
		memcpy(&buffer[offset], &swapped, size);
		offset += size;
	}

	/**
	 * Writes N bytes as one big-endian value, reversing them from host order as Write swaps a scalar.
	 *
	 * @tparam N The field's length in bytes.
	 * @param from The field in host order.
	 */
	template <size_t N>
	void Write(const uint8_t (&from)[N])
	{
		/*
		 * Step 1: Copy the field.
		 */
		DebugAssert(N <= length && offset <= length - N);
		memcpy(&buffer[offset], from, N);

		/*
		 * Step 2: Reverse its bytes in place to big-endian.
		 */
		for (size_t i = 0; i < N / 2; i++)
		{
			uint8_t temp = buffer[i + offset];
			buffer[i + offset] = buffer[offset + N - i - 1];
			buffer[offset + N - i - 1] = temp;
		}

		offset += N;
	}

	/**
	 * Writes N bytes as they lie, with no swap.
	 *
	 * @tparam N The field's length in bytes.
	 * @param from The bytes.
	 */
	template <size_t N>
	void WriteBytes(const uint8_t (&from)[N])
	{
		WriteBytes(from, N);
	}

	/**
	 * Writes bytes as they lie, with no swap.
	 *
	 * @param from The bytes, at least bytes long.
	 * @param bytes How many bytes to write.
	 */
	void WriteBytes(const void* const from, const size_t bytes)
	{
		DebugAssert(bytes <= length && offset <= length - bytes);
		memcpy(&buffer[offset], from, bytes);

		offset += bytes;
	}

	/**
	 * The bytes written so far, skips and padding included.
	 *
	 * @return The offset of the next byte to write.
	 */
	size_t Bytes() const
	{
		return offset;
	}

	/**
	 * Moves back to the buffer's first byte, leaving what was written in place.
	 */
	void Reset()
	{
		offset = 0;
	}

	/**
	 * Steps over bytes without writing them.
	 *
	 * @param skip How many bytes to skip.
	 */
	void Skip(const size_t skip)
	{
		DebugAssert(length - offset >= skip);
		offset += skip;
	}

	/**
	 * Steps forward to an offset without writing the bytes between, doing nothing when past it already.
	 *
	 * @param size The offset to reach, which must lie within the buffer.
	 */
	void PadTo(const size_t size)
	{
		if (offset > size)
			return;
		DebugAssert(size <= length);

		const size_t diff = size - offset;
		offset += diff;
	}

private:
	/**
	 * The bytes written to.
	 */
	uint8_t* const buffer;

	/**
	 * The buffer's length in bytes.
	 */
	const size_t length;

	/**
	 * The next byte to write.
	 */
	size_t offset;
};
