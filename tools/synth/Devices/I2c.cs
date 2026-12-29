using System;
using System.Collections.Generic;

namespace Synth;

//A chip on an I2C bus. It is addressed to read from or to write to, and acknowledges by returning true; then each byte, until the bus stops or starts again.
public interface II2cDevice
{
	byte Address { get; }

	bool Start(bool read);
	bool Write(byte value);
	byte Read();
	void Stop();
}

//An I2C as the master of its bus, with 7-bit addresses.
public sealed class I2c(Machine machine, string name, uint address, bool fourth) : Device(machine, name, address)
{
	private const uint Cr1 = 0x00;
	private const uint Cr2 = 0x04;
	private const uint Timingr = 0x10;
	private const uint Isr = 0x18;
	private const uint Icr = 0x1C;
	private const uint Rxdr = 0x24;
	private const uint Txdr = 0x28;

	private const uint Empty = 1;
	private const uint Wants = 1 << 1;
	private const uint Full = 1 << 2;
	private const uint Refused = 1 << 4;
	private const uint Stopped = 1 << 5;
	private const uint Complete = 1 << 6;
	private const uint Busy = 1 << 15;

	private const uint Reads = 1 << 10;
	private const uint Starts = 1 << 13;
	private const uint Stops = 1 << 14;
	private const uint Reloads = 1 << 24;
	private const uint Ends = 1 << 25;

	private readonly uint[] _values = new uint[16];
	private readonly Dictionary<int, II2cDevice> _devices = [];
	private uint _flags;
	private II2cDevice _addressed;
	private int _left;
	private byte _held;
	private int _generation;

	public void Attach(II2cDevice device) => _devices.Add(device.Address, device);

	private bool On => (_values[Cr1 / 4] & 1) != 0;

	//How long a bit takes, by the timing register: the clock's low and its high, each a little longer than it says for the edges to be seen.
	private long Bit
	{
		get
		{
			uint timing = _values[Timingr / 4];
			long clock = Rcc.I2cClock(fourth);
			long step = (timing >> 28) + 1;
			return (((timing & 0xFF) + 1 + (timing >> 8 & 0xFF) + 1) * step + 6) * Time.Second / clock;
		}
	}

	//The speed the bus runs at, in Hz.
	public long Speed => Time.Second / Bit;

	public override void Reset()
	{
		Array.Clear(_values);
		Idle();
	}

	private void Idle()
	{
		_flags = Empty;
		_addressed = null;
		_generation++;
	}

	private void After(int bits, Action then)
	{
		int generation = _generation;
		Machine.Schedule(Machine.Now + bits * Bit, () =>
		{
			if (generation == _generation)
				then();
		});
	}

	private void Begin()
	{
		uint control = _values[Cr2 / 4];
		if ((control & 1 << 11) != 0)
			throw new NotModeled($"{Name} has a 10-bit address");
		bool read = (control & Reads) != 0;
		int to = (int)(control >> 1 & 0x7F);
		_left = (int)(control >> 16 & 0xFF);
		_flags = _flags & ~(Complete | Wants) | Busy;
		//A start and nine bits: the address, the direction and the answer.
		After(10, () =>
		{
			_values[Cr2 / 4] &= ~Starts;
			_addressed = _devices.GetValueOrDefault(to);
			if (_addressed == null || !_addressed.Start(read))
			{
				_addressed = null;
				_flags |= Refused;
				Stop();
				return;
			}
			if (read)
				Take();
			else
				Ask();
		});
	}

	//After a byte, or the address, of a write: wants the next, or ends.
	private void Ask()
	{
		if (_left > 0)
			_flags |= Wants | Empty;
		else
			End();
	}

	private void Send(byte value)
	{
		_flags &= ~(Wants | Empty);
		_left--;
		After(9, () =>
		{
			_flags |= Empty;
			if (_addressed.Write(value))
				Ask();
			else
			{
				_flags |= Refused;
				Stop();
			}
		});
	}

	private void Take()
	{
		if (_left == 0)
		{
			End();
			return;
		}
		_left--;
		After(9, () =>
		{
			_held = _addressed.Read();
			_flags |= Full;
			if (_left == 0)
				End();
		});
	}

	private void End()
	{
		uint control = _values[Cr2 / 4];
		if ((control & Reloads) != 0)
			throw new NotModeled($"{Name} reloads its count, for more than 255 bytes");
		if ((control & Ends) != 0)
			Stop();
		else
			//The clock is held low until a stop or another start.
			_flags |= Complete;
	}

	private void Stop() => After(2, () =>
	{
		_addressed?.Stop();
		_addressed = null;
		_flags = _flags & ~(Busy | Wants | Complete) | Stopped | Empty;
		_values[Cr2 / 4] &= ~Stops;
	});

	public override uint Read(uint offset)
	{
		switch (offset)
		{
			case Isr:
				return _flags;
			case Rxdr:
				if ((_flags & Full) == 0)
					Violate($"{Name} RXDR is read with nothing there");
				else
				{
					_flags &= ~Full;
					if (_left > 0)
						Take();
				}
				return _held;
			case Icr:
				return 0;
			default:
				return offset < 0x40 ? _values[offset / 4] : 0;
		}
	}

	public override void Write(uint offset, uint value)
	{
		switch (offset)
		{
			case Cr1:
				if ((value & 0xC0FE) != 0)
					throw new NotModeled($"{Name} asks for interrupts or DMA: CR1 is 0x{value:x}");
				bool was = On;
				_values[Cr1 / 4] = value;
				if (was && !On)
				{
					//Turned off, it lets go of the bus and forgets where it was.
					_addressed?.Stop();
					Idle();
					_values[Cr2 / 4] &= ~(Starts | Stops);
				}
				return;
			case Cr2:
				if (!On)
				{
					Violate($"{Name} CR2 is written while the I2C is off");
					return;
				}
				if ((_values[Cr2 / 4] & Starts) != 0)
					Violate($"{Name} CR2 is written while a start is on its way");
				_values[Cr2 / 4] = value;
				if ((value & Starts) != 0)
					Begin();
				else if ((value & Stops) != 0)
					Stop();
				return;
			case Timingr:
				if (On)
					Violate($"{Name} TIMINGR changes while the I2C is on");
				_values[Timingr / 4] = value;
				return;
			case Icr:
				_flags &= ~(value & 0x3F38);
				return;
			case Txdr:
				if ((_flags & Wants) == 0)
					Violate($"{Name} TXDR is written when no byte is wanted");
				else
					Send((byte)value);
				return;
			case Isr or Rxdr:
				return;
			default:
				if (offset < 0x40)
					_values[offset / 4] = value;
				return;
		}
	}
}
