using System.Globalization;
using System.Numerics;

namespace Synth;

//Synth's time is in picoseconds since the chip was powered, so a cycle of 400 MHz or 200 MHz is a whole number of them, and a run may last months.
public static class Time
{
	public const long Nanosecond = 1_000;
	public const long Microsecond = 1_000_000;
	public const long Millisecond = 1_000_000_000;
	public const long Second = 1_000_000_000_000;

	public static string Format(long time) => (time / (double)Second).ToString("0.000000", CultureInfo.InvariantCulture) + " s";
}

//A clock's frequency as a ratio in lowest terms, so many ticks in so much time, by which ticks and time become each other without rounding building up or 128-bit arithmetic: 400 MHz is 1 tick in 2500 ps, and 480 MHz 3 in 6250.
public readonly struct Rate
{
	private readonly long _ticks;
	private readonly long _time;

	public Rate(long frequency)
	{
		long common = (long)BigInteger.GreatestCommonDivisor(frequency, Time.Second);
		_ticks = frequency / common;
		_time = Time.Second / common;
	}

	//The whole ticks in a time.
	public long Ticks(long time) => _ticks == 1 ? time / _time : time / _time * _ticks + time % _time * _ticks / _time;

	//The ticks it takes for a time to have passed.
	public long TicksToPass(long time)
	{
		long whole = time / _time, rest = time % _time;
		return whole * _ticks + (rest * _ticks + _time - 1) / _time;
	}

	public long Length(long ticks) => _ticks == 1 ? ticks * _time : ticks / _ticks * _time + ticks % _ticks * _time / _ticks;
}
