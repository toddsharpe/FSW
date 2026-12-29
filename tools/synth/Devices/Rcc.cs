using System;
using System.Collections.Generic;

namespace Synth;

//The reset and clock controller: the oscillators and PLLs, the clocks made from them, and which devices have theirs on. Each core has its own set of enables, and a device runs when either has it on.
public sealed class Rcc(Machine machine, uint address, bool dual) : Registers(machine, "RCC", address, starts: new()
{
	[Cr] = 1,
	[0x04] = 0x40000000,
	[0x0C] = 0x20000000,
	[Pllckselr] = 0x02020200,
	[Pllcfgr] = 0x01FF0000,
	[0x30] = 0x01010280,
	[0x38] = 0x01010280,
	[0x40] = 0x01010280,
	[Rsr] = 0x00E20000
})
{
	private const uint Cr = 0x00;
	private const uint Cfgr = 0x10;
	private const uint D1cfgr = 0x18;
	private const uint D2cfgr = 0x1C;
	private const uint D3cfgr = 0x20;
	private const uint Pllckselr = 0x28;
	private const uint Pllcfgr = 0x2C;
	private const uint D1ccipr = 0x4C;
	private const uint D2ccip1r = 0x50;
	private const uint D2ccip2r = 0x54;
	private const uint D3ccipr = 0x58;
	private const uint FirstReset = 0x7C;
	private const uint LastReset = 0x9C;
	private const uint Gcr = 0xA0;
	private const uint Rsr = 0xD0;
	private const uint FirstEnable = 0xD4;
	private const uint LastEnable = 0xF4;
	private const uint LastPerCore = 0x120;

	//The fastest system clock at each voltage scale, 0 to 3, in MHz.
	private static readonly int[] Fastest = [480, 400, 300, 200];

	private const long Hsi = 64_000_000;
	private const long Csi = 4_000_000;

	//How long the crystal or the board's clock takes to be steady, and a PLL to lock.
	private const long HseSettle = 100 * Time.Microsecond;
	private const long PllLock = 50 * Time.Microsecond;

	//The enables: by core, then by register from AHB3ENR.
	private readonly uint[][] _enables = [new uint[(LastPerCore - FirstEnable) / 4 + 1], new uint[(LastPerCore - FirstEnable) / 4 + 1]];

	//What either core has on, in the same order.
	private readonly uint[] _either = new uint[(LastPerCore - FirstEnable) / 4 + 1];
	private readonly long[] _ready = new long[32];
	private readonly Dictionary<uint, List<Device>> _gated = [];

	//What the board puts on the HSE's pins, in Hz, or 0 for nothing. Set before the chip runs.
	public long Hse { get; set; }

	public long System { get; private set; } = Hsi;
	public long Core1 { get; private set; } = Hsi;
	public long Bus { get; private set; } = Hsi;
	public long Apb1 { get; private set; } = Hsi;
	public long Apb2 { get; private set; } = Hsi;
	public long Apb4 { get; private set; } = Hsi;

	//A clock's ticks since the chip began, which a change of its speed carries on from.
	private struct Ticks
	{
		private long _count, _from;
		private Rate _rate;
		private bool _set;

		public readonly long At(long time) => _set ? _count + _rate.Ticks(time - _from) : 0;

		public readonly long When(long ticks) => _set ? _from + _rate.Length(ticks - _count) : 0;

		public void Set(long time, long frequency)
		{
			_count = At(time);
			_from = time;
			_rate = new Rate(frequency);
			_set = true;
		}
	}

	private Ticks _timers1, _timers2;

	public long TimerFrequency(bool second) => second ? TimerClock(Values[D2cfgr / 4] >> 8 & 7, Apb2) : TimerClock(Values[D2cfgr / 4] >> 4 & 7, Apb1);

	//How far the clocks of APB1's and APB2's timers have counted.
	//When a timers' clock will have counted so far, or a moment sooner.
	internal long TimerTime(bool second, long ticks) => second ? _timers2.When(ticks) : _timers1.When(ticks);

	//How many times anything changed that the timers' counts go by: their clocks, or what one of them was set to.
	internal int TimerChanges;

	public long TimerTicks(bool second) => second ? _timers2.At(Machine.Now) : _timers1.At(Machine.Now);

	//What the USARTs count bits by: USART1 and 6 choose theirs apart from the rest.
	public long UsartClock(bool second)
	{
		uint choice = Values[D2ccip2r / 4] >> (second ? 3 : 0) & 7;
		return choice switch
		{
			0 => second ? Apb2 : Apb1,
			1 => Pll(2, 16),
			2 => Pll(3, 16),
			3 => Hsi,
			4 => Csi,
			_ => 32_768
		};
	}

	//The clock a device may be given apart from its bus's, chosen in the RCC once for all that take it.
	private long Peripheral => (Values[D1ccipr / 4] >> 28 & 3) switch
	{
		0 => Hsi,
		1 => Csi,
		2 => Hse,
		_ => 0
	};

	//Each device's own clock, 0 when what is chosen for it does not run.
	public long SpiClock(SpiClocks which) => which switch
	{
		SpiClocks.Spi123 => (Values[D2ccip1r / 4] >> 12 & 7) switch
		{
			0 => Pll(1, 16),
			1 => Pll(2, 9),
			2 => Pll(3, 9),
			4 => Peripheral,
			_ => 0
		},
		SpiClocks.Spi45 => (Values[D2ccip1r / 4] >> 16 & 7) switch
		{
			0 => Apb2,
			1 => Pll(2, 16),
			2 => Pll(3, 16),
			3 => Hsi,
			4 => Csi,
			5 => Hse,
			_ => 0
		},
		_ => (Values[D3ccipr / 4] >> 28 & 7) switch
		{
			0 => Apb4,
			1 => Pll(2, 16),
			2 => Pll(3, 16),
			3 => Hsi,
			4 => Csi,
			5 => Hse,
			_ => 0
		}
	};

	public long I2cClock(bool fourth) => (fourth ? Values[D3ccipr / 4] >> 8 & 3 : Values[D2ccip2r / 4] >> 12 & 3) switch
	{
		0 => fourth ? Apb4 : Apb1,
		1 => Pll(3, 24),
		2 => Hsi,
		_ => Csi
	};

	public long AdcClock => (Values[D3ccipr / 4] >> 16 & 3) switch
	{
		0 => Pll(2, 9),
		1 => Pll(3, 24),
		2 => Peripheral,
		_ => 0
	};

	public long QuadspiClock => (Values[D1ccipr / 4] >> 4 & 3) switch
	{
		0 => Bus,
		1 => Pll(1, 16),
		2 => Pll(2, 24),
		_ => Peripheral
	};

	//Has a device run only while a bit of an enable register is set, or any of several.
	public void Gated(Device device, uint register, params int[] bits)
	{
		device.Rcc = this;
		device.Gate = register;
		foreach (int bit in bits)
			device.GateBit |= 1u << bit;
		if (!_gated.TryGetValue(register, out List<Device> devices))
			_gated[register] = devices = [];
		devices.Add(device);
	}

	public bool Enabled(uint register, uint bits) => (_either[(register - FirstEnable) / 4] & bits) != 0;

	public override void Reset()
	{
		base.Reset();
		Array.Clear(_enables[0]);
		Array.Clear(_enables[1]);
		Array.Clear(_either);
		Array.Clear(_ready);
		Update();
	}

	//Which core's enables an access is to: the plain addresses are the ones of the core that asks, and each has a copy at a fixed place too.
	private bool PerCore(uint offset, out int core, out uint register)
	{
		core = Machine.Running?.Index ?? 0;
		register = offset;
		if (offset is >= 0x130 and < 0x190)
		{
			core = 0;
			register = offset - 0x130 + Rsr;
		}
		else if (dual && offset is >= 0x190 and < 0x1F0)
		{
			core = 1;
			register = offset - 0x190 + Rsr;
		}
		return register is >= FirstEnable and <= LastPerCore;
	}

	public override uint Read(uint offset)
	{
		if (PerCore(offset, out int core, out uint register))
			return _enables[core][(register - FirstEnable) / 4];
		switch (register)
		{
			case Cr:
				uint value = Values[Cr / 4] | 3u << 14;
				value |= Ready(value, 0, 2) | Ready(value, 7, 8) | Ready(value, 12, 13) | Ready(value, 16, 17) | Ready(value, 24, 25) | Ready(value, 26, 27) | Ready(value, 28, 29);
				return value | (value & 1 << 2) << 3;
			case Cfgr:
				return Values[Cfgr / 4] & ~0x38u | (Values[Cfgr / 4] & 7) << 3;
			default:
				return Values[register / 4];
		}
	}

	//Notes a reset's cause in the flags a program reads after it.
	public void Caused(uint flag) => Values[Rsr / 4] = flag | 1 << 17;

	private uint Ready(uint value, int on, int ready) => (value >> on & 1) != 0 && Machine.Now >= _ready[on] ? 1u << ready : 0;

	public override void Write(uint offset, uint value)
	{
		if (PerCore(offset, out int core, out uint register))
		{
			uint place = (register - FirstEnable) / 4;
			_enables[core][place] = value;
			_either[place] = _enables[0][place] | _enables[1][place];
			return;
		}
		uint was = Values[register / 4];
		switch (register)
		{
			case Cr:
				Oscillators(was, value);
				return;
			case Rsr:
				if ((value & 1 << 16) != 0)
					Values[Rsr / 4] = 0;
				return;
			case Gcr:
				Values[Gcr / 4] = value;
				if ((value & ~was & 1 << 3) != 0)
					Machine.Chip.Release(Machine);
				return;
			case >= FirstReset and <= LastReset:
				Values[register / 4] = value;
				if (_gated.TryGetValue(register - FirstReset + FirstEnable, out List<Device> devices))
					foreach (Device device in devices)
						if ((value & ~was & device.GateBit) != 0)
							device.Reset();
				return;
			case 0x04 or 0x08 or 0x0C or 0x60 or 0x64 or 0x68 or 0x70 or 0x74 or 0xA8 or D1ccipr or D2ccip1r or D3ccipr:
				Values[register / 4] = value;
				return;
		}
		if (register is Pllckselr or Pllcfgr or 0x30 or 0x34 or 0x38 or 0x3C or 0x40 or 0x44)
			CheckPll(register, was, value);
		Values[register / 4] = value;
		Changed();
	}

	private void Oscillators(uint was, uint value)
	{
		uint status = 1u << 2 | 1 << 5 | 1 << 8 | 1 << 13 | 3 << 14 | 1 << 17 | 1 << 25 | 1 << 27 | 1u << 29;
		value &= ~status;
		foreach (int on in (int[])[0, 7, 12, 16, 24, 26, 28])
			if ((value & ~was & 1u << on) != 0)
				_ready[on] = Machine.Now + (on == 16 ? Hse == 0 ? long.MaxValue / 2 : HseSettle : on >= 24 ? PllLock : 0);

		uint source = Values[Cfgr / 4] & 7;
		int used = source switch
		{
			0 => 0,
			1 => 7,
			2 => 16,
			_ => 24
		};
		if ((value & 1u << used) == 0)
		{
			//The hardware keeps on the clock the cores run from.
			Violate($"RCC CR turns off the clock the cores run from, bit {used}, which the chip does not do");
			value |= 1u << used;
		}
		Values[Cr / 4] = value;
		Changed();
	}

	private void CheckPll(uint register, uint was, uint value)
	{
		if (was == value)
			return;
		uint running = Values[Cr / 4] >> 24;
		uint dividers = register switch
		{
			0x30 => 1,
			0x38 => 4,
			0x40 => 16,
			Pllckselr or Pllcfgr => 0x15,
			_ => 0
		};
		if ((running & dividers) != 0)
			Violate($"{NameOf(register)} is written while a PLL it sets runs");
	}

	private static long Divided(long clock, uint prescaler) => prescaler < 8 ? clock : clock >> (int)(prescaler < 12 ? prescaler - 7 : prescaler - 6);

	private static long ApbDivided(long clock, uint prescaler) => prescaler < 4 ? clock : clock >> (int)(prescaler - 3);

	private long TimerClock(uint prescaler, long apb) => prescaler < 4 ? Bus : (Values[Cfgr / 4] >> 15 & 1) == 0 ? apb * 2 : Math.Min(Bus, apb * 4);

	private long Source(uint source) => source switch
	{
		0 => Hsi >> (int)(Values[Cr / 4] >> 3 & 3),
		1 => Csi,
		_ => Hse
	};

	//A PLL's output: its divider's place in PLLxDIVR is 9 for P, 16 for Q and 24 for R.
	private long Pll(int number, int output)
	{
		uint select = Values[Pllckselr / 4];
		uint source = select & 3;
		uint m = select >> 4 + 8 * (number - 1) & 63;
		if (source == 3 || m == 0 || (Values[Cr / 4] >> 24 + 2 * (number - 1) & 1) == 0)
			return 0;
		uint dividers = Values[(0x30 + 8 * (number - 1)) / 4];
		uint fraction = (Values[Pllcfgr / 4] >> 4 * (number - 1) & 1) != 0 ? Values[(0x34 + 8 * (number - 1)) / 4] >> 3 & 0x1FFF : 0;
		long vco = Source(source) * ((dividers & 0x1FF) * 8192L + 8192 + fraction) / (m * 8192L);
		return vco / ((dividers >> output & 0x7F) + 1);
	}

	private void Update()
	{
		uint source = Values[Cfgr / 4] & 7;
		long system = source switch
		{
			0 or 1 or 2 => Source(source),
			_ => Pll(1, 9)
		};
		if (system == 0)
		{
			Violate("RCC CFGR has the cores run from a clock that is not there");
			return;
		}
		System = system;
		uint d1 = Values[D1cfgr / 4], d2 = Values[D2cfgr / 4];
		Core1 = Divided(System, d1 >> 8 & 15);
		Bus = Divided(Core1, d1 & 15);
		Apb1 = ApbDivided(Bus, d2 >> 4 & 7);
		Apb2 = ApbDivided(Bus, d2 >> 8 & 7);
		Apb4 = ApbDivided(Bus, Values[D3cfgr / 4] >> 4 & 7);
		TimerChanges++;
		_timers1.Set(Machine.Now, TimerFrequency(false));
		_timers2.Set(Machine.Now, TimerFrequency(true));
		foreach (Core core in Machine.Cores)
			core.SetFrequency(core.Index == 0 ? Core1 : Bus);
	}

	//The clocks changed by the program's hand: they must suit the flash as it is set up.
	private void Changed()
	{
		Update();
		int scale = Machine.Device<Pwr>("PWR").Scale;
		if (System > Fastest[scale] * 1_000_000L)
			Violate($"the cores' clock is {System / 1_000_000} MHz, over the {Fastest[scale]} MHz voltage scale {scale} allows");
		Machine.Device<Flash>("Flash").Check(Bus, scale);
	}
}
