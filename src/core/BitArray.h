#pragma once

#include <climits>
#include <type_traits>
#include <cstdint>
#include <cstddef>

#include "core/RegisterAccess.h"

/**
 * Equal fields of W bits in an integer, field 0 at bit 0, plain or a hardware register alike.
 *
 * A register is a BitArray reached through a volatile pointer, so every method comes twice, plain and volatile. As in
 * Bitfields, the volatile one loads and stores the storage once each.
 *
 * A write-only register is never loaded: writing a field starts from zero, as the register would read, and stores the
 * word once, and the volatile reads are not there to call.
 *
 * @tparam T The storage, an integer type and never volatile itself.
 * @tparam W Each field's width in bits.
 * @tparam T_Access Whether a register reads back, or is written only.
 */
template <typename T, size_t W = 1, register_access_t T_Access = register_access_t::READ_WRITE>
class BitArray
{
public:
	/**
	 * Every field zero.
	 */
	constexpr BitArray() :
		value()
	{

	}

	/**
	 * The storage's width in bits.
	 */
	static constexpr size_t LENGTH = sizeof(T) * CHAR_BIT;

	/**
	 * The fields the storage holds.
	 */
	static constexpr size_t COUNT = LENGTH / W;

	/**
	 * One field's bits, shifted down to bit 0.
	 *
	 * @tparam idx The field, below COUNT.
	 *
	 * @return The field's value.
	 */
	template <size_t idx>
	constexpr T Get() const
	{
		return field<idx>(read());
	}

	/**
	 * As Get, from a register in one load.
	 *
	 * @tparam idx The field, below COUNT.
	 *
	 * @return The field's value.
	 */
	template <size_t idx>
	T Get() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return field<idx>(read());
	}

	/**
	 * Sets every bit of one field.
	 *
	 * @tparam idx The field, below COUNT.
	 */
	template <size_t idx>
	constexpr void Set()
	{
		write(ones<idx>(read()));
	}

	/**
	 * As Set, on a register in one load and one store.
	 *
	 * @tparam idx The field, below COUNT.
	 */
	template <size_t idx>
	void Set() volatile
	{
		write(ones<idx>(read()));
	}

	/**
	 * Writes one field, keeping only the value's low W bits.
	 *
	 * @tparam N The field, below COUNT.
	 * @param value The field's new value.
	 */
	template <size_t N>
	constexpr void Set(const T value)
	{
		write(with<N>(read(), value));
	}

	/**
	 * As Set, on a register in one load and one store.
	 *
	 * @tparam N The field, below COUNT.
	 * @param value The field's new value.
	 */
	template <size_t N>
	void Set(const T value) volatile
	{
		write(with<N>(read(), value));
	}

	/**
	 * Writes one field with a value known at build time, keeping only its low W bits.
	 *
	 * @tparam N The field, below COUNT.
	 * @tparam value The field's new value.
	 */
	template <size_t N, T value>
	constexpr void Set()
	{
		write(with<N, value>(read()));
	}

	/**
	 * As Set, on a register in one load and one store.
	 *
	 * @tparam N The field, below COUNT.
	 * @tparam value The field's new value.
	 */
	template <size_t N, T value>
	void Set() volatile
	{
		write(with<N, value>(read()));
	}

	/**
	 * Clears some bits, then sets others: several fields written at once, by masks Mask and Bits build.
	 *
	 * @param clear The bits to clear.
	 * @param set The bits to set, within clear.
	 */
	constexpr void Modify(const T clear, const T set)
	{
		write((read() & ~clear) | set);
	}

	/**
	 * As Modify, on a register in one load and one store.
	 *
	 * @param clear The bits to clear.
	 * @param set The bits to set, within clear.
	 */
	void Modify(const T clear, const T set) volatile
	{
		write((read() & ~clear) | set);
	}

	/**
	 * One field's bits in place, for a mask Modify takes: the field's index need only be known when the mask is built.
	 *
	 * @param idx The field, below COUNT.
	 *
	 * @return The field's bits, every other bit zero.
	 */
	static constexpr T Mask(const size_t idx)
	{
		return static_cast<T>(MASK << (idx * W));
	}

	/**
	 * A value's low W bits moved to one field's place, for a mask Modify takes, as Mask builds one.
	 *
	 * @param idx The field, below COUNT.
	 * @param value The field's value.
	 *
	 * @return The value in place, every other bit zero.
	 */
	static constexpr T Bits(const size_t idx, const T value)
	{
		return static_cast<T>((value & MASK) << (idx * W));
	}

	/**
	 * Replaces every field at once.
	 *
	 * @param value The storage's new value.
	 *
	 * @return This value.
	 */
	constexpr BitArray& operator=(const T value)
	{
		write(value);
		return *this;
	}

	/**
	 * Writes a register's whole value in one store, as a write-only register takes several fields at once.
	 *
	 * @param value The storage's new value.
	 */
	void operator=(const T value) volatile
	{
		write(value);
	}

	/**
	 * The whole storage.
	 *
	 * @return Every field at once.
	 */
	constexpr operator T() const
	{
		return read();
	}

	/**
	 * A register's whole value, in one load.
	 *
	 * @return Every field at once.
	 */
	operator T() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return read();
	}

