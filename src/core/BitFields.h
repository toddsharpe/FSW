#pragma once

#include <array>
#include <climits>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <tuple>
#include <limits>

#include "core/RegisterAccess.h"

namespace
{
	/**
	 * The first element of a range equal to a value, as std::find finds it, usable at compile time.
	 *
	 * @tparam T_Iterator The range's iterator.
	 * @tparam T The value's type.
	 * @param first The range's first element.
	 * @param last The range's end.
	 * @param value The value to look for.
	 *
	 * @return The first match, or last when there is none.
	 */
	template<typename T_Iterator, typename T>
	constexpr T_Iterator find(T_Iterator first, T_Iterator last, const T value)
	{
		for (; first != last; ++first)
		{
			if (*first == value)
			{
				return first;
			}
		}
		return last;
	}

	/**
	 * A range's elements added to a starting value, as std::accumulate adds them, usable at compile time.
	 *
	 * @tparam T_Iterator The range's iterator.
	 * @tparam T The sum's type.
	 * @param first The range's first element.
	 * @param last The range's end.
	 * @param init The starting value.
	 *
	 * @return The sum.
	 */
	template<typename T_Iterator, typename T>
	constexpr T accumulate(T_Iterator first, T_Iterator last, const T init)
	{
		T value = init;
		for (; first != last; ++first)
		{
			value += *first;
		}
		return value;
	}
}

/**
 * Bits something may read or write, addressed by the enum member that names them.
 *
 * @tparam T_Id The enum member that names the field.
 * @tparam T_Size The field's width in bits.
 */
template<auto T_Id, uint32_t T_Size>
struct Field
{
	/**
	 * The enum member that names the field.
	 */
	static inline constexpr auto ID = T_Id;

	/**
	 * The field's width in bits.
	 */
	static inline constexpr uint32_t SIZE = T_Size;

	/**
	 * A named field, not a gap.
	 */
	static inline constexpr bool RESERVED = false;
};

/**
 * A gap nothing may name: it has a width and no id, so the fields above it still shift by it.
 *
 * @tparam T_Size The gap's width in bits.
 */
template<uint32_t T_Size>
struct ReservedField
{
	/**
	 * The gap's width in bits.
	 */
	static inline constexpr uint32_t SIZE = T_Size;

	/**
	 * A gap, which no id names.
	 */
	static inline constexpr bool RESERVED = true;
};

/**
 * A value for one field, tagged with the field's id, as Set and Build take it.
 *
 * @tparam T_Id The enum member that names the field.
 * @tparam T_Type The storage type the value is held in.
 */
template<auto T_Id, typename T_Type>
struct FieldValue
{
	/**
	 * Holds a value for the field.
	 *
	 * @param _value The value, at bit 0; bits past the field's width are dropped when it is set.
	 */
	constexpr FieldValue(const T_Type _value) : value(_value)
	{

	}
	
	/**
	 * The value.
	 *
	 * @return The value, at bit 0.
	 */
	constexpr T_Type Value() const
	{
		return value;
	}

	/**
	 * The field the value is for.
	 */
	static constexpr auto ID = T_Id;

	/**
	 * The value, at bit 0.
	 */
	const T_Type value;
};

/**
 * The field operations on a plain integer, with their tables built at compile time from the field list.
 *
 * The entries are listed from bit 0 up, reserved gaps included, and must fill T_Type exactly with no id named twice.
 *
 * @tparam T_Type The storage, an integer type.
 * @tparam T_Fields The Field and ReservedField entries, from bit 0 up.
 */
template<typename T_Type, typename... T_Fields>
class BitOps
{
public:
	/**
	 * A value for the field T_Id, as Set takes it.
	 */
	template <auto T_Id>
	using value_t = FieldValue<T_Id, T_Type>;

	constexpr BitOps() = delete;

