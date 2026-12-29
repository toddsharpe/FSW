using System;
using System.Collections.Generic;

namespace Synth;

//A chip on an SPI bus: told when it is selected and when it is let go, and trading a byte for each it is given while it is.
public interface ISpiDevice
{
	void Select();
	byte Exchange(byte sent);
	void Deselect();
}

//An SPI as the master of its bus, full duplex, with 8-bit frames. Its devices are each selected by a pin of a port.
public sealed class Spi(Machine machine, string name, uint address, SpiWiring wiring, DmaMux mux) : Device(machine, name, address), IRequester
{
	private const uint Cr1 = 0x00;
	private const uint Cr2 = 0x04;
	private const uint Cfg1 = 0x08;
	private const uint Cfg2 = 0x0C;
	private const uint Ier = 0x10;
	private const uint Sr = 0x14;
	private const uint Ifcr = 0x18;
	private const uint Txdr = 0x20;
	private const uint Rxdr = 0x30;

	private const uint Enabled = 1;
	private const uint Started = 1 << 9;
	private const uint SelectHeld = 1 << 12;

	private const uint EndOfTransfer = 1 << 3;
	private const uint AllSent = 1 << 4;
	private const uint Overrun = 1 << 6;
	private const uint ModeFault = 1 << 9;

	private readonly uint[] _values = new uint[24];
	private readonly Queue<byte> _sending = new();
	private readonly Queue<byte> _received = new();
	private readonly List<(ISpiDevice Device, Gpio Port, int Pin, bool Low)> _devices = [];
	private ISpiDevice _selected;
	private uint _flags;
	private int _pushed, _clocked;
	private bool _shifting;
	private int _generation;

	private int Length => (int)(_values[Cr2 / 4] & 0xFFFF);
	private bool On => (_values[Cr1 / 4] & Enabled) != 0;
	private bool Running => On && (_values[Cr1 / 4] & Started) != 0;
	private int Threshold => (int)(_values[Cfg1 / 4] >> 5 & 15) + 1;

	//The clock it makes, in Hz.
	public long Clock => Rcc.SpiClock(wiring.Clock) >> (int)(_values[Cfg1 / 4] >> 28 & 7) + 1;

	//The clock's idle level, and the edge data is taken on.
	public bool Polarity => (_values[Cfg2 / 4] & 1 << 25) != 0;
	public bool Phase => (_values[Cfg2 / 4] & 1 << 24) != 0;

	//Puts a device on the bus, selected by a pin, which is low while it is unless said otherwise.
	public void Attach(ISpiDevice device, Gpio port, int pin, bool low = true)
	{
		_devices.Add((device, port, pin, low));
		port.Changed += (changed, level) =>
		{
			if (changed != pin)
				return;
			if (level != low)
			{
				if (_selected != null && _selected != device)
					Violate($"{Name} has two devices selected at once");
				_selected = device;
				device.Select();
			}
			else if (_selected == device)
			{
				if (_shifting)
					Violate($"{Name}'s device is let go in the middle of a byte");
				_selected = null;
				device.Deselect();
			}
		};
	}

	public override void Reset()
	{
		Array.Clear(_values);
		_values[Cfg1 / 4] = 0x00070007;
		Clear();
		_flags = 0;
	}

	private void Clear()
	{
		_sending.Clear();
		_received.Clear();
		_pushed = _clocked = 0;
		_shifting = false;
		_generation++;
	}

	private bool Room => On && _sending.Count + Threshold <= wiring.Fifo && (Length == 0 || _pushed < Length);

	public bool Requests(int request) => request == wiring.Request
		? (_values[Cfg1 / 4] & 1 << 14) != 0 && _received.Count >= Threshold
		: request == wiring.Request + 1 && (_values[Cfg1 / 4] & 1 << 15) != 0 && Room;

	//Clocks the next byte, once the transfer is started and there is one.
	private void Shift()
	{
		if (_shifting || !Running || _sending.Count == 0 || Length != 0 && _clocked >= Length)
			return;
		if ((_values[Cfg2 / 4] & 1 << 22) == 0)
			throw new NotModeled($"{Name} is started as a slave");
		long clock = Clock;
		if (clock == 0)
			return;
		_shifting = true;
		byte sent = _sending.Dequeue();
		int generation = _generation;
		Machine.Schedule(Machine.Now + 8 * Time.Second / clock, () =>
		{
			if (generation != _generation)
				return;
			_shifting = false;
			_clocked++;
			//Nothing drives the line of a bus with no device selected, and it is taken to be pulled up.
			byte back = _selected?.Exchange(sent) ?? 0xFF;
			if (_received.Count >= wiring.Fifo)
				_flags |= Overrun;
			else
				_received.Enqueue(back);
			if (Length != 0 && _clocked == Length)
			{
				_flags |= EndOfTransfer;
				_values[Cr1 / 4] &= ~Started;
			}
			Shift();
			mux?.Requested();
		});
		mux?.Requested();
	}

