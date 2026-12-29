#pragma once

#include "platform/stm32h7/boot/Crypto.h"
#include "platform/stm32h7/boot/Image.h"
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>

/**
 * Which keys a board takes, and how a bootloader's header moves that.
 *
 * The log is the last kilobyte of flash sector 0, at TRUST_BASE: TRUST_PAIRS pairs of 32-byte flash words, each word
 * one key hash.
 * The first word of a pair names a key, making it pending beside the keys taken.
 * The second word, holding the same hash, commits that key as the only one taken.
 * Each word is written once and never rewritten.
 */
namespace Boot::Trust
{
	/**
	 * A key, named by the SHA-256 of its 512-byte public modulus.
	 *
	 * One hash fills one flash word, so the log writes a key in a single program operation.
	 */
	struct key_hash_t
	{
		/**
		 * The SHA-256 digest, in the order Sha256 produces it.
		 */
		uint8_t bytes[DIGEST_SIZE];

		/**
		 * Whether two hashes name the same key.
		 *
		 * @param other The hash to compare with.
		 *
		 * @return true when every byte matches.
		 */
		bool operator==(const key_hash_t& other) const
		{
			return memcmp(bytes, other.bytes, sizeof(bytes)) == 0;
		}
	};
	static_assert(sizeof(key_hash_t) == TRUST_WORD_SIZE, "a key hash is one flash word");

	/**
	 * The hash of the key that signed an image.
	 *
	 * This names the signer the header claims; it does not check the signature.
	 *
	 * @param header A stored image's header.
	 *
	 * @return The SHA-256 of the header's modulus.
	 */
	key_hash_t SignerOf(const image_header_t& header);

	/**
	 * The keys a board takes, and where the log stands for its next write.
	 */
	struct trust_t
	{
		/**
		 * The keys taken: the built-in test and prod, or the one committed key, followed by the pending key if any.
		 */
		key_hash_t keys[3];

		/**
		 * How many entries of keys are in use, from 1 to 3.
		 */
		uint32_t count;

		/**
		 * A pair in the log commits a key, which replaces the built-in two.
		 */
		bool committed;

		/**
		 * A key is pending beside the keys taken.
		 */
		bool pending;

		/**
		 * The pending key, meaningful only when pending is set.
		 */
		key_hash_t next;

		/**
		 * The pair whose first word holds the pending key.
		 */
		uint32_t pending_pair;

		/**
		 * The pending pair's second word is still erased, so a commit can go there.
		 */
		bool commit_open;

		/**
		 * The first pair never written, or TRUST_PAIRS once the log is full.
		 */
		uint32_t free_pair;
	};

	/**
	 * Whether a board takes a key.
	 *
	 * @param trust The log as read.
	 * @param key The key to look for.
	 *
	 * @return true when key is one of trust's keys.
	 */
	bool Trusts(const trust_t& trust, const key_hash_t& key);

	/**
	 * The state of one log word as read.
	 */
	enum class trust_word_t
	{
		/**
		 * All 0xFF: never written.
		 */
		ERASED,

		/**
		 * Holds a key hash.
		 */
		WRITTEN,

		/**
		 * Unreadable: a reset during the write left a double ECC error.
		 */
		TORN
	};

	/**
	 * Reads one word of the log.
	 *
	 * A torn word reads as torn rather than faulting, so a reset partway through a write cannot strand the board
	 *.
	 *
	 * @tparam T_flash Reads flash: `static bool Scan(uintptr_t address, size_t length, F read)` hands the bytes to read
	 *   and returns false on an ECC error, as Stm32::Flash does.
	 * @param index The word's index in the log, from 0 to 2 * TRUST_PAIRS - 1.
	 * @param[out] value The word's bytes; meaningless when the word is torn.
	 *
	 * @return Whether the word is erased, written or torn.
	 */
	template <typename T_flash>
	trust_word_t ReadWord(const uint32_t index, key_hash_t& value)
	{
		/*
		 * Step 1: Read the word, torn when the scan hits an ECC error.
		 */
		const uintptr_t address = TRUST_BASE + index * TRUST_WORD_SIZE;
		if (!T_flash::Scan(
			address,
			TRUST_WORD_SIZE,
			[&](const uint8_t* const bytes) { memcpy(value.bytes, bytes, sizeof(value.bytes)); }
		))
			return trust_word_t::TORN;

		/*
		 * Step 2: Erased when every byte is 0xFF, else written.
		 */
		for (const uint8_t b : value.bytes)
			if (b != 0xFF)
				return trust_word_t::WRITTEN;
		return trust_word_t::ERASED;
	}