	/**
	 * One field's bits in a value, shifted down to bit 0.
	 *
	 * @tparam T_Id The field.
	 * @param value The storage's value.
	 *
	 * @return The field's value.
	 */
	template<auto T_Id>
	static constexpr auto GetItem(const T_Type value)
	{
		return get_impl<T_Id>(value);
	}

	/**
	 * Several fields' values at once.
	 *
	 * @tparam T_Ids The fields.
	 * @param value The storage's value.
	 *
	 * @return The fields' values as a tuple, in the order asked.
	 */
	template<auto... T_Ids>
	static constexpr auto Get(const T_Type value)
	{
		return std::make_tuple(get_impl<T_Ids>(value)...);
	}

	/**
	 * Writes field values into an integer, each field cleared first and each value kept to its field's width.
	 *
	 * @tparam T_Values The values' FieldValue types.
	 * @param[in,out] to The storage's value.
	 * @param values The values.
	 */
	template <typename... T_Values>
	static constexpr void Set(T_Type& to, const T_Values... values)
	{
		const std::tuple<T_Type, T_Type> masks = set_impl(values...);
		const T_Type clear_mask = std::get<0>(masks);
		const T_Type set_mask = std::get<1>(masks);

		to = ((to & ~clear_mask) | set_mask);
	}

	/**
	 * Sets every bit of the named fields.
	 *
	 * @tparam T_Ids The fields.
	 * @param[in,out] to The storage's value.
	 */
	template<auto... T_Ids>
	static constexpr void Set(T_Type& to)
	{
		constexpr T_Type clear_mask = build_clear_mask<T_Ids...>();
		to = to | clear_mask;
	}

	/**
	 * Clears every bit of the named fields.
	 *
	 * @tparam T_Ids The fields.
	 * @param[in,out] to The storage's value.
	 */
	template<auto... T_Ids>
	static constexpr void Clear(T_Type& to)
	{
		constexpr T_Type clear_mask = build_clear_mask<T_Ids...>();
		to = to & ~clear_mask;
	}

	/**
	 * The bits under every ReservedField, which have no id to ask for one by one.
	 *
	 * @param value The storage's value.
	 *
	 * @return The reserved bits, in place, every other bit zero.
	 */
	static constexpr T_Type GetReserved(const T_Type value)
	{
		return value & RESERVED_MASK;
	}

private:
	/**
	 * The entries in the field list, reserved gaps included.
	 */
	static constexpr size_t NUM_FIELDS = sizeof...(T_Fields);

	/**
	 * Each entry's width, reserved gaps included, which is what makes the shifts land right.
	 */
	static constexpr std::array FIELD_SIZES = { T_Fields::SIZE... };

	/**
	 * Where a named field sits in the list, counting the reserved entries so a shift lands on its bits.
	 *
	 * A reserved entry has no id, and an id of another enum type is not this one.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return The field's index, or NUM_FIELDS when no entry matches.
	 */
	template<auto T_Id>
	static constexpr size_t find_index()
	{
		size_t found = NUM_FIELDS;
		size_t at = 0;

		([&]()
		{
			if constexpr (!T_Fields::RESERVED)
			{
				if constexpr (std::is_same_v<std::remove_cv_t<decltype(T_Fields::ID)>, std::remove_cv_t<decltype(T_Id)>>)
				{
					if (T_Fields::ID == T_Id && found == NUM_FIELDS)
						found = at;
				}
			}

			at++;
		}(), ...);

		return found;
	}

	/**
	 * A named field's index, refused at compile time when no entry matches.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return The field's index.
	 */
	template<auto T_Id>
	static constexpr auto get_index()
	{
		constexpr size_t index = find_index<T_Id>();
		static_assert(index != NUM_FIELDS, "Field ID not found");
		return index;
	}

	/**
	 * One field's bits in a value, masked and shifted down to bit 0.
	 *
	 * @tparam T_Id The field.
	 * @param value The storage's value.
	 *
	 * @return The field's value.
	 */
	template<auto T_Id>
	static constexpr auto get_impl(const T_Type value)
	{
		constexpr size_t idx = get_index<T_Id>();
		constexpr uint32_t shift = FIELD_SHIFTS[idx];
		constexpr T_Type field_mask = SHIFTED_FIELD_MASKS[idx];

		const T_Type masked = value & field_mask;
		return masked >> shift;
	}