	public override uint Read(uint offset) => ReadPart(offset, 0, 4);

	public override uint ReadPart(uint offset, int at, int size)
	{
		switch (offset)
		{
			case Sr:
				uint value = _flags;
				if (_received.Count >= Threshold)
					value |= 1;
				if (Room)
					value |= 1 << 1;
				if ((value & 3) == 3)
					value |= 1 << 2;
				if (Length != 0 && _pushed >= Length)
					value |= AllSent;
				if (!_shifting && _sending.Count == 0)
					value |= 1 << 12;
				value |= (uint)(_received.Count & 3) << 13 | (_received.Count >= 4 ? 1u << 15 : 0) | (uint)Math.Max(Length - _clocked, 0) << 16;
				return value >> at * 8 & uint.MaxValue >> 32 - size * 8;
			case Rxdr:
				if (_received.Count < size)
					Violate($"{Name} RXDR is read for {size} bytes with {_received.Count} there");
				uint taken = 0;
				for (int i = 0; i < size && _received.Count > 0; i++)
					taken |= (uint)_received.Dequeue() << 8 * i;
				mux?.Requested();
				return taken;
			case Ifcr or Txdr:
				return 0;
			default:
				return offset < 0x60 ? _values[offset / 4] >> at * 8 & uint.MaxValue >> 32 - size * 8 : 0;
		}
	}

	protected override uint Stored(uint offset) => offset < 0x60 ? _values[offset / 4] : 0;

	public override void WritePart(uint offset, uint value, int at, int size)
	{
		if (offset == Txdr)
			Push(value, size);
		else
			base.WritePart(offset, value, at, size);
	}

	private void Push(uint value, int size)
	{
		if (!On)
		{
			Violate($"{Name} TXDR is written while the SPI is off");
			return;
		}
		for (int i = 0; i < size; i++)
		{
			if (_sending.Count >= wiring.Fifo || Length != 0 && _pushed >= Length)
			{
				Violate($"{Name} TXDR is written with no room, or past the transfer's end");
				return;
			}
			_sending.Enqueue((byte)(value >> 8 * i));
			_pushed++;
		}
		Shift();
	}

	public override void Write(uint offset, uint value)
	{
		uint was = offset < 0x60 ? _values[offset / 4] : 0;
		switch (offset)
		{
			case Cr1:
				if ((value & Enabled) == 0)
				{
					//Turned off, it empties its FIFOs and forgets the transfer.
					_values[Cr1 / 4] = value & ~Started;
					Clear();
					return;
				}
				_values[Cr1 / 4] = value | was & Started;
				if ((was & Enabled) == 0)
				{
					Clear();
					if ((_values[Cfg2 / 4] & (1 << 26 | 1 << 22)) == (1 << 26 | 1 << 22) && (value & SelectHeld) == 0)
					{
						_flags |= ModeFault;
						Violate($"{Name} is turned on as the master with SSI low, which is a mode fault");
					}
				}
				if ((value & 1 << 10) != 0)
					throw new NotModeled($"{Name} is suspended");
				Shift();
				mux?.Requested();
				return;
			case Cr2:
				if (Running)
					Violate($"{Name} CR2 changes during a transfer");
				_values[Cr2 / 4] = value & 0xFFFF;
				return;
			case Cfg1 or Cfg2:
				//The DMA enables may change while it is on; the rest may not.
				if (On && ((was ^ value) & (offset == Cfg1 ? ~0xC000u : uint.MaxValue)) != 0)
					Violate($"{NameOf(offset)} changes while the SPI is on");
				if (offset == Cfg1 && (value & 31) != 7)
					throw new NotModeled($"{Name} has frames that are not 8 bits: CFG1 is 0x{value:x}");
				if (offset == Cfg2 && (value & 3 << 17 | value & 1 << 23) != 0)
					throw new NotModeled($"{Name} is not full duplex with the highest bit first: CFG2 is 0x{value:x}");
				_values[offset / 4] = value;
				mux?.Requested();
				return;
			case Ier when value != 0:
				throw new NotModeled($"{Name} asks for interrupts: IER is 0x{value:x}");
			case Ifcr:
				_flags &= ~(value & 0xFF8);
				return;
			case Txdr:
				Push(value, 4);
				return;
			case Sr or Rxdr:
				return;
			default:
				if (offset < 0x60)
					_values[offset / 4] = value;
				return;
		}
	}
}

//How an SPI is wired in the chip: which kernel clock it has, how many bytes its FIFOs hold, and its first DMA request, to receive, or 0 for one DMAMUX1 does not serve.
public sealed record SpiWiring(SpiClocks Clock, int Fifo, int Request);

public enum SpiClocks
{
	Spi123,
	Spi45,
	Spi6
}
