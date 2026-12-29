#pragma once

#include "ctrl_rt/Error.h"
#include "ctrl_rt/Frame.h"
#include "ctrl_rt/Net.h"
#include "ctrl_rt/Platform.h"
#include "ctrl_rt/Time.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

/**
 * A node's console: what its program prints, sent to whatever listens as the file named console. The platform pushes what standard output is given, and main sends it after each of the node's cycles; both are in the program's one loop.
 */
namespace Platform::NetConsole
{
	/**
	 * The type of a frame of a file stream, after the ones Control::frame_type_e names.
	 */
	inline constexpr uint16_t FILE_STREAM = 4;

	/**
	 * The header of a frame of a file stream, the bytes of one file from one offset on; every field is little-endian and sits on its own alignment.
	 */
	struct [[gnu::may_alias]] file_header_t
	{
		uint8_t magic[4];
		uint16_t type;
		Control::node_id_t node;
		Control::nano_t timestamp;
		uint32_t serial;
		char name[28];
		uint64_t offset;
		uint64_t length;
	};

	static_assert(sizeof(file_header_t) == 64 && alignof(file_header_t) == 8, "a file stream header is 64 bytes with no padding");
	static_assert(offsetof(file_header_t, type) == 4 && offsetof(file_header_t, node) == 6 && offsetof(file_header_t, timestamp) == 8 && offsetof(file_header_t, serial) == 16, "every frame starts with the same twenty bytes");
	static_assert(offsetof(file_header_t, name) == 20 && offsetof(file_header_t, offset) == 48 && offsetof(file_header_t, length) == 56, "a file stream header's own fields start at byte 20");

	/**
	 * How many bytes of text the console holds until a frame takes them; what is printed while it is full is on standard output alone.
	 */
	inline constexpr size_t SIZE = 4096;

	inline char ring[SIZE];
	inline uint64_t written = 0;
	inline uint64_t sent = 0;
	inline UdpTx udp;
	inline bool open = false;

	/**
	 * Takes text into the console, as much of it as there is room for.
	 *
	 * @param text The text.
	 * @param length The text's length in bytes.
	 */
	inline void Push(const char* const text, const size_t length)
	{
		const size_t taken = std::min(length, SIZE - static_cast<size_t>(written - sent));
		for (size_t i = 0; i < taken; i++)
			ring[(written + i) % SIZE] = text[i];
		written += taken;
	}

	/**
	 * Opens the socket the console goes on.
	 *
	 * @param service The service.
	 *
	 * @return true when it is open.
	 */
	inline bool Init(const Net::endpoint_t& service)
	{
		RET_IF_NOT(udp.Init(service), false);
		open = true;
		return true;
	}

	/**
	 * Sends the oldest text the console holds as one frame, and lets go of it once the socket takes it; what the socket refuses stays for the next cycle to try. A cycle with nothing held sends none.
	 *
	 * @param node The node the console is of.
	 * @param now The time the frame is stamped with, the node's cycle time.
	 */
	inline void Send(const Control::node_id_t node, const Control::nano_t now)
	{
		const size_t size = std::min(Control::MAX_FRAME - sizeof(file_header_t), static_cast<size_t>(written - sent));
		if (size == 0)
			return;

		Control::frame_t<Control::MAX_FRAME> frame;
		file_header_t& header = *reinterpret_cast<file_header_t*>(frame.bytes);
		memcpy(header.magic, Control::MAGIC, sizeof(header.magic));
		header.type = FILE_STREAM;
		header.node = node;
		header.timestamp = now;
		header.serial = Control::SERIAL;
		strncpy(header.name, "console", sizeof(header.name));
		header.offset = sent;
		header.length = written;
		for (size_t i = 0; i < size; i++)
			frame.bytes[sizeof(file_header_t) + i] = static_cast<uint8_t>(ring[(sent + i) % SIZE]);
		if (udp.Write(frame.bytes, sizeof(file_header_t) + size))
			sent += size;
	}
}
