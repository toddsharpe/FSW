using System;

namespace Common;

//What every frame on the bus shares, as ctrl_rt/Frame.h has it: the same first twenty bytes, magic "NMP1" | type u16 | node id u16 | timestamp i64 | serial u32, little-endian.
public static class Frame
{
	public static ReadOnlySpan<byte> Magic => "NMP1"u8;

	//The vehicle's serial, which every header carries: the runtime's one constant for now, Control::SERIAL.
	public const uint Serial = 1;

	//A frame of devices' header, after which the payload's devices run end to end.
	public const int HeaderSize = 64;

	public const int HashSize = 16;

	//The compressed schema is padded to a whole number of these, and each frame carries one.
	public const int FragmentSize = 16;

	//The largest frame a transport carries.
	public const int MaxFrame = 1400;
}

//What a frame carries, which its header's type says.
public enum FrameType : ushort
{
	Invalid = 0,
	Devices = 1,
	Command = 2,
	MultiDevices = 3,
	FileStream = 4
}
