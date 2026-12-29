#include "Board.h"
#include <cstring>

void nighthawk::Board::ReadUid(uint8_t (&uid)[12])
{
	memset(uid, 0, sizeof(uid));
}
