#pragma once

#include "core/Time.h"
#include "core/Types.h"
#include "net/Net.h"
#include "core/Error.h"
#include <cstdint>
#include <cstddef>
#include <algorithm>

namespace Net
{
	struct Packet
	{
		constexpr Packet() : backing(), src(NO_ENDPOINT), dst(NO_ENDPOINT), proto(), taken(), received(), stamp_fd(), offset(), count()
		{

		}

		Packet(const buffer_t _backing) : backing(_backing), src(NO_ENDPOINT), dst(NO_ENDPOINT), proto(), taken(), received(), stamp_fd(), offset(), count(_backing.size())
		{

		}

		Packet(const buffer_t _backing, const size_t _count) : backing(_backing), src(NO_ENDPOINT), dst(NO_ENDPOINT), proto(), taken(), received(), stamp_fd(), offset(), count(_count)
		{

		}

		uint8_t* Buffer()
		{
			return backing.data() + offset;
		}

		const uint8_t* Buffer() const
		{
			return backing.data() + offset;
		}

		size_t Headroom() const
		{
			return offset;
		}

		size_t Length() const
		{
			return count;
		}

		void Trim(const size_t size)
		{
			count = size;
		}

		void Mask(const size_t size)
		{
			DebugAssert(count >= size);
			const size_t clamped = std::clamp<size_t>(size, 0, count);
			offset += clamped;
			count -= clamped;
		}

		void Unmask(const size_t size)
		{
			DebugAssert(offset >= size);
			const size_t clamped = std::clamp<size_t>(size, 0, offset);
			offset -= clamped;
			count += clamped;
		}

		buffer_t backing;

		endpoint_t src;

		endpoint_t dst;

		proto_t proto;

		bool taken;

		/**
		 * When it came in off the wire, by the driver's clock, or zero when the driver has no stamp for it.
		 */
		nano_t received;

		/**
		 * The socket to post the time it left to, or zero for none.
		 */
		int stamp_fd;

	private:
		size_t offset;

		size_t count;
	};
}
