using System;

namespace Synth;

//What a timer's trigger inputs come from, ITR0 to ITR3 by name; whether it counts 32 bits, whether its clock is APB2's, and whether it is an advanced one, whose outputs have a master switch.
public sealed record TimerWiring(string[] Triggers, bool Wide, bool Second, bool Advanced = false);

//A timer, counting up: by its own clock, or by another's updates, as one timer carries into the next. Its count is worked out when it is asked for, from how many counts it has had. Its channels compare, for PWM.
public sealed class Timer(Machine machine, string name, uint address, TimerWiring wiring) : Device(machine, name, address)
{
	private const uint Cr1 = 0x00;
	private const uint Cr2 = 0x04;
	private const uint Smcr = 0x08;
	private const uint Dier = 0x0C;
	private const uint Sr = 0x10;
	private const uint Egr = 0x14;
	private const uint Ccmr1 = 0x18;
	private const uint Ccer = 0x20;
	private const uint Cnt = 0x24;
	private const uint Psc = 0x28;
	private const uint Arr = 0x2C;
	private const uint Rcr = 0x30;
	private const uint Ccr1 = 0x34;
	private const uint Bdtr = 0x44;

	private const uint Preloads = 1 << 7;

	//What the counter goes by now. A new prescaler, and a new top or compare where preloading is on, waits for the next update.
	private struct Settings
	{
		public uint Prescaler, Top;
		public uint Compare1, Compare2, Compare3, Compare4;

		public readonly uint Compare(int channel) => channel switch
		{
			0 => Compare1,
			1 => Compare2,
			2 => Compare3,
			_ => Compare4
		};
	}

	private readonly uint[] _values = new uint[0x100];
	private Settings _now;
	private long _count;
	private long _updates;
	private long _source;
	private long _part;

	//Whether some of what was written waits for the next update, and the timer it counts the updates of.
	private bool _waiting;
	private Timer _master;

	//Until when its count stays as it is, for one that counts another's updates, and the TimerChanges that was found at.
	private long _steady;
	private int _changes;

	private bool Counting => (_values[Cr1 / 4] & 1) != 0;

	public override void Reset()
	{
		Array.Clear(_values);
		_values[Arr / 4] = wiring.Wide ? 0xFFFFFFFF : 0xFFFF;
		_count = _updates = _part = 0;
		_now = Written;
		_waiting = false;
		_master = null;
		_steady = 0;
		Rcc.TimerChanges++;
		_source = Source();
	}

	private Settings Written => new()
	{
		Prescaler = _values[Psc / 4],
		Top = _values[Arr / 4],
		Compare1 = _values[Ccr1 / 4],
		Compare2 = _values[Ccr1 / 4 + 1],
		Compare3 = _values[Ccr1 / 4 + 2],
		Compare4 = _values[Ccr1 / 4 + 3]
	};

	private uint Mode(int channel) => _values[Ccmr1 / 4 + channel / 2] >> 8 * (channel % 2);

	//The timer whose updates it counts, when it is a slave clocked by one of its triggers.
	private Timer Master()
	{
		uint smcr = _values[Smcr / 4];
		if ((smcr & 7) != 7 || (smcr & 1 << 16) != 0)
			return null;
		uint trigger = smcr >> 4 & 7 | (smcr >> 20 & 3) << 3;
		string from = trigger < 4 ? wiring.Triggers[trigger] : null;
		return from == null || !Machine.Devices.TryGetValue(from, out Device device) ? throw new NotModeled($"{Name} counts by trigger {trigger}, which Synth has no source for") : (Timer)device;
	}

	//What its counts come from, counted since the chip began: ticks of its clock, or the updates of the timer that drives it.
	private long Source()
	{
		if (_master == null)
			return Rcc.TimerTicks(wiring.Second);
		return (_master._values[Cr2 / 4] >> 4 & 7) == 2 ? _master.Updates : 0;
	}

	public long Updates
	{
		get
		{
			Settle();
			return _updates;
		}
	}

	//How long a channel's PWM is, and how long of that its pin is high, both 0 for a channel that is off.
	public (long Period, long High) Pulse(int channel)
	{
		Settle();
		uint mode = Mode(channel);
		bool on = Counting && (_values[Ccer / 4] >> 4 * channel & 1) != 0 && (!wiring.Advanced || (_values[Bdtr / 4] & 1 << 15) != 0);
		if (!on || (mode & 3) != 0 || (mode >> 4 & 7) != 6)
			return (0, 0);
		long Long(long counts) => (long)((Int128)counts * (_now.Prescaler + 1) * Time.Second / Rcc.TimerFrequency(wiring.Second));
		return (Long((long)_now.Top + 1), Long(Math.Min(_now.Compare(channel), (long)_now.Top + 1)));
	}

