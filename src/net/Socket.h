#pragma once

#include "net/Net.h"
#include "net/Packet.h"
#include "core/Time.h"
#include "core/StaticVector.h"
#include "core/CircularBuffer.h"

namespace Net::Socket
{
	void Receive(NetIf& net_if, Packet& packet);

	void Unreachable(NetIf& net_if, const endpoint_t local, const endpoint_t peer);

	/**
	 * Sends a datagram, or queues it. With stamp, the time it leaves is posted to the socket, for TakeTxStamp.
	 */
	bool SendTo(const int fd, const void* const buffer, const size_t length, const endpoint_t dst, const bool stamp = false);

	/**
	 * Takes the oldest datagram, and when it came in off the wire, zero when the driver has no stamp for it.
	 */
	bool Recv(const int fd, void* const buffer, const size_t length, size_t& bytes_read, endpoint_t* src, nano_t* received = nullptr);

	/**
	 * Gives a socket the time a datagram of its left. A full buffer drops its oldest.
	 */
	void PostTxStamp(const int fd, const nano_t sent);

	/**
	 * Takes the oldest time posted to the socket, and is false when none is waiting.
	 */
	bool TakeTxStamp(const int fd, nano_t& sent);

	void Dispatch();

	int Create(NetIf& net_if, const proto_t proto);

	bool Close(const int fd);

	bool Bind(const int fd, const endpoint_t endpoint);

	static constexpr int CLOSED_FD = 0;
}

namespace Net::Socket
{
	static constexpr size_t SOCKET_ENTRIES = 8;

	static constexpr size_t SOCKET_RX_ENTRIES = 32;

	struct tx_entry_t
	{
		buffer_t buffer;

		size_t length;

		endpoint_t udp_dst = NO_ENDPOINT;

		bool stamp;
	};

	struct rx_entry_t
	{
		buffer_t payload;

		endpoint_t src = NO_ENDPOINT;

		nano_t received;

		buffer_t allocation;
	};

	struct socket_t
	{
		int fd;

		NetIf* net_if;

		CircularBuffer<tx_entry_t, SOCKET_ENTRIES> tx;

		CircularBuffer<rx_entry_t, SOCKET_RX_ENTRIES> rx;

		CircularBuffer<nano_t, SOCKET_ENTRIES> tx_stamps;

		proto_t proto;

		endpoint_t endpoint = NO_ENDPOINT;

		uint32_t rx_bytes;

		uint32_t tx_bytes;

		uint32_t unreachable;

		endpoint_t last_unreachable = NO_ENDPOINT;
	};

	static constexpr int FIRST_FD = 100;
	static_assert(FIRST_FD > CLOSED_FD, "descriptors count up from FIRST_FD, so none is ever CLOSED_FD");

	extern int next_fd;

	static constexpr size_t SOCKET_COUNT = 16;

	extern StaticVector<socket_t, SOCKET_COUNT> sockets;

	socket_t* GetSocket(const int fd);
}