private:
	static_assert(std::is_integral_v<T> && !std::is_volatile_v<T>, "a register is reached through a volatile pointer, never a volatile T");

	/**
	 * One field's bits, at bit 0, built in the storage's unsigned type so no width overflows the shift.
	 */
	static constexpr T MASK = []
	{
		using unsigned_t = std::make_unsigned_t<T>;
		if constexpr (W >= LENGTH)
			return static_cast<T>(~unsigned_t());
		else
			return static_cast<T>((static_cast<unsigned_t>(1) << W) - 1);
	}();

	/**
	 * One field's bits in a value, shifted down to bit 0.
	 *
	 * @tparam idx The field, below COUNT.
	 * @param value The storage's value.
	 *
	 * @return The field's value.
	 */
	template <size_t idx>
	static constexpr T field(const T value)
	{
		static_assert(idx < COUNT);
		constexpr size_t shift = idx * W;
		constexpr T shifted_mask = MASK << shift;
		return (shifted_mask & value) >> shift;
	}

	/**
	 * A value with every bit of one field set.
	 *
	 * @tparam idx The field, below COUNT.
	 * @param value The storage's value.
	 *
	 * @return value with the field's bits set.
	 */
	template <size_t idx>
	static constexpr T ones(const T value)
	{
		static_assert(idx < COUNT);
		constexpr size_t shift = idx * W;
		return value | (MASK << shift);
	}

	/**
	 * A value with one field replaced, keeping only the new value's low W bits.
	 *
	 * @tparam N The field, below COUNT.
	 * @param to The storage's value.
	 * @param value The field's new value.
	 *
	 * @return to with the field replaced.
	 */
	template <size_t N>
	static constexpr T with(const T to, const T value)
	{
		static_assert(N < COUNT);
		constexpr size_t shift = N * W;
		constexpr T clear_mask = MASK << shift;
		return (to & ~clear_mask) | ((value & MASK) << shift);
	}

	/**
	 * As with, the new value known at build time.
	 *
	 * @tparam N The field, below COUNT.
	 * @tparam value The field's new value.
	 * @param to The storage's value.
	 *
	 * @return to with the field replaced.
	 */
	template <size_t N, T value>
	static constexpr T with(const T to)
	{
		static_assert(N < COUNT);
		constexpr size_t shift = N * W;
		constexpr T clear_mask = MASK << shift;
		constexpr T value_mask = (value & MASK) << shift;
		return (to & ~clear_mask) | value_mask;
	}

	/**
	 * Reads the storage.
	 *
	 * @return The storage's value.
	 */
	constexpr T read() const
	{
		return value;
	}

	/**
	 * Reads a register's storage in one load.
	 *
	 * A write-only register gives zero with no load, as it would read, so writing a field starts from zero.
	 *
	 * @return The storage's value.
	 */
	T read() const volatile
	{
		if constexpr (T_Access == register_access_t::WRITE_ONLY)
			return T();
		else
			return value;
	}

	/**
	 * Replaces the storage.
	 *
	 * @param value The new value.
	 */
	constexpr void write(const T value)
	{
		this->value = value;
	}

	/**
	 * Replaces a register's storage in one store.
	 *
	 * @param value The new value.
	 */
	void write(const T value) volatile
	{
		this->value = value;
	}

	/**
	 * The storage, every field at once.
	 */
	T value;
};
