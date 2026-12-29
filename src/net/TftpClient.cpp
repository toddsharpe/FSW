#include "net/TftpClient.h"
#include "core/Error.h"
#include "core/Deserializer.h"
#include "core/Serializer.h"
#include <cstdio>
#include <cstring>

namespace Net
{
	bool TftpClient::Init(NetIf& net_if)
	{
		fd = Socket::Create(net_if, proto_t::UDP);
		RET_IF_EQ(fd, Socket::CLOSED_FD, false);
		RET_IF_NOT(Socket::Bind(fd, endpoint_t{ Net::EMPTY, RandPort() }), false);

		return true;
	}

	bool TftpClient::Start(const endpoint_t server, const char* const filename, const write_t write)
	{
		RET_IF_EQ(fd, Socket::CLOSED_FD, false);

		this->server = server;
		peer = NO_ENDPOINT;
		this->filename = filename;
		this->write = write;
		bytes = 0;
		retries = 0;
		block = 0;
		received = false;
		duplicate = false;
		last = false;
		error = false;
		success = false;
		started = true;
		state = state_t::IDLE;
		return true;
	}

	void TftpClient::Dispatch(const nano_t time)
	{
		/*
		 * Step 1: Move to the next state, stamping when it was entered.
		 */
		const state_t next_state = get_next_state(time);
		if (next_state != state)
		{
			state_entry_time = time;
			state = next_state;
		}

		/*
		 * Step 2: Do the state's work.
		 */
		dispatch_state();
	}

	TftpClient::state_t TftpClient::get_next_state(const nano_t time) const
	{
		const bool timeout = (time - state_entry_time) >= TftpClient::TIMEOUT;
		const bool max_retries = retries > TftpClient::MAX_RETRIES;

		switch (state)
		{
			case state_t::IDLE:
				return started ? state_t::REQUEST : state_t::IDLE;

			case state_t::REQUEST:
				return state_t::DATA_WAIT;

			case state_t::DATA_WAIT:
				if (error)
					return state_t::CLOSE;
				else if (received || duplicate)
					return state_t::ACK;
				else if (timeout)
					return max_retries ? state_t::CLOSE : (block == 0 ? state_t::REQUEST : state_t::ACK);
				else
					return state_t::DATA_WAIT;

			case state_t::ACK:
				return last ? state_t::CLOSE : state_t::DATA_WAIT;

			case state_t::CLOSE:
				return success ? state_t::FINISHED : state_t::FAILED;

			case state_t::FINISHED:
				return state_t::FINISHED;

			case state_t::FAILED:
				return state_t::FAILED;

			default:
				DebugAssert(false);
				return state;
		}
	}

	void TftpClient::dispatch_state()
	{
		switch (state)
		{
			case state_t::IDLE:
				break;

			case state_t::REQUEST:
				dispatch_request();
				break;

			case state_t::DATA_WAIT:
				dispatch_data_wait();
				break;

			case state_t::ACK:
				dispatch_ack();
				break;

			case state_t::CLOSE:
				dispatch_close();
				break;

			case state_t::FINISHED:
			case state_t::FAILED:
				break;

			default:
				printf("Unknown state: %d\n", static_cast<int>(state));
				DebugAssert(false);
				break;
		}
	}

	void TftpClient::dispatch_close()
	{
		DebugAssert(fd != Socket::CLOSED_FD);

		Socket::Close(fd);
		fd = Socket::CLOSED_FD;
	}

	void TftpClient::dispatch_request()
	{
		/*
		 * Step 1: Build the request.
		 */
		DebugAssert(fd != Socket::CLOSED_FD);

		uint8_t packet[sizeof(uint16_t) + Tftp::MAX_FILENAME + 1 + sizeof(Tftp::MODE_OCTET)] = {};
		const size_t name = strnlen(filename, Tftp::MAX_FILENAME);
		packet[1] = Tftp::OPCODE_RRQ;
		memcpy(&packet[2], filename, name);
		memcpy(&packet[2 + name + 1], Tftp::MODE_OCTET, sizeof(Tftp::MODE_OCTET));

		/*
		 * Step 2: Send it to the server's well-known port, counting the send.
		 */
		Socket::SendTo(fd, packet, 2 + name + 1 + sizeof(Tftp::MODE_OCTET), server);
		retries++;
	}

	void TftpClient::dispatch_data_wait()
	{
		/*
		 * Step 1: Read a datagram, passing over one too short for a header.
		 */
		DebugAssert(fd != Socket::CLOSED_FD);

		uint8_t buffer[Tftp::RX_SIZE] = {};
		size_t bytes_read = 0;
		endpoint_t src = NO_ENDPOINT;
		if (!Socket::Recv(fd, buffer, sizeof(buffer), bytes_read, &src))
			return;

		if (bytes_read < Tftp::HEADER_SIZE)
			return;

		/*
		 * Step 2: Hear only the server asked, and once it has answered, only the port it answered from (4).
		 */
		if (!(src.addr == server.addr))
			return;

		if (peer.port != 0 && !(src == peer))
			return;

		/*
		 * Step 3: End the transfer on an error, and pass over anything but data (5).
		 */
		Deserializer deser(buffer, bytes_read);
		const uint16_t opcode = deser.ReadU16();
		if (opcode == Tftp::OPCODE_ERROR)
		{
			error = true;
			return;
		}

		if (opcode != Tftp::OPCODE_DATA)
			return;

		/*
		 * Step 4: Mark the block already acknowledged, sent again, so its acknowledgment goes again (6).
		 */
		const uint16_t block = deser.ReadU16();

		if (block == this->block && peer.port != 0)
		{
			duplicate = true;
			return;
		}

		/*
		 * Step 5: Take only the next block into the file, ending the transfer when the file refuses it.
		 */
		if (block != static_cast<uint16_t>(this->block + 1))
			return;

		const size_t length = deser.Remaining();
		if (!write(bytes, deser.Peek(), length))
		{
			error = true;
			return;
		}

		/*
		 * Step 6: Count the block, keep the port it came from, and mark it the last when it is short (5).
		 */
		peer = src;
		bytes += length;
		this->block = block;
		last = length < Tftp::BLOCK_SIZE;
		received = true;
		retries = 0;
	}

	void TftpClient::dispatch_ack()
	{
		/*
		 * Step 1: Send the acknowledgment, counting the send.
		 */
		DebugAssert(fd != Socket::CLOSED_FD);

		uint8_t packet[Tftp::HEADER_SIZE] = {};
		Serializer ser(packet, sizeof(packet));
		ser.Write(Tftp::OPCODE_ACK);
		ser.Write(block);

		Socket::SendTo(fd, packet, ser.Bytes(), peer);
		retries++;

		/*
		 * Step 2: Clear the block's marks, succeeding when it was the last.
		 */
		received = false;
		duplicate = false;
		success = last;
	}
}
