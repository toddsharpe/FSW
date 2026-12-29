using System;
using System.Collections.Generic;

namespace Synth;

//A USART, asynchronous, of 8 data bits and one stop bit. What it sends is heard a byte at a time as each stop bit ends; what comes in is a waveform, sampled at the baud rate it is set to, so bytes at another speed arrive as the garbage they would.
public sealed class Usart(Machine machine, string name, uint address, bool second, DmaMux mux, int receiveRequest) : Device(machine, name, address), IRequester
{
	private const uint Cr1 = 0x00;
	private const uint Cr2 = 0x04;
	private const uint Cr3 = 0x08;
	private const uint Brr = 0x0C;
	private const uint Rqr = 0x18;
	private const uint Isr = 0x1C;
	private const uint Icr = 0x20;
	private const uint Rdr = 0x24;
	private const uint Tdr = 0x28;
	private const uint Presc = 0x2C;

	private const uint Parity = 1;
	private const uint Framing = 1 << 1;
	private const uint Noise = 1 << 2;
	private const uint Overrun = 1 << 3;
	private const uint Idle = 1 << 4;
	private const uint Received = 1 << 5;
	private const uint Sent = 1 << 6;
	private const uint Room = 1 << 7;

	private static readonly int[] Prescalers = [1, 2, 4, 6, 8, 10, 12, 16, 32, 64, 128, 256];

	//One byte on the line: when its start bit falls, and how long each bit is.
	private readonly record struct Frame(long Start, long Bit, byte Data);

	private readonly uint[] _values = new uint[16];
	private readonly Queue<byte> _sending = new();
	private readonly Queue<uint> _heard = new();
	private readonly LinkedList<Frame> _line = new();
	private uint _flags;
	private bool _shifting;
	private long _lineFree;
	private long _listenFrom;
	private long _listenAt;
	private long _listenStart;
	private int _listen;
	private int _transmit;

	//A byte left the TX pin, when its stop bit ended.
	public event Action<byte> Transmitted;

	private bool On => (_values[Cr1 / 4] & 1) != 0;
	private bool Transmits => On && (_values[Cr1 / 4] & 1 << 3) != 0;
	private bool Receives => On && (_values[Cr1 / 4] & 1 << 2) != 0;
	private int Depth => (_values[Cr1 / 4] & 1 << 29) != 0 ? 16 : 1;

	public long Baud
	{
		get
		{
			long clock = Rcc.UsartClock(second) / Prescalers[Math.Min(_values[Presc / 4] & 15, 11)];
			uint divider = _values[Brr / 4] & 0xFFFF;
			if (divider == 0)
				return 0;
			if ((_values[Cr1 / 4] & 1 << 15) == 0)
				return clock / divider;
			return clock * 2 / (divider & 0xFFF0 | (divider & 7) << 1);
		}
	}

	private long Bit => Baud == 0 ? Time.Second : (Time.Second + Baud / 2) / Baud;

	public override void Reset()
	{
		Array.Clear(_values);
		_sending.Clear();
		_heard.Clear();
		_flags = 0;
		_shifting = false;
		_listen++;
		_transmit++;
	}

	//Sends bytes to the RX pin, one after another, from a time or once the last ones are done: at a baud rate, or at the one the USART is set to. Returns when the last stop bit ends.
	public long Receive(ReadOnlySpan<byte> bytes, long baud = 0, long at = 0)
	{
		long bit = (Time.Second + (baud == 0 ? Baud : baud) / 2) / (baud == 0 ? Baud : baud);
		_lineFree = Math.Max(_lineFree, Math.Max(at, Machine.Now));
		foreach (byte data in bytes)
		{
			_line.AddLast(new Frame(_lineFree, bit, data));
			_lineFree += 10 * bit;
		}
		Listen();
		return _lineFree;
	}

	//The level of the RX pin at a time.
	private bool Line(long time)
	{
		foreach (Frame frame in _line)
		{
			if (time < frame.Start)
				return true;
			long bit = (time - frame.Start) / frame.Bit;
			if (bit < 10)
				return bit == 9 || bit > 0 && (frame.Data >> (int)(bit - 1) & 1) != 0;
		}
		return true;
	}

	//When the RX pin next falls, from a time on, or -1.
	private long Falls(long from)
	{
		foreach (Frame frame in _line)
		{
			if (frame.Start + 10 * frame.Bit <= from)
				continue;
			bool before = true;
			for (int bit = 0; bit < 10; bit++)
			{
				bool level = bit == 9 || bit > 0 && (frame.Data >> bit - 1 & 1) != 0;
				long at = frame.Start + bit * frame.Bit;
				if (before && !level && at >= from)
					return at;
				before = level;
			}
		}
		return -1;
	}

	//Waits for the next start bit, unless it is in the middle of a byte.
	private void Listen()
	{
		if (!Receives || _listenAt > Machine.Now)
			return;
		while (_line.First != null && _line.First.Value.Start + 10 * _line.First.Value.Bit <= Math.Min(_listenFrom, Machine.Now))
			_line.RemoveFirst();
		long start = Falls(_listenFrom);
		if (start < 0)
			return;
		//The stop bit is sampled in its middle, which is when the byte is there.
		_listenStart = start;
		_listenAt = start + 19 * Bit / 2;
		int listen = ++_listen;
		Machine.Schedule(_listenAt, () =>
		{
			if (listen == _listen)
				Take(start);
		});
	}

