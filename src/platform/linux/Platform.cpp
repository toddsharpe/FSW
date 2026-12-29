#include "ctrl_rt/Platform.h"
#include "platform/NetConsole.h"
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <ctime>
#include <unistd.h>

namespace
{
	volatile sig_atomic_t stopping = 0;

	void on_signal(const int)
	{
		stopping = 1;
	}

	ssize_t print(void*, const char* const text, const size_t length)
	{
		Platform::NetConsole::Push(text, length);
		for (size_t at = 0; at < length;)
		{
			const ssize_t count = write(STDOUT_FILENO, text + at, length - at);
			if (count > 0)
				at += static_cast<size_t>(count);
			else if (count == 0 || errno != EINTR)
				break;
		}
		return static_cast<ssize_t>(length);
	}
}

void Platform::Init()
{
	// All the program prints goes to its console too.
	cookie_io_functions_t functions = {};
	functions.write = print;
	if (FILE* const console = fopencookie(nullptr, "w", functions); console != nullptr)
		stdout = console;
	setvbuf(stdout, nullptr, _IOLBF, 0);

	struct sigaction action = {};
	action.sa_handler = on_signal;
	sigaction(SIGINT, &action, nullptr);
	sigaction(SIGTERM, &action, nullptr);
}

Control::nano_t Platform::GetTime()
{
	timespec spec;
	clock_gettime(CLOCK_MONOTONIC, &spec);
	return static_cast<Control::nano_t>(spec.tv_sec) * Control::SECOND + spec.tv_nsec;
}

void Platform::SleepUntil(const Control::nano_t desired)
{
	timespec wake;
	wake.tv_sec = desired / Control::SECOND;
	wake.tv_nsec = desired % Control::SECOND;
	clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &wake, nullptr);
}

void Platform::SpinUntil(const Control::nano_t desired)
{
	while (GetTime() < desired && !Stopping())
	{
#if defined(__x86_64__) || defined(__i386__)
		__builtin_ia32_pause();
#elif defined(__aarch64__) || defined(__arm__)
		asm volatile("yield");
#endif
	}
}

bool Platform::Stopping()
{
	return stopping != 0;
}