	/**
	 * The masks a Set of field values applies.
	 *
	 * @tparam T_Values The values' FieldValue types.
	 * @param values The values.
	 *
	 * @return Every bit of the fields named, then the values in place.
	 */
	template <typename... T_Values>
	static constexpr std::tuple<T_Type, T_Type> set_impl(const T_Values... values)
	{
		constexpr T_Type clear_mask = build_clear_mask<T_Values::ID...>();
		T_Type set_mask = (... | build_set_mask(values));

		return { clear_mask, set_mask };
	}

	/**
	 * Every bit of the named fields.
	 *
	 * @tparam T_Ids The fields.
	 *
	 * @return The fields' bits, in place.
	 */
	template <auto... T_Ids>
	static constexpr T_Type build_clear_mask()
	{
		return (... | clear_mask<T_Ids>());
	}

	/**
	 * Every bit of one field.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return The field's bits, in place.
	 */
	template <auto T_Id>
	static constexpr T_Type clear_mask()
	{
		constexpr size_t idx = get_index<T_Id>();
		return SHIFTED_FIELD_MASKS[idx];
	}

	/**
	 * A field value kept to its field's width and shifted into place.
	 *
	 * @tparam T The value's FieldValue type.
	 * @param t The value.
	 *
	 * @return The value's bits, in place.
	 */
	template <typename T>
	static constexpr T_Type build_set_mask(const T t)
	{
		constexpr size_t idx = get_index<T::ID>();
		constexpr uint32_t shift = FIELD_SHIFTS[idx];
		constexpr T_Type mask = FIELD_MASKS[idx];
		const T_Type masked_value = t.Value() & mask;
		return static_cast<T_Type>(masked_value << shift);
	}

	/*
	 * The tables, built at compile time from the entries' widths.
	 */

	/**
	 * Each entry's shift: the widths of the entries below it, summed.
	 *
	 * @return The shifts, in list order.
	 */
	static constexpr std::array<uint32_t, NUM_FIELDS> build_field_shifts()
	{
		std::array<uint32_t, NUM_FIELDS> shifts = {};
		
		uint32_t position = 0;
		for (size_t i = 0; i < shifts.size(); i++)
		{
			shifts[i] = position;
			position += FIELD_SIZES[i];
		}

		return shifts;
	}

	/**
	 * Each entry's mask, at bit 0.
	 *
	 * An entry as wide as T_Type takes the type's max, since shifting one by the type's full width is undefined.
	 *
	 * @return The masks, in list order.
	 */
	static constexpr std::array<T_Type, NUM_FIELDS> build_field_masks() noexcept
	{
		std::array<T_Type, NUM_FIELDS> field_masks = {};

		constexpr auto one = static_cast<T_Type>(1);
		for (size_t i = 0; i < NUM_FIELDS; ++i)
		{
			auto field_size = static_cast<T_Type>(FIELD_SIZES[i]);
			field_masks[i] = (field_size == sizeof(T_Type) * 8) ? std::numeric_limits<T_Type>::max() : (one << field_size) - 1;
		}

		return field_masks;
	}

	/**
	 * Each entry's mask, shifted into place.
	 *
	 * @return The masks, in list order.
	 */
	static constexpr std::array<T_Type, NUM_FIELDS> build_shifted_field_masks() noexcept
	{
		std::array<T_Type, NUM_FIELDS> masks = {};

		for (size_t i = 0; i < NUM_FIELDS; ++i)
		{
			auto mask = FIELD_MASKS[i];
			auto shift = FIELD_SHIFTS[i];
			masks[i] = mask << shift;
		}

		return masks;
	}

	/**
	 * Each entry's shift.
	 */
	static constexpr std::array<uint32_t, NUM_FIELDS> FIELD_SHIFTS = build_field_shifts();

