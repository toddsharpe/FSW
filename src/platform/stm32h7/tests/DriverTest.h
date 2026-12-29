#pragma once

#include <cstddef>
#include <cstdint>

namespace DriverTest
{
	enum class state_t : uint32_t
	{
		STARTING,

		READY,

		RUNNING,

		PASSED,

		FAILED
	};

	struct mailbox_t
	{
		state_t state;

		uint32_t select;

		uint32_t signal;

		uint32_t answer;

		const char* expression;

		const char* file;

		uint32_t line;

		uint32_t text_length;

		char text[1024];
	};

	struct test_t
	{
		const char* name;

		void (*run)();
	};

	[[noreturn]] void Fail(const char* expression, const char* file, uint32_t line);

	void Signal(uint32_t value);

	uint32_t WaitForAnswer();

	bool Answered();
}

#define DRIVER_TEST(group, test) \
	static void group##_##test(); \
	[[gnu::used, gnu::section("driver_tests")]] static const DriverTest::test_t group##_##test##_entry = { #group "." #test, group##_##test }; \
	static void group##_##test()

#define CHECK(x) do { if (!(x)) DriverTest::Fail(#x, __FILE__, __LINE__); } while (0)
