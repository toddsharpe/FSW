#pragma once

#include "net/Net.h"
#include "net/NetIf.h"
#include "net/Ptp.h"
#include "net/PtpServo.h"
#include "net/SocketLayer.h"
#include "core/Deserializer.h"
#include "core/Error.h"
#include "core/Time.h"
#include <cstddef>
#include <cstdint>

namespace Net
{
	/**
	 * Holds the driver's clock, the one it stamps frames with, on a PTP master's UTC, a step each cycle.
	 *
	 * Protocol: IEEE 1588-2019 over UDP and IPv4, the end-to-end delay mechanism, one- or two-step.
	 *
	 * An exchange is four times: the master's Sync leaves at t1 and comes in at t2, and this end's Delay_Req leaves at t3 and reaches the master at t4. This end's two are the driver's stamps of the frames on the wire. The path is taken to be as long one way as the other. The offset they give goes to a PtpServo, and what that says is done to the clock.
	 *
	 * It follows the first master it hears until that one goes quiet, and does not weigh one master against another.
	 *
	 * @tparam T_socket The socket calls, as socket_layer_t has them.
	 */
	template <typename T_socket = socket_layer_t>
	class PtpClient
	{
	public:
		PtpClient() :
			net_if(),
			servo(),
			event(Socket::CLOSED_FD),
			general(Socket::CLOSED_FD),
			self(),
			master(),
			has_master(),
			state(),
			state_entry_time(),
			retries(),
			sequence(),
			sync_sequence(),
			sync_correction(),
			sync_pending(),
			synced(),
			stepped(),
			left(),
			answered(),
			t1(),
			t2(),
			t3(),
			t4(),
			utc_offset(),
			offset(),
			path_delay(),
			measured()
		{

		}

		/**
		 * Opens the two ports' sockets and joins PTP's group. The interface has its link address by then, which this clock's identity is made of.
		 */
		bool Init(NetIf& net_if);

		/**
		 * Runs the exchange a step: the state's transition, then its work. The time is the board's, which this does not adjust.
		 */
		void Dispatch(const nano_t time);

		/**
		 * Whether Offset and PathDelay hold: an exchange with the master followed has completed, and it still answers.
		 */
		bool Measured() const
		{
			return measured;
		}

		/**
		 * The driver's clock less the master's UTC as the last exchange found it, before it was adjusted for that.
		 */
		nano_t Offset() const
		{
			return offset;
		}

		/**
		 * How long a frame takes to or from the master, by the last exchange.
		 */
		nano_t PathDelay() const
		{
			return path_delay;
		}

	private:
		/**
		 * How long the master may go without a Sync before it is let go.
		 */
		static constexpr nano_t MASTER_TIMEOUT = 5 * SECOND;

		/**
		 * How long a Delay_Req waits for its answer.
		 */
		static constexpr nano_t RESPONSE_TIMEOUT = 1 * SECOND;

		/**
		 * Delay_Reqs with no answer, past which a timeout lets the master go.
		 */
		static constexpr uint32_t MAX_RETRIES = 5;

		enum class state_t
		{
			/**
			 * Init has not opened the sockets.
			 */
			IDLE,

			/**
			 * Waits for a master to announce itself.
			 */
			MASTER_WAIT,

			/**
			 * Waits for a Sync, and its Follow_Up when it is two-step: t1 and t2.
			 */
			SYNC_WAIT,

			/**
			 * Sends the Delay_Req.
			 */
			REQUEST,

			/**
			 * Waits for the driver's stamp of the Delay_Req and the master's answer to it: t3 and t4.
			 */
			RESPONSE_WAIT,

			/**
			 * Works out the offset and the path from the four times, and adjusts the clock.
			 */
			MEASURE
		};

		state_t get_next_state(const nano_t time) const;

		void dispatch_state();

		void dispatch_master_wait();

		void dispatch_request();

		void dispatch_response_wait();

		void dispatch_measure();

		/**
		 * Takes every message that has come. The event port's go first, so a Sync is there before its Follow_Up.
		 */
		void receive();

		void take(const uint8_t* const buffer, const size_t length, const nano_t received);

		void take_announce(const Ptp::header_t& hdr, Deserializer& deser);

		void take_sync(const Ptp::header_t& hdr, Deserializer& deser, const nano_t received);

		void take_follow_up(const Ptp::header_t& hdr, Deserializer& deser);

		void take_delay_resp(const Ptp::header_t& hdr, Deserializer& deser);

		NetIf* net_if;

		PtpServo servo;

		int event;

		int general;

		Ptp::port_identity_t self;

		Ptp::port_identity_t master;

