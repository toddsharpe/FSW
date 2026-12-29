#pragma once

#include "ctrl_rt/Error.h"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

namespace Control
{
	template <typename T>
	inline void Print(const T& value)
	{
		if constexpr (std::is_same_v<T, bool>)
			printf("%s", value ? "true" : "false");
		else if constexpr (std::is_enum_v<T>)
			Print(static_cast<std::underlying_type_t<T>>(value));
		else if constexpr (std::is_floating_point_v<T>)
			printf("%g", static_cast<double>(value));
		else if constexpr (std::is_integral_v<T>)
		{
			/*
			 * newlib-nano's printf has no %lld or %llu.
			 */
			char text[24];
			const char* const end = std::to_chars(text, text + sizeof(text), value).ptr;
			printf("%.*s", static_cast<int>(end - text), text);
		}
		else if constexpr (std::is_null_pointer_v<T>)
			printf("nullptr");
		else if constexpr (std::is_pointer_v<T>)
			printf("%p", (const void*)value);
		else
			printf("?");
	}
}

#define RET_IF_(cond, text, val) \
	do \
	{ \
		if (cond) \
		{ \
			printf("Error: %s:%d: %s\n", __FILE__, __LINE__, text); \
			return (val); \
		} \
	} while (0)

#define RET_IF_CMP_(a, op, b, text, val) \
	do \
	{ \
		const auto ret_if_a_ = (a); \
		const auto ret_if_b_ = (b); \
		if (ret_if_a_ op ret_if_b_) \
		{ \
			printf("Error: %s:%d: %s (", __FILE__, __LINE__, text); \
			Control::Print(ret_if_a_); \
			printf(" %s ", #op); \
			Control::Print(ret_if_b_); \
			printf(")\n"); \
			return (val); \
		} \
	} while (0)

#define RET_IF(cond, val) RET_IF_((cond), #cond, val)

/*
 * Control's runtime defines a RET_IF_NOT of its own; this one takes its place.
 */
#undef RET_IF_NOT
#define RET_IF_NOT(cond, val) RET_IF_(!(cond), "!(" #cond ")", val)

#define RET_IF_COND(a, op, b, val) RET_IF_CMP_(a, op, b, #a " " #op " " #b, val)

#define RET_IF_EQ(a, b, val) RET_IF_CMP_(a, ==, b, #a " == " #b, val)

#define RET_IF_NEQ(a, b, val) RET_IF_CMP_(a, !=, b, #a " != " #b, val)

#define ERROR_STRING_(x) #x

#define ERROR_LINE_(line) ERROR_STRING_(line)

#define RET_IF_ERRNO(expr, val) \
	do \
	{ \
		const auto ret_if_value_ = (expr); \
		if (ret_if_value_ == -1) \
		{ \
			perror("Error: " __FILE__ ":" ERROR_LINE_(__LINE__) ": " #expr); \
			return (val); \
		} \
	} while (0)

#if defined(__GNUC__) && !defined(NDEBUG)
#define DebugAssert(cond) \
	do \
	{ \
		if (!(cond)) \
		{ \
			printf("Assert: %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			std::exit(EXIT_FAILURE); \
		} \
	} while (0)
#else
#define DebugAssert(cond) ((void)0)
#endif
