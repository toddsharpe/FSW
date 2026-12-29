#include "platform/linux/Multicast.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <getopt.h>
#include <net/if.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace
{
	std::vector<ip_mreqn> interfaces;
	ip_mreqn dst_if = {};

	bool find(const char* const flag, const std::string& name, ip_mreqn& found)
	{
		found = {};
		found.imr_ifindex = static_cast<int>(if_nametoindex(name.c_str()));
		if (found.imr_ifindex == 0)
		{
			fprintf(stderr, "%s: no interface named '%s'\n", flag, name.c_str());
			return false;
		}

		ifreq request = {};
		strncpy(request.ifr_name, name.c_str(), IFNAMSIZ - 1);
		const int fd = socket(AF_INET, SOCK_DGRAM, 0);
		if (fd < 0)
		{
			perror("socket");
			return false;
		}
		if (ioctl(fd, SIOCGIFADDR, &request) == 0)
			found.imr_address = reinterpret_cast<const sockaddr_in*>(&request.ifr_addr)->sin_addr;
		close(fd);
		return true;
	}
}

bool Control::Linux::Multicast::Init(const int argc, char* const* const argv)
{
	const option options[] = {{"interfaces", required_argument, nullptr, 'i'}, {"dst_if", required_argument, nullptr, 'd'}, {}};
	const char* joined = nullptr;
	const char* sent = nullptr;
	bool understood = true;
	for (int given; (given = getopt_long(argc, argv, "", options, nullptr)) != -1;)
	{
		if (given == 'i')
			joined = optarg;
		else if (given == 'd')
			sent = optarg;
		else
			understood = false;
	}
	if (!understood || optind < argc || (joined == nullptr) != (sent == nullptr))
	{
		fprintf(stderr, "usage: %s [--interfaces name[,name...] --dst_if name]\n", argv[0]);
		return false;
	}

	const std::string names = joined == nullptr ? "lo" : joined;
	interfaces.clear();
	for (size_t start = 0; start <= names.size();)
	{
		const size_t end = std::min(names.find(',', start), names.size());
		ip_mreqn found;
		if (!find("--interfaces", names.substr(start, end - start), found))
			return false;
		interfaces.push_back(found);
		start = end + 1;
	}
	return find("--dst_if", sent == nullptr ? "lo" : sent, dst_if);
}

const std::vector<ip_mreqn>& Control::Linux::Multicast::Interfaces()
{
	return interfaces;
}

const ip_mreqn& Control::Linux::Multicast::DstIf()
{
	return dst_if;
}