	/**
	 * Reads the trust log into the keys a board takes.
	 *
	 * The pairs are read in order, up to the first whose first word is erased, and each counts over the ones before it:
	 * - Both words written with the same hash commit that key and end any pending key.
	 * - A first word alone makes its key pending, with its commit word open.
	 * - A first word whose second is torn or holds a different hash makes its key pending, and a commit then takes a
	 *   fresh pair.
	 * - A torn first word names nothing, and its pair is skipped.
	 *
	 * @tparam T_flash Reads flash, as for ReadWord.
	 * @param test The built-in test key, taken while nothing is committed.
	 * @param prod The built-in prod key, taken while nothing is committed.
	 *
	 * @return The keys taken and where the log stands.
	 */
	template <typename T_flash>
	trust_t Read(const key_hash_t& test, const key_hash_t& prod)
	{
		/*
		 * Step 1: Walk the pairs up to the first erased one, each counting over the ones before it.
		 */
		trust_t trust = {};
		trust.free_pair = TRUST_PAIRS;
		key_hash_t current = {};
		for (uint32_t pair = 0; pair < TRUST_PAIRS; pair++)
		{
			key_hash_t first;
			const trust_word_t named = ReadWord<T_flash>(2 * pair, first);
			if (named == trust_word_t::ERASED)
			{
				trust.free_pair = pair;
				break;
			}
			if (named == trust_word_t::TORN)
				continue;

			key_hash_t second;
			const trust_word_t commit = ReadWord<T_flash>(2 * pair + 1, second);
			if (commit == trust_word_t::WRITTEN && first == second)
			{
				trust.committed = true;
				current = first;
				trust.pending = false;
				continue;
			}

			trust.pending = true;
			trust.next = first;
			trust.pending_pair = pair;
			trust.commit_open = commit == trust_word_t::ERASED;
		}

		/*
		 * Step 2: The keys taken: the committed key or the built-in two, then the pending key.
		 */
		if (trust.committed)
			trust.keys[trust.count++] = current;
		else
		{
			trust.keys[trust.count++] = test;
			trust.keys[trust.count++] = prod;
		}
		if (trust.pending)
			trust.keys[trust.count++] = trust.next;
		return trust;
	}

	/**
	 * What booting a slot writes to the log.
	 */
	enum class trust_step_t
	{
		/**
		 * Nothing.
		 */
		NONE,

		/**
		 * Makes a key pending: one word.
		 */
		PENDING,

		/**
		 * Commits a key: one word, or a fresh pair.
		 */
		COMMIT
	};

	/**
	 * A step and the key it writes.
	 */
	struct trust_action_t
	{
		/**
		 * What the step does.
		 */
		trust_step_t step;

		/**
		 * The key every word of the step holds; all zero when the step is NONE.
		 */
		key_hash_t key;
	};

	/**
	 * Decides what booting a slot writes to the trust log.
	 *
	 * A bootloader's header can name a key in next_key_hash.
	 * Naming its own signer commits the signer.
	 * Naming another key makes that key pending, but only when all three slots hold the same signer naming the same
	 * key, so a reset partway through an update cannot swing the pending key back and forth.
	 *
	 * The booted slot must already be valid under trust.
	 *
	 * @param trust The log as read.
	 * @param test The built-in test key, which never names a key and is never named.
	 * @param slots The three slots' headers, nullptr for one unreadable.
	 * @param booted The slot being booted.
	 *
	 * @return The step to write, with step NONE when nothing is written.
	 */
	trust_action_t SlotStep(
		const trust_t& trust,
		const key_hash_t& test,
		const image_header_t* const slots[SLOT_COUNT],
		const uint32_t booted
	);