	/**
	 * Each entry's mask, at bit 0.
	 */
	static constexpr std::array<T_Type, NUM_FIELDS> FIELD_MASKS = build_field_masks();

	/**
	 * Each entry's mask, in place.
	 */
	static constexpr std::array<T_Type, NUM_FIELDS> SHIFTED_FIELD_MASKS = build_shifted_field_masks();

	/**
	 * Whether each entry is a reserved gap.
	 */
	static constexpr std::array FIELD_RESERVED = { T_Fields::RESERVED... };

	/**
	 * Every reserved gap's bits.
	 *
	 * @return The gaps' bits, in place.
	 */
	static constexpr T_Type build_reserved_mask() noexcept
	{
		T_Type mask = 0;
		for (size_t i = 0; i < NUM_FIELDS; ++i)
		{
			if (FIELD_RESERVED[i])
				mask |= SHIFTED_FIELD_MASKS[i];
		}

		return mask;
	}

	/**
	 * Every reserved gap's bits, in place.
	 */
	static constexpr T_Type RESERVED_MASK = build_reserved_mask();

	/*
	 * Checks on the field list, for the static_asserts below.
	 */

	/**
	 * Whether no two fields answer to one id.
	 *
	 * Two would make GetItem about whichever came first. Reserved entries have no id.
	 *
	 * @return true when each named field's id finds that field.
	 */
	static constexpr bool all_unique()
	{
		bool unique = true;
		size_t at = 0;

		([&]()
		{
			if constexpr (!T_Fields::RESERVED)
			{
				if (find_index<T_Fields::ID>() != at)
					unique = false;
			}

			at++;
		}(), ...);

		return unique;
	}

	/**
	 * The entries' widths, summed.
	 *
	 * @return The bits the list covers.
	 */
	static constexpr size_t total_bits()
	{
		return ::accumulate(std::begin(FIELD_SIZES), std::end(FIELD_SIZES), 0u);
	}

	static_assert(std::is_integral<T_Type>::value, "TType must be an integral type");
	static_assert(all_unique(), "Field IDs are not all unique.");
	static_assert(total_bits() == sizeof(T_Type) * CHAR_BIT, "Accumulated bit size is not equal to underlying type's bit size");
};

/**
 * Fields in an integer, plain or a hardware register alike.
 *
 * A register is one reached through a volatile pointer, so every method comes twice, and the volatile one loads and
 * stores the storage once each. The copy constructor and copy assignment are defaulted, so plain fields stay trivially
 * copyable; a register is copied out only through its value, in one load.
 *
 * A write-only register is never loaded: writing fields starts from zero, as the register would read, and stores the
 * word once, and the volatile reads are not there to call.
 *
 * Bit8, Bit16 and Bit32 below name a read-write one by width, as the generated headers in src/platform/stm32h7/svd
 * spell them; a write-only register names Bitfields itself.
 *
 * @tparam T_Type The storage, an integer type.
 * @tparam T_Access Whether a register reads back, or is written only.
 * @tparam T_Fields The Field and ReservedField entries, from bit 0 up.
 */
template<typename T_Type, register_access_t T_Access, typename... T_Fields>
class Bitfields
{
private:
	/**
	 * The operations on the plain value.
	 */
	using ops_t = BitOps<T_Type, T_Fields...>;

public:
	/**
	 * A value for the field T_Id, as Set and Build take it.
	 */
	template <auto T_Id>
	using value_t = FieldValue<T_Id, T_Type>;

	/**
	 * Every bit zero.
	 */
	constexpr Bitfields() : value()
	{

	}

	/**
	 * From a whole value.
	 *
	 * @param _value The storage's value.
	 */
	constexpr Bitfields(const T_Type _value) : value(_value)
	{

	}

	constexpr Bitfields(const Bitfields&) = default;
	constexpr Bitfields& operator=(const Bitfields&) = default;

