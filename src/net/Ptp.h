#pragma once

#include "net/Net.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"
#include "core/Time.h"
#include <cstdint>
#include <cstring>

namespace Net
{
	/**
	 * The PTP messages PtpClient reads and the one it sends, over UDP and IPv4 (IEEE 1588-2019, version 2).
	 */
	namespace Ptp
	{
		static constexpr ipv4_addr_t GROUP = ipv4_addr_t(224, 0, 1, 129);

		/**
		 * Where the messages that are stamped go: Sync and Delay_Req.
		 */
		static constexpr uint16_t EVENT_PORT = 319;

		/**
		 * Where the rest go: Announce, Follow_Up and Delay_Resp.
		 */
		static constexpr uint16_t GENERAL_PORT = 320;

		static constexpr uint8_t VERSION = 2;

		/**
		 * The default domain, the one this client listens to.
		 */
		static constexpr uint8_t DEFAULT_DOMAIN = 0;

		enum class msg_t : uint8_t
		{
			SYNC = 0x0,

			DELAY_REQ = 0x1,

			FOLLOW_UP = 0x8,

			DELAY_RESP = 0x9,

			ANNOUNCE = 0xB
		};

		static constexpr size_t HEADER_SIZE = 34;

		/**
		 * 48 bits of seconds, then 32 of nanoseconds.
		 */
		static constexpr size_t TIMESTAMP_SIZE = 10;

		/**
		 * A Sync's, a Delay_Req's and a Follow_Up's length: the header and a timestamp.
		 */
		static constexpr size_t SYNC_SIZE = HEADER_SIZE + TIMESTAMP_SIZE;

		/**
		 * The header, a timestamp, and the port whose Delay_Req it answers.
		 */
		static constexpr size_t DELAY_RESP_SIZE = HEADER_SIZE + TIMESTAMP_SIZE + 10;

		static constexpr size_t ANNOUNCE_SIZE = 64;

		/**
		 * Room for the longest message above and what a master may add after it.
		 */
		static constexpr size_t RX_SIZE = 128;

		/**
		 * The Sync's time comes in a Follow_Up.
		 */
		static constexpr uint16_t FLAG_TWO_STEP = 0x0200;

		/**
		 * The master's time is TAI, ahead of UTC by the offset in its Announce. Without it a master's time is taken for UTC, as ptp4l's is with software stamps.
		 */
		static constexpr uint16_t FLAG_PTP_TIMESCALE = 0x0008;

		struct port_identity_t
		{
			uint8_t clock[8];

			uint16_t port;

			bool operator==(const port_identity_t& other) const
			{
				return memcmp(clock, other.clock, sizeof(clock)) == 0 && port == other.port;
			}
		};

		struct header_t
		{
			msg_t type;

			uint8_t version;

			uint16_t length;

			uint8_t domain;

			uint16_t flags;

			/**
			 * In whole nanoseconds.
			 */
			nano_t correction;

			port_identity_t source;

			uint16_t sequence;
		};

		constexpr size_t MessageSize(const msg_t type)
		{
			switch (type)
			{
				case msg_t::SYNC:
				case msg_t::DELAY_REQ:
				case msg_t::FOLLOW_UP:
					return SYNC_SIZE;

				case msg_t::DELAY_RESP:
					return DELAY_RESP_SIZE;

				case msg_t::ANNOUNCE:
					return ANNOUNCE_SIZE;

				default:
					return HEADER_SIZE;
			}
		}

		inline nano_t ReadTimestamp(Deserializer& deser)
		{
			const uint64_t high = deser.ReadU16();
			const uint64_t low = deser.ReadU32();
			const uint32_t nanoseconds = deser.ReadU32();
			return static_cast<nano_t>((high << 32 | low) * SECOND + nanoseconds);
		}

		inline void ReadIdentity(Deserializer& deser, port_identity_t& identity)
		{
			deser.ReadBytes(identity.clock);
			identity.port = deser.ReadU16();
		}

		/**
		 * Reads the header and leaves the deserializer at the body. False for another version, or a message shorter than its type's.
		 */
		inline bool ReadHeader(Deserializer& deser, header_t& hdr)
		{
			const size_t received = deser.Remaining();
			if (received < HEADER_SIZE)
				return false;

			hdr.type = static_cast<msg_t>(deser.ReadU8() & 0x0F);
			hdr.version = deser.ReadU8() & 0x0F;
			hdr.length = deser.ReadU16();
			hdr.domain = deser.ReadU8();
			deser.Skip(1);
			hdr.flags = deser.ReadU16();
			hdr.correction = deser.ReadI64() >> 16;
			deser.Skip(4);
			ReadIdentity(deser, hdr.source);
			hdr.sequence = deser.ReadU16();
			deser.Skip(2);

			return hdr.version == VERSION && hdr.length <= received && hdr.length >= MessageSize(hdr.type);
		}

		/**
		 * Writes a Delay_Req. Its timestamp stays zero, since the sender keeps its own time of sending.
		 */
		inline void WriteDelayReq(uint8_t (&packet)[SYNC_SIZE], const port_identity_t& source, const uint16_t sequence)
		{
			memset(packet, 0, sizeof(packet));
			Serializer ser(packet);
			ser.Write(static_cast<uint8_t>(msg_t::DELAY_REQ));
			ser.Write(VERSION);
			ser.Write(static_cast<uint16_t>(SYNC_SIZE));
			ser.Write(DEFAULT_DOMAIN);
			ser.Skip(15);
			ser.WriteBytes(source.clock);
			ser.Write(source.port);
			ser.Write(sequence);

			// The control field a Delay_Req has, and the interval of a message with none.
			ser.Write(static_cast<uint8_t>(0x01));
			ser.Write(static_cast<uint8_t>(0x7F));
		}
	}
}