	/**
	 * A run of log words an action writes, each holding the action's key.
	 */
	struct trust_words_t
	{
		/**
		 * The index of the first word.
		 */
		uint32_t first;

		/**
		 * How many words to write: 0, 1 or 2.
		 */
		uint32_t count;
	};

	/**
	 * Where in the log an action writes.
	 *
	 * A pending key goes in the first word of the first free pair.
	 * A commit of the pending key goes in its pair's open second word; any other commit takes a fresh pair, both words.
	 *
	 * @param trust The log as read.
	 * @param action The step from SlotStep.
	 *
	 * @return The words to write, none for step NONE.
	 */
	trust_words_t WordsFor(const trust_t& trust, const trust_action_t& action);

	/**
	 * Writes what booting a slot asks of the trust log, then reads the log back.
	 *
	 * The three slots' headers are read through T_flash and SlotStep decides the action.
	 * Its words are written through T_log, each only over an erased word, stopping at the first that does not take.
	 * The outcome goes to the console as a "Bootrom: trust" line.
	 *
	 * @tparam T_flash Reads flash, as for ReadWord.
	 * @tparam T_log Programs the log: `static bool Write(uint32_t index, const key_hash_t& key)` writes one word and
	 *   returns whether it took.
	 * @param[in,out] trust The log as read before the boot; on return, the log as read after the write.
	 * @param slot The slot being booted, already valid under trust.
	 * @param test The built-in test key.
	 * @param prod The built-in prod key.
	 */
	template <typename T_flash, typename T_log>
	void WriteSlot(trust_t& trust, const uint32_t slot, const key_hash_t& test, const key_hash_t& prod)
	{
		/*
		 * Step 1: Read the three slots' headers, nullptr for one unreadable.
		 */
		image_header_t headers[SLOT_COUNT];
		const image_header_t* slots[SLOT_COUNT];
		for (uint32_t i = 0; i < SLOT_COUNT; i++)
			slots[i] = T_flash::Scan(
				Slot(i),
				sizeof(headers[i]),
				[&](const uint8_t* const bytes) { memcpy(&headers[i], bytes, sizeof(headers[i])); }
			) ? &headers[i] : nullptr;

		/*
		 * Step 2: Decide the step, and stop when there is none.
		 */
		const trust_action_t action = SlotStep(trust, test, slots, slot);
		if (action.step == trust_step_t::NONE)
			return;

		/*
		 * Step 3: Write the step's words, each only over an erased word, stopping at the first that does not take.
		 */
		const trust_words_t words = WordsFor(trust, action);
		bool written = true;
		for (uint32_t w = 0; written && w < words.count; w++)
		{
			key_hash_t word;
			written = ReadWord<T_flash>(words.first + w, word) == trust_word_t::ERASED &&
				T_log::Write(words.first + w, action.key);
		}

		/*
		 * Step 4: Read the log back, and report on the console.
		 */
		trust = Read<T_flash>(test, prod);
		printf(
			"Bootrom: trust %s %02x%02x%02x%02x%s\n",
			action.step == trust_step_t::PENDING ? "pending" : "committed",
			action.key.bytes[0],
			action.key.bytes[1],
			action.key.bytes[2],
			action.key.bytes[3],
			written ? "" : ", not written"
		);
	}

	/**
	 * The log's state in one word, as nv_store carries it to the bootloader's telemetry.
	 *
	 * @param trust The log as read.
	 *
	 * @return 0 for the built-in keys, 2 for one committed key, plus 1 when a key is pending beside either.
	 */
	inline uint32_t StateOf(const trust_t& trust)
	{
		return (trust.committed ? 2u : 0u) + (trust.pending ? 1u : 0u);
	}
}
