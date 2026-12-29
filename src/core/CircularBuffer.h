#pragma once

#include "core/Error.h"
#include <cstddef>
#include <array>

/**
 * A fixed ring of up to N entries, pushed at the tail and taken from the head.
 *
 * It has no constructor, so its count and indices start at zero only when it is zero- or value-initialized, as static
 * storage or `= {}` makes it.
 *
 * @tparam T The entry type, copied in by Push.
 * @tparam N The most entries it holds.
 */
template <typename T, size_t N>
class CircularBuffer
{
public:
	/**
	 * Adds an entry at the tail.
	 *
	 * @param push The entry.
	 *
	 * @return false when the buffer is full.
	 */
	bool Push(T push)
	{
		/*
		 * Step 1: Refuse when full.
		 */
		if (IsFull())
			return false;

		/*
		 * Step 2: Store the entry at the tail and move the tail on.
		 */
		entries[tail] = push;
		tail = (tail + 1) % entries.size();
		count++;
		return true;
	}

	/**
	 * Drops the entry at the head, which must exist, moving the head on past it.
	 */
	void Pop()
	{
		DebugAssert(!IsEmpty());
		head = (head + 1) % entries.size();
		count--;
	}

	/**
	 * The entry at the head, which must exist.
	 *
	 * @return The entry, which the caller may change in place.
	 */
	T& Peek()
	{
		DebugAssert(!IsEmpty());
		return entries[head];
	}

	/**
	 * The entries held.
	 *
	 * @return The count, from 0 to N.
	 */
	size_t Size() const
	{
		return count;
	}

	/**
	 * Whether the buffer holds N entries.
	 *
	 * @return true when a Push would be refused.
	 */
	bool IsFull() const
	{
		return count == entries.size();
	}

	/**
	 * Whether the buffer holds nothing.
	 *
	 * @return true when there is no entry to Peek or Pop.
	 */
	bool IsEmpty() const
	{
		return count == 0;
	}

private:
	/**
	 * The slots.
	 */
	std::array<T, N> entries;

	/**
	 * The entries held.
	 */
	size_t count;

	/**
	 * The slot of the oldest entry.
	 */
	size_t head;

	/**
	 * The slot the next Push fills.
	 */
	size_t tail;
};
