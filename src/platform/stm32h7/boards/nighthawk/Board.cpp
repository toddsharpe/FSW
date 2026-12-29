#include "Board.h"
#include "ctrl_rt/Platform.h"
#include "nighthawk/imports/node_id_enum.h"
#include "platform/stm32h7/NucleoH755.h"
#include "platform/stm32h7/mcu/Uid.h"

/**
 * The M7 is the node its board's id pins say, read once, in the bootloader and the app. The M4 is pyro_co1.
 */
Control::node_id_t Platform::GetNodeId()
{
#if defined(CONTROL_CORE_M4)
	return static_cast<Control::node_id_t>(nighthawk::node_id_t::pyro_co1);
#else
	static const Control::node_id_t id = Control::Stm32h7::NucleoH755::ReadId();
	return id;
#endif
}

void nighthawk::Board::ReadUid(uint8_t (&uid)[12])
{
	static_assert(sizeof(uid) == Stm32::Uid::SIZE);
	Stm32::Uid::Read(uid);
}
