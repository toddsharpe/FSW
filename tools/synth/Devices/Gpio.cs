using System;

namespace Synth;

//A port of sixteen pins. The board drives an input with Drive, and hears every change of a pin the port drives.
public sealed class Gpio(Machine machine, string name, uint address, char port) : Device(machine, name, address)
{
	private const uint Moder = 0x00;
	private const uint Otyper = 0x04;
	private const uint Pupdr = 0x0C;
	private const uint Idr = 0x10;
	private const uint Odr = 0x14;
	private const uint Bsrr = 0x18;
	private const uint Lckr = 0x1C;
	private const uint Afrl = 0x20;
	private const uint Afrh = 0x24;

	private readonly uint[] _values = new uint[10];

	//What the board drives onto pins: which ones, and to what.
	private uint _driven;
	private uint _levels;
	private uint _seen;

	public char Port => port;

	//The level of a pin that is an output changed: its number and its level now.
	public event Action<int, bool> Changed;

	public override void Reset()
	{
		Array.Clear(_values);
		_values[Moder / 4] = port switch
		{
			'A' => 0xABFFFFFF,
			'B' => 0xFFFFFEBF,
			_ => 0xFFFFFFFF
		};
		if (port == 'A')
		{
			_values[2] = 0x0C000000;
			_values[Pupdr / 4] = 0x64000000;
		}
		if (port == 'B')
		{
			_values[2] = 0x000000C0;
			_values[Pupdr / 4] = 0x00000100;
		}
		Update();
	}

	//Puts a level on a pin from outside, or with null lets go of it.
	public void Drive(int pin, bool? level)
	{
		uint bit = 1u << pin;
		_driven = level == null ? _driven & ~bit : _driven | bit;
		_levels = level == true ? _levels | bit : _levels & ~bit;
		Update();
	}

	//The mode of a pin: 0 an input, 1 an output, 2 a peripheral's and 3 analog.
	public uint Mode(int pin) => _values[Moder / 4] >> 2 * pin & 3;

	public uint Alternate(int pin) => _values[(pin < 8 ? Afrl : Afrh) / 4] >> 4 * (pin & 7) & 15;

	//The level on a pin: what drives it, or its pull.
	public bool Level(int pin) => (Levels() >> pin & 1) != 0;

	//Which pins are outputs of the port's own that hold a level: an open drain only pulls down.
	private uint Drives()
	{
		uint outputs = 0;
		for (int pin = 0; pin < 16; pin++)
			if (Mode(pin) == 1 && ((_values[Otyper / 4] >> pin & 1) == 0 || (_values[Odr / 4] >> pin & 1) == 0))
				outputs |= 1u << pin;
		return outputs;
	}

	private uint Levels()
	{
		uint pulled = 0;
		for (int pin = 0; pin < 16; pin++)
			if ((_values[Pupdr / 4] >> 2 * pin & 3) == 1)
				pulled |= 1u << pin;
		uint outside = _levels & _driven | pulled & ~_driven;
		uint drives = Drives();
		return _values[Odr / 4] & drives | outside & ~drives;
	}

	private void Update()
	{
		uint outputs = 0;
		for (int pin = 0; pin < 16; pin++)
			if (Mode(pin) == 1)
				outputs |= 1u << pin;
		uint levels = Levels();
		uint changed = (levels ^ _seen) & outputs;
		_seen = levels;
		for (int pin = 0; changed != 0; pin++, changed >>= 1)
			if ((changed & 1) != 0)
				Changed?.Invoke(pin, (levels >> pin & 1) != 0);
	}

	public override uint Read(uint offset)
	{
		switch (offset)
		{
			case Idr:
				//An analog pin's input is off, and reads low.
				uint analog = 0;
				for (int pin = 0; pin < 16; pin++)
					if (Mode(pin) == 3)
						analog |= 1u << pin;
				return Levels() & ~analog;
			case Bsrr:
				return 0;
			default:
				return offset <= Afrh ? _values[offset / 4] : 0;
		}
	}

	public override void Write(uint offset, uint value)
	{
		switch (offset)
		{
			case Idr:
				return;
			case Bsrr:
				_values[Odr / 4] = _values[Odr / 4] & ~(value >> 16) | value & 0xFFFF;
				break;
			case Odr:
				_values[Odr / 4] = value & 0xFFFF;
				break;
			case Lckr:
				throw new NotModeled($"writes {NameOf(offset)}, to lock the port's pins");
			case > Afrh:
				Violate($"writes 0x{value:x} to {Name} at 0x{offset:x}, where it has no register");
				return;
			default:
				_values[offset / 4] = value;
				break;
		}
		Update();
	}
}