		bool has_master;

		state_t state;

		nano_t state_entry_time;

		/**
		 * Delay_Reqs sent since the last answer.
		 */
		uint32_t retries;

		/**
		 * The last Delay_Req's.
		 */
		uint16_t sequence;

		/**
		 * The two-step Sync's that waits for its Follow_Up.
		 */
		uint16_t sync_sequence;

		nano_t sync_correction;

		bool sync_pending;

		/**
		 * t1 and t2 are one Sync's.
		 */
		bool synced;

		/**
		 * The clock was stepped, so a Sync that was waiting then has a stamp from before it.
		 */
		bool stepped;

		/**
		 * The Delay_Req has gone, at t3.
		 */
		bool left;

		/**
		 * The Delay_Req was answered, with t4.
		 */
		bool answered;

		nano_t t1;

		nano_t t2;

		nano_t t3;

		nano_t t4;

		/**
		 * How far the master's time is ahead of UTC.
		 */
		nano_t utc_offset;

		nano_t offset;

		nano_t path_delay;

		bool measured;
	};

	template <typename T_socket>
	bool PtpClient<T_socket>::Init(NetIf& net_if)
	{
		this->net_if = &net_if;

		// A clock's identity is its MAC with FF-FE in the middle.
		const uint8_t (&mac)[6] = net_if.ethernet.addr.bytes;
		self = { { mac[5], mac[4], mac[3], 0xFF, 0xFE, mac[2], mac[1], mac[0] }, 1 };

		event = T_socket::Create(net_if, proto_t::UDP);
		RET_IF_EQ(event, Socket::CLOSED_FD, false);
		RET_IF_NOT(T_socket::Bind(event, endpoint_t{ Net::EMPTY, Ptp::EVENT_PORT }), false);

		general = T_socket::Create(net_if, proto_t::UDP);
		RET_IF_EQ(general, Socket::CLOSED_FD, false);
		RET_IF_NOT(T_socket::Bind(general, endpoint_t{ Net::EMPTY, Ptp::GENERAL_PORT }), false);

		RET_IF_NOT(T_socket::Join(net_if, Ptp::GROUP), false);
		return true;
	}

	template <typename T_socket>
	void PtpClient<T_socket>::Dispatch(const nano_t time)
	{
		const state_t next_state = get_next_state(time);
		if (next_state != state)
		{
			state_entry_time = time;
			state = next_state;
		}

		dispatch_state();
	}

	template <typename T_socket>
	typename PtpClient<T_socket>::state_t PtpClient<T_socket>::get_next_state(const nano_t time) const
	{
		const nano_t elapsed = time - state_entry_time;

		switch (state)
		{
			case state_t::IDLE:
				return general != Socket::CLOSED_FD ? state_t::MASTER_WAIT : state_t::IDLE;

			case state_t::MASTER_WAIT:
				return has_master ? state_t::SYNC_WAIT : state_t::MASTER_WAIT;

			case state_t::SYNC_WAIT:
				if (synced)
					return state_t::REQUEST;
				return elapsed >= MASTER_TIMEOUT ? state_t::MASTER_WAIT : state_t::SYNC_WAIT;

			case state_t::REQUEST:
				return state_t::RESPONSE_WAIT;

			case state_t::RESPONSE_WAIT:
				if (left && answered)
					return state_t::MEASURE;
				if (elapsed < RESPONSE_TIMEOUT)
					return state_t::RESPONSE_WAIT;
				return retries > MAX_RETRIES ? state_t::MASTER_WAIT : state_t::SYNC_WAIT;

			case state_t::MEASURE:
				return state_t::SYNC_WAIT;

			default:
				DebugAssert(false);
				return state;
		}
	}

	template <typename T_socket>
	void PtpClient<T_socket>::dispatch_state()
	{
		switch (state)
		{
			case state_t::IDLE:
				break;

			case state_t::MASTER_WAIT:
				dispatch_master_wait();
				break;

			case state_t::SYNC_WAIT:
				receive();
				stepped = false;
				break;

			case state_t::REQUEST:
				dispatch_request();
				break;

			case state_t::RESPONSE_WAIT:
				dispatch_response_wait();
				break;

			case state_t::MEASURE:
				dispatch_measure();
				break;

			default:
				DebugAssert(false);
				break;
		}
	}

	template <typename T_socket>
	void PtpClient<T_socket>::dispatch_master_wait()
	{
		if (measured)
			net_if->driver.AdjustTime(0, servo.Hold());

		has_master = false;
		measured = false;
		sync_pending = false;
		retries = 0;

		receive();
	}

