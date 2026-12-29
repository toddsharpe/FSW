using System;

namespace Synth;

//One or two ADCs with the registers they share. Each converts an injected sequence of up to four channels, started by software; a channel reads what the board, or the chip's own sensors, puts on it.
public sealed class Adc(Machine machine, string name, uint address, int count, bool sensors) : Device(machine, name, address)
{
	private const uint Isr = 0x00;
	private const uint Ier = 0x04;
	private const uint Cr = 0x08;
	private const uint Cfgr = 0x0C;
	private const uint Smpr1 = 0x14;
	private const uint Pcsel = 0x1C;
	private const uint Jsqr = 0x4C;
	private const uint Jdr1 = 0x80;
	private const uint Common = 0x300;
	private const uint Ccr = Common + 8;

	private const uint Ready = 1;
	private const uint InjectedOne = 1 << 5;
	private const uint InjectedAll = 1 << 6;

	private const uint Enable = 1;
	private const uint Disable = 1 << 1;
	private const uint Start = 1 << 2;
	private const uint InjectedStart = 1 << 3;
	private const uint InjectedStop = 1 << 5;
	private const uint Linear = 1 << 16;
	private const uint Regulator = 1 << 28;
	private const uint PowerDown = 1 << 29;
	private const uint Calibrate = 1u << 31;

	//The datasheet's limits: the converter's clock, and the regulator's start.
	private const long Fastest = 50_000_000;
	private const long RegulatorStart = 10 * Time.Microsecond;

	private static readonly double[] Samples = [1.5, 2.5, 8.5, 16.5, 32.5, 64.5, 387.5, 810.5];
	private static readonly int[] Prescalers = [1, 2, 4, 6, 8, 10, 12, 16, 32, 64, 128, 256];

	private readonly uint[] _values = new uint[0x100];
	private readonly long[] _regulated = new long[count];
	private readonly bool[] _calibrated = new bool[count];
	private readonly int[] _generation = new int[count];

	//What is on each channel's pin, in volts, by the converter, 0 for the first, and the channel.
	public Func<int, int, double> Volts { get; set; } = (_, _) => 0;

	public double Vdda { get; set; } = 3.3;
	public double Vbat { get; set; } = 3.0;
	public double Temperature { get; set; } = 30;

	public override void Reset()
	{
		Array.Clear(_values);
		for (int i = 0; i < count; i++)
		{
			_values[(i * 0x100 + Cr) / 4] = PowerDown;
			_values[(i * 0x100 + Cfgr) / 4] = 1u << 31;
			_regulated[i] = long.MaxValue;
			_calibrated[i] = false;
			_generation[i]++;
		}
	}

	private long Clock
	{
		get
		{
			uint common = _values[Ccr / 4];
			uint mode = common >> 16 & 3;
			return mode == 0 ? Rcc.AdcClock / Prescalers[Math.Min(common >> 18 & 15, 11)] : Rcc.Bus >> (int)mode - 1;
		}
	}

	private long Cycles(double cycles)
	{
		long clock = Clock;
		return clock == 0 ? long.MaxValue / 4 : (long)(cycles * Time.Second / clock);
	}

	public override uint Read(uint offset) => _values[offset / 4];

	public override void Write(uint offset, uint value)
	{
		int index = (int)(offset / 0x100);
		if (index >= count)
		{
			if (offset == Ccr)
			{
				for (int i = 0; i < count; i++)
					if ((_values[(i * 0x100 + Cr) / 4] & (Enable | Calibrate)) != 0)
						Violate($"{Name}'s common CCR changes while a converter it clocks is on");
				_values[Ccr / 4] = value;
			}
			return;
		}
		uint start = (uint)index * 0x100;
		ref uint control = ref _values[(start + Cr) / 4];
		switch (offset - start)
		{
			case Isr:
				_values[offset / 4] &= ~value;
				return;
			case Cr:
				Control(index, start, ref control, value);
				return;
			case Ier when value != 0:
				throw new NotModeled($"{Name} asks for interrupts: IER is 0x{value:x}");
			case Jsqr:
				if ((value >> 7 & 3) != 0)
					throw new NotModeled($"{Name}'s sequence waits for a trigger: JSQR is 0x{value:x}");
				_values[offset / 4] = value;
				return;
			default:
				if ((control & (Start | InjectedStart)) != 0 && offset - start is >= Cfgr and <= Pcsel)
					Violate($"{NameOf(offset)} is written during a conversion");
				_values[offset / 4] = value;
				return;
		}
	}

