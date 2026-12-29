#pragma once

#include "net/Net.h"
#include "net/Packet.h"
#include "core/Time.h"
#include <cstdint>
#include <span>

namespace Net
{
	struct driver_opts_t
	{
		void (*receive)(void* self, NetIf& net_if);

		bool (*send)(void* self, Packet& packet);

		const eth_mac_t& (*get_mac)(void* self);

		void (*filter)(void* self, std::span<const eth_mac_t> groups);

		nano_t (*get_time)(void* self);

		void (*adjust_time)(void* self, nano_t step, int32_t rate);
	};

	/**
	 * A driver as the stack sees it: a pointer to the driver and to the table of its functions, so a NetIf holds any driver.
	 */
	class NetDriver
	{
	public:
		/**
		 * Binds a driver, which must outlive the binding. It has Receive(NetIf&), Send(Packet&), GetMac(), Filter(std::span<const eth_mac_t>), GetTime() and AdjustTime(nano_t, int32_t).
		 */
		template <typename T_driver>
		static constexpr NetDriver Bind(T_driver& driver)
		{
			return NetDriver(&driver, &ops<T_driver>);
		}

		void Receive(NetIf& net_if)
		{
			opts->receive(self, net_if);
		}

		/**
		 * True when the driver took the frame and its buffer; false leaves the buffer with the caller.
		 */
		bool Send(Packet& packet)
		{
			return opts->send(self, packet);
		}

		const eth_mac_t& GetMac() const
		{
			return opts->get_mac(self);
		}

		/**
		 * Gives the MAC every group address to take, the whole list each time.
		 */
		void Filter(const std::span<const eth_mac_t> groups)
		{
			opts->filter(self, groups);
		}

		/**
		 * The time by the clock the driver stamps frames with.
		 */
		nano_t GetTime() const
		{
			return opts->get_time(self);
		}

		/**
		 * Moves that clock by step at once, when it is not zero, and runs it at rate from then on, in parts per billion over its own pace.
		 */
		void AdjustTime(const nano_t step, const int32_t rate)
		{
			opts->adjust_time(self, step, rate);
		}

	private:
		template <typename T_driver>
		static constexpr driver_opts_t ops =
		{
			.receive = [](void* self, NetIf& net_if) -> void { static_cast<T_driver*>(self)->Receive(net_if); },
			.send = [](void* self, Packet& packet) -> bool { return static_cast<T_driver*>(self)->Send(packet); },
			.get_mac = [](void* self) -> const eth_mac_t& { return static_cast<T_driver*>(self)->GetMac(); },
			.filter = [](void* self, const std::span<const eth_mac_t> groups) -> void { static_cast<T_driver*>(self)->Filter(groups); },
			.get_time = [](void* self) -> nano_t { return static_cast<T_driver*>(self)->GetTime(); },
			.adjust_time = [](void* self, const nano_t step, const int32_t rate) -> void { static_cast<T_driver*>(self)->AdjustTime(step, rate); },
		};

		constexpr NetDriver(void* const self, const driver_opts_t* const opts) :
			self(self),
			opts(opts)
		{

		}

		void* self;

		const driver_opts_t* opts;
	};
}