	/**
	 * One field's bits, shifted down to bit 0.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return The field's value.
	 */
	template<auto T_Id>
	constexpr auto GetItem() const
	{
		return ops_t::template GetItem<T_Id>(read());
	}

	/**
	 * As GetItem, from a register in one load.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return The field's value.
	 */
	template<auto T_Id>
	auto GetItem() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return ops_t::template GetItem<T_Id>(read());
	}

	/**
	 * Whether a field reads 1, as a one-bit field does when set.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return true when the field reads 1.
	 */
	template<auto T_Id>
	constexpr bool IsSet() const
	{
		return GetItem<T_Id>() == 1;
	}

	/**
	 * As IsSet, from a register in one load.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return true when the field reads 1.
	 */
	template<auto T_Id>
	bool IsSet() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return GetItem<T_Id>() == 1;
	}

	/**
	 * Whether a field reads 0.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return true when every bit of the field is clear.
	 */
	template<auto T_Id>
	constexpr bool IsClear() const
	{
		return GetItem<T_Id>() == 0;
	}

	/**
	 * As IsClear, from a register in one load.
	 *
	 * @tparam T_Id The field.
	 *
	 * @return true when every bit of the field is clear.
	 */
	template<auto T_Id>
	bool IsClear() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return GetItem<T_Id>() == 0;
	}

	/**
	 * The bits under every ReservedField.
	 *
	 * A part reads its reserved bits as zero, so ones there are a bus answering for no part.
	 *
	 * @return The reserved bits, in place, every other bit zero.
	 */
	constexpr T_Type Reserved() const
	{
		return ops_t::GetReserved(read());
	}

	/**
	 * As Reserved, from a register in one load.
	 *
	 * @return The reserved bits, in place, every other bit zero.
	 */
	T_Type Reserved() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return ops_t::GetReserved(read());
	}

	/**
	 * Several fields' values at once.
	 *
	 * @tparam T_Ids The fields.
	 *
	 * @return The fields' values as a tuple, in the order asked.
	 */
	template<auto... T_Ids>
	constexpr auto Get() const
	{
		return ops_t::template Get<T_Ids...>(read());
	}

	/**
	 * As Get, from a register in one load.
	 *
	 * @tparam T_Ids The fields.
	 *
	 * @return The fields' values as a tuple, in the order asked.
	 */
	template<auto... T_Ids>
	auto Get() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return ops_t::template Get<T_Ids...>(read());
	}

	/**
	 * Writes field values, each field cleared first and each value kept to its field's width.
	 *
	 * @tparam T_Values The values' FieldValue types.
	 * @param values The values.
	 */
	template <typename... T_Values>
	constexpr void Set(const T_Values... values)
	{
		T_Type value = read();
		ops_t::template Set<T_Values...>(value, values...);
		write(value);
	}

	/**
	 * As Set, on a register in one load and one store.
	 *
	 * @tparam T_Values The values' FieldValue types.
	 * @param values The values.
	 */
	template <typename... T_Values>
	void Set(const T_Values... values) volatile
	{
		T_Type value = read();
		ops_t::template Set<T_Values...>(value, values...);
		write(value);
	}

	/**
	 * Sets every bit of the named fields.
	 *
	 * @tparam T_Ids The fields.
	 */
	template<auto... T_Ids>
	constexpr void Set()
	{
		T_Type value = read();
		ops_t::template Set<T_Ids...>(value);
		write(value);
	}

	/**
	 * As Set, on a register in one load and one store.
	 *
	 * @tparam T_Ids The fields.
	 */
	template<auto... T_Ids>
	void Set() volatile
	{
		T_Type value = read();
		ops_t::template Set<T_Ids...>(value);
		write(value);
	}

	/**
	 * Clears every bit of the named fields.
	 *
	 * @tparam T_Ids The fields.
	 */
	template<auto... T_Ids>
	constexpr void Clear()
	{
		T_Type value = read();
		ops_t::template Clear<T_Ids...>(value);
		write(value);
	}

	/**
	 * As Clear, on a register in one load and one store.
	 *
	 * @tparam T_Ids The fields.
	 */
	template<auto... T_Ids>
	void Clear() volatile
	{
		T_Type value = read();
		ops_t::template Clear<T_Ids...>(value);
		write(value);
	}

	/**
	 * A value built from field values, every other bit zero.
	 *
	 * Composed in plain memory, so a register's new contents fold into a constant and go out in one store.
	 *
	 * @tparam T_Values The values' FieldValue types.
	 * @param values The values.
	 *
	 * @return The value.
	 */
	template <typename... T_Values>
	static constexpr Bitfields Build(const T_Values... values)
	{
		T_Type value = {};
		ops_t::template Set<T_Values...>(value, values...);
		return Bitfields(value);
	}

	/**
	 * A value with every bit of the named fields set, every other bit zero.
	 *
	 * Composed in plain memory, as the other Build is.
	 *
	 * @tparam T_Ids The fields.
	 *
	 * @return The value.
	 */
	template<auto... T_Ids>
	static constexpr Bitfields Build()
	{
		T_Type value = {};
		ops_t::template Set<T_Ids...>(value);
		return Bitfields(value);
	}

	/**
	 * Replaces the whole value.
	 *
	 * @param other The new value.
	 *
	 * @return This value.
	 */
	constexpr Bitfields& operator=(const T_Type other)
	{
		write(other);
		return *this;
	}

	/**
	 * Writes a register's whole value in one store.
	 *
	 * A built value reaches a register through its conversion to T_Type: a copy assignment taking a volatile this would
	 * make every plain one non-trivial.
	 *
	 * @param other The new value.
	 */
	void operator=(const T_Type other) volatile
	{
		write(other);
	}

	/**
	 * The whole value.
	 *
	 * @return Every field at once.
	 */
	constexpr operator T_Type() const
	{
		return read();
	}

	/**
	 * A register's whole value, in one load.
	 *
	 * @return Every field at once.
	 */
	operator T_Type() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return read();
	}

	/**
	 * The whole value.
	 *
	 * @return Every field at once.
	 */
	constexpr T_Type Value() const
	{
		return read();
	}

	/**
	 * A register's whole value, in one load.
	 *
	 * @return Every field at once.
	 */
	T_Type Value() const volatile requires (T_Access == register_access_t::READ_WRITE)
	{
		return read();
	}

