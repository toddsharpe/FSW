#pragma once

#include "net/IPv4.h"
#include "net/Net.h"
#include "net/Socket.h"

namespace Net
{
	/**
	 * The socket calls as a type, for a client templated on them, so that a test can give it sockets of its own.
	 */
	struct socket_layer_t
	{
		static int Create(NetIf& net_if, const proto_t proto)
		{
			return Socket::Create(net_if, proto);
		}

		static bool Bind(const int fd, const endpoint_t endpoint)
		{
			return Socket::Bind(fd, endpoint);
		}

		static bool Join(NetIf& net_if, const ipv4_addr_t group)
		{
			return IPv4::Join(net_if, group);
		}

		static bool SendTo(const int fd, const void* const buffer, const size_t length, const endpoint_t dst, const bool stamp)
		{
			return Socket::SendTo(fd, buffer, length, dst, stamp);
		}

		static bool Recv(const int fd, void* const buffer, const size_t length, size_t& bytes_read, endpoint_t* const src, nano_t* const received)
		{
			return Socket::Recv(fd, buffer, length, bytes_read, src, received);
		}

		static bool TakeTxStamp(const int fd, nano_t& sent)
		{
			return Socket::TakeTxStamp(fd, sent);
		}
	};
}
