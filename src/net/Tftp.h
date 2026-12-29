#pragma once

#include "net/Net.h"
#include <cstdint>

namespace Net
{
	/**
	 * TFTP's packet codes, port and sizes, as TftpClient reads a file with them (RFC 1350).
	 */
	namespace Tftp
	{
		/**
		 * Read request (RFC 1350 5).
		 */
		static constexpr uint16_t OPCODE_RRQ = 1;

		/**
		 * Data: one block, numbered from 1 (RFC 1350 5).
		 */
		static constexpr uint16_t OPCODE_DATA = 3;

		/**
		 * Acknowledgment, echoing the block number it acknowledges (RFC 1350 5).
		 */
		static constexpr uint16_t OPCODE_ACK = 4;

		/**
		 * Error, which ends the transfer and is neither acknowledged nor sent again (RFC 1350 5, 7).
		 */
		static constexpr uint16_t OPCODE_ERROR = 5;

		/**
		 * The server's well-known port, where a request goes (RFC 1350 4).
		 */
		static constexpr uint16_t SERVER_PORT = 69;

		/**
		 * Every block but the last is exactly this long, and a shorter one ends the transfer (RFC 1350 5).
		 */
		static constexpr size_t BLOCK_SIZE = 512;

		/**
		 * A data or acknowledgment packet's header: the opcode and the block number (RFC 1350 Figure 5-2).
		 */
		static constexpr size_t HEADER_SIZE = 4;

		/**
		 * The most a data packet holds: its header and a whole block.
		 */
		static constexpr size_t RX_SIZE = HEADER_SIZE + BLOCK_SIZE;

		/**
		 * The longest file name a request sends.
		 */
		static constexpr size_t MAX_FILENAME = 128;

		/**
		 * The octet mode, raw 8-bit bytes, with the zero that ends a request (RFC 1350 5, Figure 5-1).
		 */
		static constexpr char MODE_OCTET[] = "octet";
	}
}
