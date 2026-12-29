#include "net/Net.h"
#include "net/Ethernet.h"
#include "net/NetIf.h"

namespace Net
{
	stack_stats_t stack_stats = {};

	void Init(NetIf& net_if, const ipv4_addr_t addr)
	{
		net_if.ethernet.addr = net_if.driver.GetMac();
		net_if.ipv4.addr = addr;
	}

	void PreDispatch(NetIf& net_if, const nano_t time)
	{
		net_if.cycle_time = time;

		net_if.driver.Receive(net_if);
		Ethernet::Dispatch(net_if);
	}
}
