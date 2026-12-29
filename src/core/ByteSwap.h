#pragma once

#include <cstdint>

/**
 * A value with its bytes in the opposite order, as between the host's order and a big-endian wire or part.
 *
 * Only the types specialized below exist; any other fails to link.
 *
 * @tparam T The value's type.
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <typename T>
T ByteSwap(const T value);

/**
 * A char unchanged, one byte having no order.
 *
 * @param value The value.
 *
 * @return value.
 */
template <>
inline char ByteSwap<char>(const char value)
{
	return value;
}

/**
 * A bool unchanged, one byte having no order.
 *
 * @param value The value.
 *
 * @return value.
 */
template <>
inline bool ByteSwap<bool>(const bool value)
{
	return value;
}

/**
 * A uint8_t unchanged, one byte having no order.
 *
 * @param value The value.
 *
 * @return value.
 */
template <>
inline uint8_t ByteSwap<uint8_t>(const uint8_t value)
{
	return value;
}

/**
 * An int8_t unchanged, one byte having no order.
 *
 * @param value The value.
 *
 * @return value.
 */
template <>
inline int8_t ByteSwap<int8_t>(const int8_t value)
{
	return value;
}

/**
 * A uint16_t with its two bytes swapped.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline uint16_t ByteSwap<uint16_t>(const uint16_t value)
{
	return __builtin_bswap16(value);
}

/**
 * An int16_t with its two bytes swapped.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline int16_t ByteSwap<int16_t>(const int16_t value)
{
	return __builtin_bswap16(value);
}

/**
 * A uint32_t with its four bytes reversed.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline uint32_t ByteSwap<uint32_t>(const uint32_t value)
{
	return __builtin_bswap32(value);
}

/**
 * An int32_t with its four bytes reversed.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline int32_t ByteSwap<int32_t>(const int32_t value)
{
	return __builtin_bswap32(value);
}

/**
 * A uint64_t with its eight bytes reversed.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline uint64_t ByteSwap<uint64_t>(const uint64_t value)
{
	return __builtin_bswap64(value);
}

/**
 * An int64_t with its eight bytes reversed.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline int64_t ByteSwap<int64_t>(const int64_t value)
{
	return __builtin_bswap64(value);
}

/**
 * A float with the four bytes of its bits reversed, copied through a uint32_t by memcpy.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline float ByteSwap<float>(const float value)
{
	/*
	 * Step 1: Copy the bits out as a word.
	 */
	uint32_t temp = 0;
	memcpy(&temp, &value, sizeof(value));

	/*
	 * Step 2: Reverse the word's bytes.
	 */
	temp = __builtin_bswap32(temp);

	/*
	 * Step 3: Copy the word back in as a float.
	 */
	float swapped = 0;
	memcpy(&swapped, &temp, sizeof(value));
	return swapped;
}

/**
 * A double with the eight bytes of its bits reversed, copied through a uint64_t by memcpy.
 *
 * @param value The value.
 *
 * @return The value, its bytes reversed.
 */
template <>
inline double ByteSwap<double>(const double value)
{
	/*
	 * Step 1: Copy the bits out as a word.
	 */
	uint64_t temp = 0;
	memcpy(&temp, &value, sizeof(value));

	/*
	 * Step 2: Reverse the word's bytes.
	 */
	temp = __builtin_bswap64(temp);

	/*
	 * Step 3: Copy the word back in as a double.
	 */
	double swapped = 0;
	memcpy(&swapped, &temp, sizeof(value));
	return swapped;
}