	//Brings the count up to now.
	private void Settle()
	{
		long source = Source();
		long passed = source - _source;
		//The cores take turns, so one may look from a little before where the other last did: what was counted then stays counted.
		if (passed <= 0)
			return;
		_source = source;
		if (!Counting || _now.Top == 0)
			return;
		long left = _part + passed;
		if (_waiting)
		{
			//The old settings hold until the update that brings the new ones in.
			long until = ((long)_now.Top + 1 - _count) * (_now.Prescaler + 1);
			if (left < until)
			{
				_count += left / (_now.Prescaler + 1);
				_part = left % (_now.Prescaler + 1);
				return;
			}
			left -= until;
			_count = 0;
			Updated(1);
			_now = Written;
			_waiting = false;
			if (_now.Top == 0)
				return;
		}
		long total = _count + left;
		if (_now.Prescaler != 0)
		{
			total = _count + left / (_now.Prescaler + 1);
			_part = left % (_now.Prescaler + 1);
		}
		else
			_part = 0;
		if (total <= _now.Top)
		{
			_count = total;
			return;
		}
		_count = total % ((long)_now.Top + 1);
		Updated(total / ((long)_now.Top + 1));
	}

	private void Updated(long times)
	{
		_updates += times;
		if (times > 0 && (_values[Cr1 / 4] & 2) == 0)
			_values[Sr / 4] |= 1;
	}

	//A time before its next update, or 0 where that is not known.
	private long NextUpdate()
	{
		if (_master != null)
			return _master.NextUpdate();
		if (_waiting || !Counting || _now.Top == 0)
			return 0;
		return Rcc.TimerTime(wiring.Second, _source + ((long)_now.Top + 1 - _count) * (_now.Prescaler + 1) - _part);
	}

	public override uint Read(uint offset)
	{
		if (offset == Cnt && _master != null)
		{
			if (Machine.Now >= _steady || _changes != Rcc.TimerChanges)
			{
				Settle();
				_steady = _master.NextUpdate();
				_changes = Rcc.TimerChanges;
			}
			return (uint)_count;
		}
		Settle();
		return offset switch
		{
			Cnt => (uint)_count,
			Egr => 0,
			_ => _values[offset / 4]
		};
	}

	public override void Write(uint offset, uint value)
	{
		Settle();
		Rcc.TimerChanges++;
		switch (offset)
		{
			case Cr1:
				if ((value & 0x78) != 0)
					throw new NotModeled($"{Name} counts down, both ways or once: CR1 is 0x{value:x}");
				_values[Cr1 / 4] = value;
				break;
			case Smcr:
				if ((value & 7) is not (0 or 7))
					throw new NotModeled($"{Name} is a slave in mode {value & 7}: SMCR is 0x{value:x}");
				_values[Smcr / 4] = value;
				_master = Master();
				_source = Source();
				break;
			case Dier when (value & 0x7FFF) != 0:
				throw new NotModeled($"{Name} asks for interrupts or DMA: DIER is 0x{value:x}");
			case Sr:
				_values[Sr / 4] &= value;
				break;
			case Egr:
				if ((value & 1) != 0)
				{
					_count = _part = 0;
					_now = Written;
					_waiting = false;
					Updated(1);
				}
				break;
			case Cnt:
				_count = wiring.Wide ? value : value & 0xFFFF;
				break;
			case Psc:
				_values[Psc / 4] = value & 0xFFFF;
				_waiting = true;
				break;
			case Arr:
				_values[Arr / 4] = wiring.Wide ? value : value & 0xFFFF;
				if ((_values[Cr1 / 4] & Preloads) == 0)
					_now.Top = _values[Arr / 4];
				else
					_waiting = true;
				break;
			case Rcr when value != 0:
				throw new NotModeled($"{Name} repeats before it updates: RCR is 0x{value:x}");
			case >= Ccr1 and <= Ccr1 + 12:
				_values[offset / 4] = wiring.Wide ? value : value & 0xFFFF;
				int channel = (int)(offset - Ccr1) / 4;
				if ((Mode(channel) & 8) == 0)
					Compares(channel, _values[offset / 4]);
				else
					_waiting = true;
				break;
			default:
				_values[offset / 4] = value;
				break;
		}
	}

	private void Compares(int channel, uint value)
	{
		switch (channel)
		{
			case 0:
				_now.Compare1 = value;
				break;
			case 1:
				_now.Compare2 = value;
				break;
			case 2:
				_now.Compare3 = value;
				break;
			default:
				_now.Compare4 = value;
				break;
		}
	}
}
