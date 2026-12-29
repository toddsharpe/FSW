using System;

namespace Synth;

//An Ethernet PHY on the board, as the MAC's management bus reaches it.
public interface IPhy
{
	int Address { get; }

	//Whether its link is up, as the MAC's frames find it.
	bool Linked { get; }
	uint Megabits { get; }

	ushort Read(int register);
	void Write(int register, ushort value);
}

//A LAN8742A: resets, negotiates 100 Mb/s full duplex with whatever its cable goes to, and says so.
public sealed class Lan8742(Machine machine, int address = 0) : IPhy
{
	private const int Control = 0;
	private const int Status = 1;
	private const int Id1 = 2;
	private const int Id2 = 3;
	private const int Advertise = 4;
	private const int Partner = 5;
	private const int Special = 31;

	private readonly ushort[] _values = StartValues();
	private long _resetUntil;
	private long _linkedAt;
	private bool _plugged = true;

	public int Address => address;

	//How long a link takes to come up.
	public long Negotiation { get; set; } = 100 * Time.Millisecond;

	//Whether the cable is in.
	public bool Plugged
	{
		get => _plugged;
		set
		{
			if (value && !_plugged)
				_linkedAt = machine.Now + Negotiation;
			_plugged = value;
		}
	}

	public bool Linked => _plugged && machine.Now >= _linkedAt && (_values[Control] & 1 << 11) == 0;
	public uint Megabits => 100;

	private static ushort[] StartValues()
	{
		ushort[] values = new ushort[32];
		values[Control] = 0x3000;
		values[Id1] = 0x0007;
		values[Id2] = 0xC131;
		values[Advertise] = 0x01E1;
		values[Partner] = 0xCDE1;
		return values;
	}

	public ushort Read(int register) => register switch
	{
		Control => (ushort)(_values[Control] | (machine.Now < _resetUntil ? 1 << 15 : 0)),
		Status => (ushort)(0x7809 | (Linked ? 0x24 : 0)),
		Special => (ushort)(0x0040 | (Linked ? 0x1018 : 0)),
		_ => _values[register]
	};

	public void Write(int register, ushort value)
	{
		switch (register)
		{
			case Control:
				if ((value & 1 << 15) != 0)
				{
					StartValues().CopyTo(_values, 0);
					_resetUntil = machine.Now + 500 * Time.Microsecond;
					_linkedAt = _resetUntil + Negotiation;
					return;
				}
				if ((value & 1 << 14) != 0)
					throw new NotModeled("the PHY is put in loopback");
				if ((value & 1 << 9) != 0 || (_values[Control] & 1 << 11) != 0 && (value & 1 << 11) == 0)
					_linkedAt = Math.Max(_linkedAt, machine.Now + Negotiation);
				_values[Control] = (ushort)(value & ~(1 << 9));
				return;
			case Status or Id1 or Id2 or Partner or Special:
				return;
			default:
				_values[register] = value;
				return;
		}
	}
}
