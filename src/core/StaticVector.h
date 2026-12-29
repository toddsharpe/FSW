#pragma once

#include "core/Error.h"
#include <cstdint>
#include <cstring>

/**
 * A list of up to N items held in place, with no dynamic memory.
 *
 * Items are kept in the order added and copied in and out by value; removing one shifts those after it down.
 *
 * @tparam T The item, copyable and comparable with ==.
 * @tparam N The most items the list holds.
 */
template <typename T, size_t N>
class StaticVector
{
public:
	/**
	 * Starts empty.
	 */
	constexpr StaticVector() : count(), storage()
	{
	}

	/**
	 * Adds an item at the end.
	 *
	 * @param value The item.
	 *
	 * @return false when full, and nothing changes: the caller decides what a full list means.
	 */
	bool Add(const T value)
	{
		if (count == N)
			return false;

		storage[count] = value;
		count++;
		return true;
	}

	/**
	 * Removes the first item equal to a value.
	 *
	 * @param value The item to remove.
	 *
	 * @return false when no item equals it.
	 */
	bool Remove(const T value)
	{
		size_t index = 0;
		if (!find(value, index))
			return false;

		return RemoveAt(index);
	}

	/**
	 * Removes the item at an index, shifting the items after it down.
	 *
	 * @param index The item's index.
	 *
	 * @return false when the list has no item at that index.
	 */
	bool RemoveAt(const size_t index)
	{
		RET_IF_COND(index, >=, count, false);

		if (index < N - 1)
		{
			const size_t num = count - index - 1;
			memmove(&storage[index], &storage[index + 1], num * sizeof(T));
		}

		count--;
		return true;
	}

	/**
	 * Whether an item equal to a value is in the list.
	 *
	 * @param value The item to look for.
	 *
	 * @return true when one is.
	 */
	bool Contains(const T value) const
	{
		size_t index = 0;
		return find(value, index);
	}

	/**
	 * The first item, which must exist.
	 *
	 * @return A copy of the first item.
	 */
	T First() const
	{
		DebugAssert(count > 0);
		return storage[0];
	}

	/**
	 * The item at an index.
	 *
	 * @param index The item's index, which must be less than Count.
	 *
	 * @return A copy of the item.
	 */
	T operator[](const size_t index) const
	{
		DebugAssert(index < count);
		return storage[index];
	}

	/**
	 * The items held.
	 *
	 * @return How many items the list holds, from 0 to N.
	 */
	size_t Count() const
	{
		return count;
	}

	/**
	 * The first item, for a range for.
	 *
	 * @return A pointer to the first item.
	 */
	const T *begin() const { return reinterpret_cast<const T*>(storage); }

	/**
	 * Past the last item, for a range for.
	 *
	 * @return A pointer just past the last item held.
	 */
	const T *end() const { return reinterpret_cast<const T*>(&storage[count]); }

	/**
	 * The first item, for a range for that may change the items.
	 *
	 * @return A pointer to the first item.
	 */
	T *begin() { return reinterpret_cast<T*>(storage); }

	/**
	 * Past the last item, for a range for that may change the items.
	 *
	 * @return A pointer just past the last item held.
	 */
	T *end() { return reinterpret_cast<T*>(&storage[count]); }

private:
	/**
	 * Finds the first item equal to a value.
	 *
	 * Only what was added is searched: a slot past the count is stale or empty, not a member.
	 *
	 * @param value The item to look for.
	 * @param[out] idx The item's index, or the count when none is found.
	 *
	 * @return true when an item equals value.
	 */
	bool find(const T value, size_t& idx) const
	{
		for (idx = 0; idx < count; idx++)
		{
			if (storage[idx] == value)
				return true;
		}
		return false;
	}

	/**
	 * The items held, from the front of storage.
	 */
	size_t count;

	/**
	 * The items, of which the first count are held.
	 */
	T storage[N];
};
