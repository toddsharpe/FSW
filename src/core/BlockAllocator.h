#pragma once

#include "core/Error.h"
#include <cstddef>
#include <cstdint>
#include <span>

/**
 * The block size a BlockAllocator takes unless given one, in bytes.
 */
static constexpr size_t DEFAULT_BLOCK_SIZE = 256;

/**
 * A pool of N bytes handed out first fit, each allocation a run of whole blocks.
 *
 * An allocation takes the lowest run of free blocks that holds it; bytes past the last whole block are never used.
 *
 * @tparam N The pool's size in bytes, at least one block.
 * @tparam block_size A block's size in bytes, not zero.
 */
template <size_t N, size_t block_size = DEFAULT_BLOCK_SIZE>
class BlockAllocator
{
	static_assert(block_size != 0, "A block of no bytes holds nothing");
	static_assert(N >= block_size, "The storage must hold at least one block");

public:
	/**
	 * The whole blocks in the pool.
	 */
	static constexpr size_t BLOCK_COUNT = N / block_size;

	/**
	 * A pool over storage given now.
	 *
	 * @param storage The pool's N bytes.
	 */
	constexpr BlockAllocator(uint8_t (&storage)[N]) :
		storage(storage),
		used()
	{

	}

	/**
	 * A pool with no storage until Init.
	 *
	 * For memory that exists only once the program runs, such as a region mapped from a device.
	 */
	constexpr BlockAllocator() :
		storage(),
		used()
	{

	}

	/**
	 * Gives the pool its N bytes, once.
	 *
	 * Until then every call is a fault, but for Free of an empty span.
	 *
	 * @param storage The pool's bytes, exactly N; the pool must not have storage already.
	 */
	void Init(const std::span<uint8_t> storage)
	{
		DebugAssert(this->storage == nullptr);
		DebugAssert(storage.size() == N);
		this->storage = storage.data();
	}

	BlockAllocator(const BlockAllocator&) = delete;
	BlockAllocator& operator=(const BlockAllocator&) = delete;

	/**
	 * Takes the lowest run of free blocks that holds size bytes.
	 *
	 * @param size The bytes wanted.
	 *
	 * @return The first size bytes of the run; empty when size is zero, more than the pool, or no free run holds it.
	 */
	std::span<uint8_t> Alloc(const size_t size)
	{
		/*
		 * Step 1: Count the blocks size takes, refusing none or more than the pool holds.
		 */
		DebugAssert(storage != nullptr);
		const size_t blocks = blocks_for(size);
		if (blocks == 0 || blocks > BLOCK_COUNT)
			return {};

		/*
		 * Step 2: Find the lowest free run that long, refusing when there is none.
		 */
		const size_t first = find(blocks);
		if (first == BLOCK_COUNT)
			return {};

		/*
		 * Step 3: Mark the run used and hand out its first size bytes.
		 */
		for (size_t k = first; k < first + blocks; k++)
			used[k] = true;

		return std::span<uint8_t>(&storage[first * block_size], size);
	}

	/**
	 * Returns an allocation's blocks to the pool.
	 *
	 * An empty span is ignored. Anything else must be what Alloc handed out and still held: a span that does not start
	 * on a block of the pool, runs past it, or covers a free block is a fault.
	 *
	 * @param allocation The span Alloc returned.
	 */
	void Free(const std::span<uint8_t> allocation)
	{
		/*
		 * Step 1: Ignore an empty span, which Alloc hands out on a refusal.
		 */
		if (allocation.empty())
			return;

		/*
		 * Step 2: Find the allocation's blocks, which must start on a block boundary and lie inside the pool.
		 */
		DebugAssert(storage != nullptr);
		DebugAssert(allocation.data() >= storage);
		const size_t offset = static_cast<size_t>(allocation.data() - storage);
		DebugAssert(offset % block_size == 0);

		const size_t first = offset / block_size;
		const size_t blocks = blocks_for(allocation.size());
		DebugAssert((first + blocks) <= BLOCK_COUNT);

		/*
		 * Step 3: Mark each block free, each of which must have been in use.
		 */
		for (size_t i = first; i < (first + blocks); i++)
		{
			DebugAssert(used[i]);
			used[i] = false;
		}
	}

private:
	/**
	 * The lowest run of free blocks of a length.
	 *
	 * @param blocks The run's length in blocks.
	 *
	 * @return The run's first block, or BLOCK_COUNT when there is none.
	 */
	size_t find(const size_t blocks) const
	{
		size_t run = 0;
		for (size_t i = 0; i < BLOCK_COUNT; i++)
		{
			if (used[i])
			{
				run = 0;
				continue;
			}

			run++;
			if (run == blocks)
				return (i + 1) - blocks;
		}

		return BLOCK_COUNT;
	}

	/**
	 * The blocks a size takes, rounded up.
	 *
	 * @param size The bytes.
	 *
	 * @return The whole blocks that hold size bytes.
	 */
	static constexpr size_t blocks_for(const size_t size)
	{
		return (size + block_size - 1) / block_size;
	}

	/**
	 * The pool's bytes, nullptr until given.
	 */
	uint8_t* storage;

	/**
	 * Which blocks an allocation holds.
	 */
	bool used[BLOCK_COUNT];
};
