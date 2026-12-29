using System;

namespace Common;

using nano_t = Int64;
using milli_t = Int64;

public class Time
{
	public static readonly nano_t Second = 1_000_000_000;
	public static readonly nano_t Hz_1 = Second;
	public static readonly nano_t Hz_5 = Second / 5;
	public static readonly nano_t Hz_10 = Second / 10;
	public static readonly nano_t Hz_20 = Second / 20;
	public static readonly nano_t Hz_100 = Second / 100;

	public static milli_t ToMilli(nano_t nano)
	{
		return (nano + 1_000_000 - 1) / 1_000_000;
	}

	public static nano_t Now() => (DateTime.UtcNow - DateTime.UnixEpoch).Ticks * 100;
}
