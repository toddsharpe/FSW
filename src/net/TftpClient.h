#pragma once

#include "net/Net.h"
#include "net/Tftp.h"
#include "net/Socket.h"
#include "core/Time.h"
#include <cstddef>
#include <cstdint>

namespace Net
{
	/**
	 * Fetches a file from a TFTP server over UDP, a step each cycle.
	 *
	 * Protocol: RFC 1350, TFTP Revision 2.
	 *
	 * The file is whatever the write function Start is given makes of it: a buffer, a flash region, a ring.
	 *
	 * A read request goes to the server's well-known port in octet mode, and every block after it comes from the port
	 * the server picks, each acknowledged before the next comes (2, 4). The request carries no options (RFC 2347 p. 2),
	 * so every block but the last is 512 bytes, and a shorter one ends the transfer (5).
	 */
	class TftpClient
	{
	public:
		/**
		 * Where the file's bytes go: takes a block at its offset in the file, false to refuse it.
		 */
		using write_t = bool (*)(const size_t offset, const void* const data, const size_t length);

		/**
		 * Starts with no socket and no transfer, so Dispatch does nothing until Init and Start.
		 */
		TftpClient() :
			server(NO_ENDPOINT),
			peer(NO_ENDPOINT),
			filename(nullptr),
			write(nullptr),
			bytes(),
			fd(Socket::CLOSED_FD),
			started(),
			state(),
			state_entry_time(),
			retries(),
			block(),
			received(),
			duplicate(),
			last(),
			error(),
			success()
		{

		}

		/**
		 * Opens one socket on a port of its own.
		 *
		 * The port, RandPort's, is this end's TID for the transfer (4).
		 *
		 * @param net_if The interface the transfer runs over.
		 *
		 * @return false when the socket cannot be made or bound.
		 */
		bool Init(NetIf& net_if);

		/**
		 * Starts a transfer of this file from this server, from the next Dispatch.
		 *
		 * Init must come first, and again after a transfer has ended, since the end closes the socket. The name is
		 * held, not copied, so it must outlive the transfer.
		 *
		 * @param server The server's address and well-known port.
		 * @param filename The file's name, of which at most Tftp::MAX_FILENAME bytes are sent.
		 * @param write Where its bytes go.
		 *
		 * @return false when Init has not opened the socket.
		 */
		bool Start(const endpoint_t server, const char* const filename, const write_t write);

		/**
		 * Runs the transfer a step: the state's transition, then its work.
		 *
		 * @param time The time now.
		 */
		void Dispatch(const nano_t time);

		/**
		 * Whether the whole file arrived and its last block was acknowledged.
		 *
		 * @return true once the transfer succeeded.
		 */
		bool Finished() const
		{
			return state == state_t::FINISHED;
		}

		/**
		 * Whether the transfer failed: an error from the server, a block the file refused, or the retries run out.
		 *
		 * @return true once the transfer failed.
		 */
		bool Failed() const
		{
			return state == state_t::FAILED;
		}

		/**
		 * How much of the file has arrived, which is all of it once Finished.
		 *
		 * @return The byte count.
		 */
		size_t Bytes() const
		{
			return bytes;
		}

	private:
		/**
		 * How long a block is waited for before the request or the acknowledgment goes again (2).
		 */
		static constexpr nano_t TIMEOUT = 3 * SECOND;

		/**
		 * Sends with no new block in reply, past which a timeout fails the transfer.
		 */
		static constexpr uint32_t MAX_RETRIES = 5;

		/**
		 * The transfer's states.
		 */
		enum state_t
		{
			/**
			 * No transfer started.
			 */
			IDLE,

			/**
			 * Sends the read request to the server's well-known port.
			 */
			REQUEST,

			/**
			 * Waits for the next block, an error, or the timeout.
			 */
			DATA_WAIT,

			/**
			 * Acknowledges the block just taken, or again the one a repeat came for.
			 */
			ACK,

			/**
			 * Closes the socket, however the transfer ended.
			 */
			CLOSE,

			/**
			 * The last block was taken and acknowledged.
			 */
			FINISHED,

			/**
			 * The transfer ended without the whole file.
			 */
			FAILED
		};

		/**
		 * The state the transfer moves to from this one.
		 *
		 * A timeout in DATA_WAIT sends the request again while no block has come, else the acknowledgment again (2);
		 * past MAX_RETRIES it closes instead. The socket is closed either way; which way the transfer ended decides
		 * where the machine rests.
		 *
		 * @param time The time now.
		 *
		 * @return The next state, the same one when nothing moves.
		 */
		state_t get_next_state(const nano_t time) const;

		/**
		 * Does the current state's work; an unknown state is printed and asserted.
		 */
		void dispatch_state();

		/**
		 * Closes the socket, which a new transfer must Init again.
		 */
		void dispatch_close();

		/**
		 * Sends the read request: the opcode, the file name, a zero, and the mode with its zero (5, Figure 5-1).
		 *
		 * The request goes to the well-known port, and everything after to and from the port the server picks (4).
		 * Each send counts as a retry, so a server that never answers runs the retries out.
		 */
		void dispatch_request();

		/**
		 * Takes the next block into the file, if one has come.
		 *
		 * Only the server asked is heard, and once it has answered only the port it answered from (4); anything else is
		 * passed over. An error packet ends the transfer (5). The block already acknowledged, sent again, means the
		 * acknowledgment was lost, so it goes again too (6). A block the file will not take ends the transfer, the same
		 * as an error from the server would, and a block shorter than 512 bytes is the last (5).
		 */
		void dispatch_data_wait();

		/**
		 * Acknowledges the latest block, to the port the server answered from (5, Figure 5-3).
		 *
		 * The last block's acknowledgment is the transfer succeeding: nothing arrives after it (6).
		 */
		void dispatch_ack();

		/**
		 * The server's address and well-known port, where the request goes.
		 */
		endpoint_t server;

		/**
		 * The server's address and the port it answered from, the port 0 until the first block (4).
		 */
		endpoint_t peer;

		/**
		 * The file's name, held for the request's resends.
		 */
		const char* filename;

		/**
		 * Where the file's bytes go.
		 */
		write_t write;

		/**
		 * The file's bytes taken so far.
		 */
		size_t bytes;

		/**
		 * The UDP socket, Socket::CLOSED_FD when there is none.
		 */
		int fd;

		/**
		 * Start was called, so IDLE moves on to REQUEST.
		 */
		bool started;

		/**
		 * Where the transfer stands.
		 */
		state_t state;

		/**
		 * When the current state was entered, which its timeout counts from.
		 */
		nano_t state_entry_time;

		/**
		 * Sends of the request or an acknowledgment since the last new block.
		 */
		uint32_t retries;

		/**
		 * The last block taken, 0 before the first, since blocks are numbered from 1 (5).
		 */
		uint16_t block;

		/**
		 * A new block was taken and waits for its acknowledgment.
		 */
		bool received;

		/**
		 * The block already acknowledged came again, so its acknowledgment goes again.
		 */
		bool duplicate;

		/**
		 * The block taken was shorter than 512 bytes, the transfer's last (5).
		 */
		bool last;

		/**
		 * The server sent an error, or the file refused a block.
		 */
		bool error;

		/**
		 * The last block's acknowledgment went.
		 */
		bool success;
	};
}
