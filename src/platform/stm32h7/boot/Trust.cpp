#include "platform/stm32h7/boot/Trust.h"

/**
 * Hashes the modulus as the header stores it, big-endian; ValidateImage checks the signature against that modulus.
 */
Boot::Trust::key_hash_t Boot::Trust::SignerOf(const image_header_t& header)
{
	key_hash_t key;
	Sha256(header.modulus, sizeof(header.modulus), key.bytes);
	return key;
}

/**
 * A linear search, since a board takes at most three keys.
 */
bool Boot::Trust::Trusts(const trust_t& trust, const key_hash_t& key)
{
	for (uint32_t i = 0; i < trust.count; i++)
		if (trust.keys[i] == key)
			return true;
	return false;
}

/**
 * The test key never names a key nor is named, since either would hand the board to anyone holding the public test key.
 *
 * Committing at once is safe: the bootloader about to run is the signer's and rewrites every image the commit refuses.
 */
Boot::Trust::trust_action_t Boot::Trust::SlotStep(
	const trust_t& trust,
	const key_hash_t& test,
	const image_header_t* const slots[SLOT_COUNT],
	const uint32_t booted
)
{
	/*
	 * Step 1: Read the booted slot's signer and the key it names, and nothing for an unreadable slot.
	 */
	static constexpr key_hash_t None = {};
	if (booted >= SLOT_COUNT || slots[booted] == nullptr)
		return { trust_step_t::NONE, None };
	const image_header_t& header = *slots[booted];
	const key_hash_t signer = SignerOf(header);
	key_hash_t wants;
	memcpy(wants.bytes, header.next_key_hash, sizeof(wants.bytes));

	/*
	 * Step 2: Nothing when the header names no key, its signer is not taken, or the test key names or is named.
	 */
	if (wants == None || signer == test || wants == test || !Trusts(trust, signer))
		return { trust_step_t::NONE, None };

	/*
	 * Step 3: Naming its own signer commits it, unless it is the committed key already or the log has no room.
	 */
	if (wants == signer)
	{
		if (trust.committed && signer == trust.keys[0])
			return { trust_step_t::NONE, None };
		const bool open = trust.pending && trust.commit_open && signer == trust.next;
		if (!open && trust.free_pair >= TRUST_PAIRS)
			return { trust_step_t::NONE, None };
		return { trust_step_t::COMMIT, signer };
	}

	/*
	 * Step 4: Naming a new key makes it pending, from a settled signer, when all slots agree and the log has room.
	 */
	if (trust.pending && signer == trust.next)
		return { trust_step_t::NONE, None };
	if ((trust.committed && wants == trust.keys[0]) || (trust.pending && wants == trust.next))
		return { trust_step_t::NONE, None };
	for (uint32_t i = 0; i < SLOT_COUNT; i++)
	{
		const image_header_t* const slot = slots[i];
		if (slot == nullptr)
			return { trust_step_t::NONE, None };
		const bool same_signer = memcmp(slot->modulus, header.modulus, sizeof(header.modulus)) == 0;
		const bool same_next_key = memcmp(slot->next_key_hash, header.next_key_hash, sizeof(header.next_key_hash)) == 0;
		if (!same_signer || !same_next_key)
			return { trust_step_t::NONE, None };
	}
	if (trust.free_pair >= TRUST_PAIRS)
		return { trust_step_t::NONE, None };
	return { trust_step_t::PENDING, wants };
}

/**
 * A commit uses the pending pair's second word only when the pending key is the one committed and that word was still
 * erased when read; a torn or different second word sends the commit to a fresh pair.
 */
Boot::Trust::trust_words_t Boot::Trust::WordsFor(const trust_t& trust, const trust_action_t& action)
{
	if (action.step == trust_step_t::PENDING)
		return { 2 * trust.free_pair, 1 };
	if (action.step == trust_step_t::COMMIT && trust.pending && trust.commit_open && action.key == trust.next)
		return { 2 * trust.pending_pair + 1, 1 };
	if (action.step == trust_step_t::COMMIT)
		return { 2 * trust.free_pair, 2 };
	return { 0, 0 };
}
