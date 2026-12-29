#pragma once

#include <cstdint>

/**
 * A time in milliseconds.
 */
typedef int64_t milli_t;

/**
 * A time in nanoseconds.
 */
typedef int64_t nano_t;

/**
 * One second, a billion nanoseconds.
 */
static constexpr nano_t SECOND = 1'000'000'000;

/**
 * Converts milliseconds to nanoseconds.
 *
 * @param time The time in milliseconds.
 *
 * @return The same time in nanoseconds.
 */
constexpr nano_t ToNano(const milli_t time)
{
	return time * (SECOND / 1000);
}

/**
 * A span of time in whole milliseconds, rounded up.
 *
 * @param nano The span in nanoseconds, which must not be negative.
 *
 * @return The span in milliseconds, any part of a millisecond counting as a whole one.
 */
constexpr milli_t ToMilli(const nano_t nano)
{
	return (nano + 999'999) / 1000'000;
}

/**
 * The period of 1 Hz.
 */
constexpr nano_t HZ_1 = SECOND;

/**
 * The period of 2 Hz.
 */
constexpr nano_t HZ_2 = SECOND / 2;

/**
 * The period of 10 Hz.
 */
constexpr nano_t HZ_10 = SECOND / 10;

/**
 * The period of 20 Hz.
 */
constexpr nano_t HZ_20 = SECOND / 20;

/**
 * The period of 100 Hz.
 */
constexpr nano_t HZ_100 = SECOND / 100;

/**
 * The period of 200 Hz.
 */
constexpr nano_t HZ_200 = SECOND / 200;
