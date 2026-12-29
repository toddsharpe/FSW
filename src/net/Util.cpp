#include "net/Net.h"
#include <cstdlib>

namespace Net
{
	uint16_t RandPort()
	{
		return static_cast<uint16_t>(49152 + (rand() & 0x3FFF));
	}
}