	template <typename T_socket>
	void PtpClient<T_socket>::dispatch_request()
	{
		sync_pending = false;
		synced = false;
		left = false;
		answered = false;
		sequence++;
		retries++;

		// The stamp of an earlier one that was given up on is not this one's.
		while (T_socket::TakeTxStamp(event, t3)) {}

		uint8_t packet[Ptp::SYNC_SIZE];
		Ptp::WriteDelayReq(packet, self, sequence);
		T_socket::SendTo(event, packet, sizeof(packet), endpoint_t{ Ptp::GROUP, Ptp::EVENT_PORT }, true);
	}

	template <typename T_socket>
	void PtpClient<T_socket>::dispatch_response_wait()
	{
		if (T_socket::TakeTxStamp(event, t3))
			left = true;

		receive();
	}

	template <typename T_socket>
	void PtpClient<T_socket>::dispatch_measure()
	{
		const nano_t there = t2 - t1;
		const nano_t back = t4 - t3;
		offset = (there - back) / 2 + utc_offset;
		path_delay = (there + back) / 2;
		measured = true;
		retries = 0;

		const adjustment_t adjustment = servo.Adjust(offset, t2);
		net_if->driver.AdjustTime(adjustment.step, adjustment.rate);
		stepped = adjustment.step != 0;
	}

	template <typename T_socket>
	void PtpClient<T_socket>::receive()
	{
		uint8_t buffer[Ptp::RX_SIZE];
		size_t length = 0;
		nano_t received = 0;
		for (const int fd : { event, general })
		{
			while (T_socket::Recv(fd, buffer, sizeof(buffer), length, nullptr, &received))
				take(buffer, length, received);
		}
	}

	template <typename T_socket>
	void PtpClient<T_socket>::take(const uint8_t* const buffer, const size_t length, const nano_t received)
	{
		Deserializer deser(buffer, length);
		Ptp::header_t hdr = {};
		if (!Ptp::ReadHeader(deser, hdr) || hdr.domain != Ptp::DEFAULT_DOMAIN)
			return;

		if (!has_master && hdr.type == Ptp::msg_t::ANNOUNCE)
		{
			master = hdr.source;
			has_master = true;
		}

		if (!has_master || !(hdr.source == master))
			return;

		switch (hdr.type)
		{
			case Ptp::msg_t::ANNOUNCE:
				take_announce(hdr, deser);
				break;

			case Ptp::msg_t::SYNC:
				take_sync(hdr, deser, received);
				break;

			case Ptp::msg_t::FOLLOW_UP:
				take_follow_up(hdr, deser);
				break;

			case Ptp::msg_t::DELAY_RESP:
				take_delay_resp(hdr, deser);
				break;

			default:
				break;
		}
	}

	template <typename T_socket>
	void PtpClient<T_socket>::take_announce(const Ptp::header_t& hdr, Deserializer& deser)
	{
		deser.Skip(Ptp::TIMESTAMP_SIZE);
		const int16_t seconds = deser.ReadI16();
		utc_offset = hdr.flags & Ptp::FLAG_PTP_TIMESCALE ? seconds * SECOND : 0;
	}

	template <typename T_socket>
	void PtpClient<T_socket>::take_sync(const Ptp::header_t& hdr, Deserializer& deser, const nano_t received)
	{
		// An exchange under way keeps the Sync it began with, and one with no stamp of its arrival by the clock as it is now measures nothing.
		if (state != state_t::SYNC_WAIT || received == 0 || stepped)
			return;

		t1 = Ptp::ReadTimestamp(deser) + hdr.correction;
		t2 = received;
		sync_sequence = hdr.sequence;
		sync_correction = hdr.correction;
		sync_pending = hdr.flags & Ptp::FLAG_TWO_STEP;
		synced = !sync_pending;
	}

	template <typename T_socket>
	void PtpClient<T_socket>::take_follow_up(const Ptp::header_t& hdr, Deserializer& deser)
	{
		if (!sync_pending || hdr.sequence != sync_sequence)
			return;

		t1 = Ptp::ReadTimestamp(deser) + sync_correction + hdr.correction;
		sync_pending = false;
		synced = true;
	}

	template <typename T_socket>
	void PtpClient<T_socket>::take_delay_resp(const Ptp::header_t& hdr, Deserializer& deser)
	{
		const nano_t arrived = Ptp::ReadTimestamp(deser);
		Ptp::port_identity_t requester = {};
		Ptp::ReadIdentity(deser, requester);
		if (state != state_t::RESPONSE_WAIT || hdr.sequence != sequence || !(requester == self))
			return;

		t4 = arrived - hdr.correction;
		answered = true;
	}
}
