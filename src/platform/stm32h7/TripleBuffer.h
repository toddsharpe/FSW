#pragma once

#include "platform/stm32h7/Ipc.h"
#include "platform/stm32h7/mcu/Stm32h7.h"
#include <cstdint>
#include <type_traits>

namespace Control::Stm32h7
{
	template <typename T>
	class TripleBuffer
	{
		static_assert(std::is_trivially_copyable_v<T>);

	public:
		using value_type = T;

		bool Init(const char* const name)
		{
			if (shared == nullptr)
				shared = static_cast<Shared*>(Ipc::Map(name, sizeof(Shared), setup));
			return shared != nullptr;
		}

		T& Back()
		{
			return shared->slots[shared->back];
		}

		void Publish()
		{
			__DMB();
			shared->back = Ipc::Exchange(shared->middle, shared->back | FRESH) & SLOT;
		}

		bool Take()
		{
			if ((shared->middle & FRESH) == 0)
				return false;
			shared->front = Ipc::Exchange(shared->middle, shared->front) & SLOT;
			__DMB();
			return true;
		}

		const T& Front() const
		{
			return shared->slots[shared->front];
		}

	private:
		static constexpr uint8_t SLOT = 0x3;
		static constexpr uint8_t FRESH = 0x4;

		struct Shared
		{
			volatile uint8_t middle;
			uint8_t back;
			uint8_t front;
			T slots[3];
		};

		static void setup(void* const memory)
		{
			Shared* const fresh = static_cast<Shared*>(memory);
			fresh->middle = 1;
			fresh->back = 0;
			fresh->front = 2;
		}

		Shared* shared = nullptr;
	};
}