	private void Control(int index, uint start, ref uint control, uint value)
	{
		uint was = control;
		int generation = ++_generation[index];
		//What software sets and only hardware clears stays.
		control = value & ~(Disable | InjectedStop | 1u << 4) | was & (Enable | InjectedStart | Calibrate) & ~((value & Disable) != 0 ? Enable : 0);
		if ((value & Regulator) != 0 && (was & Regulator) == 0)
			_regulated[index] = Machine.Now + RegulatorStart;
		if ((value & Regulator) == 0)
		{
			_regulated[index] = long.MaxValue;
			if ((value & (Enable | Calibrate)) != 0)
				Violate($"{Name} is turned on or calibrated without its regulator");
		}
		if ((value & PowerDown) != 0 && (value & (Enable | Calibrate)) != 0)
			Violate($"{Name} is turned on or calibrated in deep power down");
		if ((value & (Enable | Calibrate)) != 0 && (was & (Enable | Calibrate)) == 0)
		{
			if (Machine.Now < _regulated[index])
				Violate($"{Name} is turned on or calibrated before its regulator has settled, 10 us after it starts");
			if (Clock > Fastest)
				Violate($"{Name} is clocked at {Clock / 1_000_000} MHz, over its {Fastest / 1_000_000} MHz");
		}
		if ((value & Start) != 0)
			throw new NotModeled($"{Name} starts its regular sequence");

		if ((value & Calibrate) != 0 && (was & Calibrate) == 0)
			Then(index, generation, Cycles((value & Linear) != 0 ? 165_010 : 1280), () =>
			{
				_values[(start + Cr) / 4] &= ~Calibrate;
				_calibrated[index] = true;
			});
		else if ((value & Enable) != 0 && (was & Enable) == 0)
		{
			if (!_calibrated[index])
				Violate($"{Name} is turned on without being calibrated");
			Then(index, generation, Cycles(10), () => _values[(start + Isr) / 4] |= Ready);
		}
		else if ((value & InjectedStart) != 0 && (was & InjectedStart) == 0)
		{
			if ((_values[(start + Isr) / 4] & Ready) == 0 && (was & Enable) == 0)
				Violate($"{Name} starts a sequence before it is on");
			Convert(index, generation, start, 0);
		}
	}

	private void Then(int index, int generation, long time, Action action) => Machine.Schedule(Machine.Now + time, () =>
	{
		if (generation == _generation[index])
			action();
	});

	//Converts one channel of the sequence, then the next.
	private void Convert(int index, int generation, uint start, int place)
	{
		uint sequence = _values[(start + Jsqr) / 4];
		int channel = (int)(sequence >> 9 + 6 * place & 31);
		uint sample = _values[(start + Smpr1 + (channel < 10 ? 0u : 4)) / 4] >> channel % 10 * 3 & 7;
		uint resolution = _values[(start + Cfgr) / 4] >> 2 & 7;
		int bits = resolution switch
		{
			0 => 16,
			1 or 5 => 14,
			2 or 6 => 12,
			3 => 10,
			_ => 8
		};
		if (channel <= 19 && (_values[(start + Pcsel) / 4] >> channel & 1) == 0)
			Violate($"{Name} converts channel {channel} without its bit in PCSEL");
		Then(index, generation, Cycles(Samples[sample] + bits / 2 + 0.5), () =>
		{
			double volts = Channel(index, channel);
			_values[(start + Jdr1) / 4 + place] = (uint)Math.Clamp(Math.Round(volts / Vdda * ((1 << bits) - 1)), 0, (1 << bits) - 1);
			_values[(start + Isr) / 4] |= InjectedOne;
			if (place < (sequence & 3))
			{
				Convert(index, generation, start, place + 1);
				return;
			}
			_values[(start + Isr) / 4] |= InjectedAll;
			_values[(start + Cr) / 4] &= ~InjectedStart;
		});
	}

	//The chip's own sensors are on the last channels of one converter, each once the shared register turns it on.
	private double Channel(int index, int channel)
	{
		if (!sensors || channel < 17)
			return Volts(index, channel);
		uint common = _values[Ccr / 4];
		return channel switch
		{
			17 => (common & 1 << 24) != 0 ? Vbat / 4 : 0,
			18 => (common & 1 << 23) != 0 ? 0.62 + (Temperature - 30) * 0.002 : 0,
			19 => (common & 1 << 22) != 0 ? 1.216 : 0,
			_ => 0
		};
	}
}
