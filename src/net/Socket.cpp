#include "net/Socket.h"
#include "net/NetIf.h"
#include "net/Udp.h"
#include <cstring>

namespace Net::Socket
{
	static constexpr size_t HEADERS_SIZE = ETH_HDR_SIZE + IPV4_HDR_SIZE + UDP_HDR_SIZE;

	int next_fd = FIRST_FD;

	StaticVector<socket_t, SOCKET_COUNT> sockets;

	socket_t* GetSocket(const int fd)
	{
		if (fd == Net::Socket::CLOSED_FD)
			return nullptr;

		for (socket_t& socket : sockets)
		{
			if (socket.fd == fd)
				return &socket;
		}

		return nullptr;
	}

	static bool Match(const NetIf& net_if, const proto_t proto, const endpoint_t dst, const socket_t& socket)
	{
		if (socket.net_if != &net_if)
			return false;

		if (socket.proto != proto)
			return false;

		if ((socket.endpoint.addr != Net::EMPTY) && (socket.endpoint.addr != dst.addr))
			return false;

		if ((socket.endpoint.port) && (socket.endpoint.port != dst.port))
			return false;

		return socket.endpoint.addr != Net::EMPTY || socket.endpoint.port;
	}

	static bool Egress(socket_t& socket, const tx_entry_t& entry)
	{
		Packet packet(entry.buffer);
		packet.Mask(HEADERS_SIZE);
		packet.src = { socket.net_if->ipv4.addr, socket.endpoint.port };
		packet.dst = entry.udp_dst;
		packet.proto = socket.proto;
		packet.stamp_fd = entry.stamp ? socket.fd : CLOSED_FD;

		return Udp::Send(*socket.net_if, packet);
	}

	static void Flush(socket_t& socket)
	{
		while (!socket.tx.IsEmpty())
		{
			const tx_entry_t& entry = socket.tx.Peek();

			if (!Egress(socket, entry))
				break;

			socket.tx_bytes += entry.length;
			socket.tx.Pop();
		}
	}

	void Unreachable(NetIf& net_if, const endpoint_t local, const endpoint_t peer)
	{
		for (socket_t& socket : sockets)
		{
			if (socket.fd == CLOSED_FD)
				continue;

			if (!Match(net_if, proto_t::UDP, local, socket))
				continue;

			socket.unreachable++;
			socket.last_unreachable = peer;
		}
	}

	int Create(NetIf& net_if, const proto_t proto)
	{
		for (socket_t& existing : sockets)
		{
			if (existing.fd != CLOSED_FD)
				continue;

			existing.fd = next_fd++;
			existing.net_if = &net_if;
			existing.proto = proto;
			existing.endpoint = { Net::EMPTY, 0 };
			existing.unreachable = 0;
			existing.last_unreachable = NO_ENDPOINT;
			return existing.fd;
		}

		if (sockets.Count() == SOCKET_COUNT)
			return CLOSED_FD;

		socket_t socket = {};
		socket.fd = next_fd++;
		socket.net_if = &net_if;
		socket.proto = proto;
		socket.endpoint = { Net::EMPTY, 0 };

		if (!sockets.Add(socket))
			return CLOSED_FD;

		return socket.fd;
	}

	bool Close(const int fd)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket)
			return false;

		while (!socket->rx.IsEmpty())
		{
			const rx_entry_t& entry = socket->rx.Peek();
			FreeRx(entry.allocation);
			socket->rx.Pop();
		}

		while (!socket->tx.IsEmpty())
		{
			const tx_entry_t& entry = socket->tx.Peek();
			FreeTx(entry.buffer);
			socket->tx.Pop();
		}

		socket->tx_stamps = {};

		socket->rx_bytes = 0;
		socket->tx_bytes = 0;
		socket->unreachable = 0;
		socket->fd = CLOSED_FD;

		return true;
	}

	bool Bind(const int fd, const endpoint_t endpoint)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket)
			return false;

		socket->endpoint = endpoint;
		return true;
	}

	void Receive(NetIf& net_if, Packet& packet)
	{
		for (socket_t& socket : sockets)
		{
			if (socket.fd == CLOSED_FD)
				continue;

			if (!Match(net_if, packet.proto, packet.dst, socket))
				continue;

			if (packet.Length() == 0)
				return;

			if (socket.rx.IsFull())
			{
				stack_stats.socket_rx_full++;
				return;
			}

			const rx_entry_t entry =
			{
				.payload = buffer_t{ packet.Buffer(), packet.Length() },
				.src = packet.src,
				.received = packet.received,
				.allocation = packet.backing
			};

			if (!socket.rx.Push(entry))
				return;
			packet.taken = true;

			socket.rx_bytes += static_cast<uint32_t>(packet.Length());
			return;
		}
	}

	bool SendTo(const int fd, const void* const buffer, const size_t length, const endpoint_t dst, const bool stamp)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket || socket->proto != proto_t::UDP)
			return false;

		if (length > MTU - IPV4_HDR_SIZE - UDP_HDR_SIZE)
			return false;

		if (socket->tx.IsFull())
		{
			stack_stats.socket_tx_full++;
			return false;
		}

		const buffer_t allocated = AllocTx(HEADERS_SIZE + length);
		if (allocated.empty())
			return false;

		memcpy(allocated.data() + HEADERS_SIZE, buffer, length);

		const tx_entry_t entry =
		{
			.buffer = allocated,
			.length = length,
			.udp_dst = dst,
			.stamp = stamp
		};

		if (!socket->tx.Push(entry))
		{
			FreeTx(allocated);
			return false;
		}

		Flush(*socket);
		return true;
	}

	bool Recv(const int fd, void* const buffer, const size_t length, size_t& bytes_read, endpoint_t* src, nano_t* received)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket)
			return false;

		while (!socket->rx.IsEmpty() && socket->rx.Peek().payload.size() > length)
		{
			const rx_entry_t& oversize = socket->rx.Peek();
			socket->rx_bytes -= static_cast<uint32_t>(oversize.payload.size());
			FreeRx(oversize.allocation);
			socket->rx.Pop();
		}

		if (socket->rx.IsEmpty())
			return false;

		const rx_entry_t& entry = socket->rx.Peek();

		memcpy(buffer, entry.payload.data(), entry.payload.size());
		bytes_read = entry.payload.size();

		if (src)
			*src = entry.src;
		if (received)
			*received = entry.received;

		FreeRx(entry.allocation);
		socket->rx.Pop();
		socket->rx_bytes -= static_cast<uint32_t>(bytes_read);
		return true;
	}

	void PostTxStamp(const int fd, const nano_t sent)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket)
			return;

		if (socket->tx_stamps.IsFull())
			socket->tx_stamps.Pop();
		socket->tx_stamps.Push(sent);
	}

	bool TakeTxStamp(const int fd, nano_t& sent)
	{
		socket_t* const socket = GetSocket(fd);
		if (!socket || socket->tx_stamps.IsEmpty())
			return false;

		sent = socket->tx_stamps.Peek();
		socket->tx_stamps.Pop();
		return true;
	}

	void Dispatch()
	{
		for (socket_t& socket : sockets)
		{
			if (socket.fd == CLOSED_FD)
				continue;

			Flush(socket);
		}
	}
}