private:
	/**
	 * Reads the storage.
	 *
	 * @return The storage's value.
	 */
	constexpr T_Type read() const
	{
		return value;
	}

	/**
	 * Reads a register's storage in one load.
	 *
	 * A write-only register gives zero with no load, as it would read, so writing fields starts from zero.
	 *
	 * @return The storage's value.
	 */
	T_Type read() const volatile
	{
		if constexpr (T_Access == register_access_t::WRITE_ONLY)
			return T_Type();
		else
			return value;
	}

	/**
	 * Replaces the storage.
	 *
	 * @param value The new value.
	 */
	constexpr void write(const T_Type value)
	{
		this->value = value;
	}

	/**
	 * Replaces a register's storage in one store.
	 *
	 * @param value The new value.
	 */
	void write(const T_Type value) volatile
	{
		this->value = value;
	}

	/**
	 * The storage, every field at once.
	 */
	T_Type value;
};

/**
 * Fields in a byte, T_Fields from bit 0 up.
 */
template<typename... T_Fields>
using Bit8 = Bitfields<uint8_t, register_access_t::READ_WRITE, T_Fields...>;

/**
 * Fields in a 16-bit word, T_Fields from bit 0 up.
 */
template<typename... T_Fields>
using Bit16 = Bitfields<uint16_t, register_access_t::READ_WRITE, T_Fields...>;

/**
 * Fields in a 32-bit word, T_Fields from bit 0 up.
 */
template<typename... T_Fields>
using Bit32 = Bitfields<uint32_t, register_access_t::READ_WRITE, T_Fields...>;
