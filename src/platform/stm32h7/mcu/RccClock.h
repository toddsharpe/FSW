#pragma once

namespace Stm32
{
	template <auto... T_Ids, typename T_Reg>
	inline void EnablePeripheralClock(T_Reg& reg)
	{
		reg.template Set<T_Ids...>();
		(void)reg.Value();
	}
}