	private void Take(long start)
	{
		long bit = Bit;
		uint data = 0;
		for (int i = 0; i < 8; i++)
			if (Line(start + (2 * i + 3) * bit / 2))
				data |= 1u << i;
		bool stop = Line(start + 19 * bit / 2);
		if (_heard.Count >= Depth)
			_flags |= Overrun;
		else
		{
			_heard.Enqueue(data);
			if (!stop)
				_flags |= Framing;
		}
		_listenFrom = Machine.Now;
		_listenAt = 0;
		mux.Requested();
		Listen();

		//Idle is a frame's length of quiet after a byte: no other has come since, nor begun.
		long end = start + 10 * bit;
		Machine.Schedule(end + 10 * bit, () =>
		{
			if (Receives && _listenFrom < end && (_listenAt <= Machine.Now || _listenStart >= Machine.Now))
				_flags |= Idle;
		});
	}

	//Moves the next byte into the shifter, when it is free.
	private void Shift()
	{
		if (_shifting || !Transmits || _sending.Count == 0)
			return;
		_shifting = true;
		byte data = _sending.Dequeue();
		_flags &= ~Sent;
		int transmit = _transmit;
		Machine.Schedule(Machine.Now + 10 * Bit, () =>
		{
			if (transmit != _transmit)
				return;
			_shifting = false;
			Transmitted?.Invoke(data);
			Shift();
			if (!_shifting)
				_flags |= Sent;
			mux.Requested();
		});
		mux.Requested();
	}

	//The DMA requests: to take a byte that came in, and to be given one to send.
	public bool Requests(int request)
	{
		if (request == receiveRequest)
			return (_values[Cr3 / 4] & 1 << 6) != 0 && _heard.Count > 0;
		return request == receiveRequest + 1 && (_values[Cr3 / 4] & 1 << 7) != 0 && Transmits && _sending.Count < Depth;
	}

	public override uint Read(uint offset)
	{
		switch (offset)
		{
			case Isr:
				uint value = _flags & (Parity | Framing | Noise | Overrun | Idle | Sent);
				if (!On)
					value |= Sent;
				if (_heard.Count > 0)
					value |= Received;
				if (_sending.Count < Depth)
					value |= Room;
				if (Transmits)
					value |= 1u << 21;
				if (Receives)
					value |= 1u << 22;
				if (Depth > 1 && _sending.Count == 0)
					value |= 1u << 23;
				return value;
			case Rdr:
				return _heard.Count > 0 ? _heard.Dequeue() : 0;
			case Rqr or Icr:
				return 0;
			default:
				return offset < 0x40 ? _values[offset / 4] : 0;
		}
	}

	protected override uint Stored(uint offset) => offset is Rdr or Isr ? 0 : Read(offset);

	public override void Write(uint offset, uint value)
	{
		uint was = offset < 0x40 ? _values[offset / 4] : 0;
		switch (offset)
		{
			case Cr1:
				if ((value & (1 << 12 | 1 << 10 | 1 << 28)) != 0)
					throw new NotModeled($"{Name} frames that are not 8 bits without parity: CR1 is 0x{value:x}");
				if ((was & value & 1) != 0 && ((was ^ value) & (1u << 29 | 1 << 15)) != 0)
					Violate($"{Name} CR1 changes FIFOEN or OVER8 while the USART is on");
				_values[Cr1 / 4] = value;
				if (!On)
				{
					_sending.Clear();
					_heard.Clear();
					_flags = 0;
					_shifting = false;
					_transmit++;
				}
				if (Transmits && ((was & 1) == 0 || (was & 1 << 3) == 0))
				{
					//Turning the transmitter on sends an idle frame first.
					_shifting = true;
					int transmit = ++_transmit;
					Machine.Schedule(Machine.Now + 10 * Bit, () =>
					{
						if (transmit != _transmit)
							return;
						_shifting = false;
						_flags |= Sent;
						Shift();
						mux.Requested();
					});
				}
				if (!Receives)
				{
					_listen++;
					_listenAt = 0;
				}
				else if ((was & 1) == 0 || (was & 1 << 2) == 0)
				{
					_listenFrom = Machine.Now;
					_listenAt = 0;
					Listen();
				}
				mux.Requested();
				return;
			case Cr2:
				if ((value & 0x3000) != 0)
					throw new NotModeled($"{Name} has stop bits other than one: CR2 is 0x{value:x}");
				if (On && ((was ^ value) & 0xF000) != 0)
					Violate($"{Name} CR2 changes while the USART is on");
				_values[Cr2 / 4] = value;
				return;
			case Cr3:
				_values[Cr3 / 4] = value;
				mux.Requested();
				return;
			case Brr or Presc:
				if (On && was != value)
					Violate($"{NameOf(offset)} changes while the USART is on");
				_values[offset / 4] = value;
				return;
			case Rqr:
				if ((value & 1 << 3) != 0)
					_heard.Clear();
				if ((value & 1 << 4) != 0)
					_sending.Clear();
				if ((value & 7) != 0)
					throw new NotModeled($"{Name} is asked for a break, mute or auto baud: RQR is 0x{value:x}");
				return;
			case Icr:
				_flags &= ~(value & (Parity | Framing | Noise | Overrun | Idle | Sent));
				return;
			case Isr or Rdr:
				return;
			case Tdr:
				if (!Transmits)
				{
					Violate($"{Name} is given a byte to send while its transmitter is off");
					return;
				}
				if (_sending.Count >= Depth)
				{
					Violate($"{Name} is given a byte to send with no room for it, which loses one");
					return;
				}
				_sending.Enqueue((byte)value);
				_flags &= ~Sent;
				Shift();
				return;
			default:
				if (offset < 0x40)
					_values[offset / 4] = value;
				return;
		}
	}
}
