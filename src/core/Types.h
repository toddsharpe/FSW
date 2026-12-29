#pragma once

#include <cstdint>
#include <span>

/**
 * A run of bytes that may be written.
 */
using buffer_t = std::span<uint8_t>;

/**
 * A run of bytes that may only be read.
 */
using ro_buffer_t = std::span<const uint8_t>;
