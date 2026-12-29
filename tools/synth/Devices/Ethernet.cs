using System;
using System.Collections.Generic;

namespace Synth;

//The Ethernet MAC with its DMA. Frames go between the descriptor rings in memory and the wire at the link's speed; the board has a PHY on its management bus and a wire on the other side of it.
public sealed class Ethernet(Machine machine, uint address) : Device(machine, "ETH", address, 0x1400)
{
	private const uint Maccr = 0x000;
	private const uint Macpfr = 0x008;
	private const uint Macht0r = 0x010;
	private const uint Macht1r = 0x014;
	private const uint Macmdioar = 0x200;
	private const uint Macmdiodr = 0x204;
	private const uint Maca0hr = 0x300;
	private const uint Maca0lr = 0x304;
	private const uint Mactscr = 0xB00;
	private const uint Macssir = 0xB04;
	private const uint Macstsr = 0xB08;
	private const uint Macstnr = 0xB0C;
	private const uint Macstsur = 0xB10;
	private const uint Macstnur = 0xB14;
	private const uint Mactsar = 0xB18;
	private const uint Mtltxqomr = 0xD00;
	private const uint Mtlrxqmpocr = 0xD34;
	private const uint Dmamr = 0x1000;
	private const uint Dmaccr = 0x1100;
	private const uint Dmactxcr = 0x1104;
	private const uint Dmacrxcr = 0x1108;
	private const uint Dmactxdlar = 0x1114;
	private const uint Dmacrxdlar = 0x111C;
	private const uint Dmactxdtpr = 0x1120;
	private const uint Dmacrxdtpr = 0x1128;
	private const uint Dmactxrlr = 0x112C;
	private const uint Dmacrxrlr = 0x1130;
	private const uint Dmacsr = 0x1160;

	private const uint TransmitDone = 1;
	private const uint TransmitStarved = 1 << 2;
	private const uint ReceiveDone = 1 << 6;
	private const uint ReceiveStarved = 1 << 7;
	private const uint BusError = 1 << 12;

	private const uint Own = 1u << 31;
	private const uint Context = 1 << 30;
	private const uint First = 1 << 29;
	private const uint Last = 1 << 28;

	//What the receive FIFO holds while the ring has no room.
	private const int FifoSize = 2048;

	private readonly uint[] _values = new uint[0x500];
	private readonly Queue<(byte[] Frame, long Clock)> _fifo = new();
	private int _fifoBytes;
	private uint _sendAt, _receiveAt;
	private bool _sending, _receiveStopped;
	private long? _stamp;
	private long _wireIn;
	private bool _managing;
	private int _generation;
	private long _clockFrom;
	private Int128 _clockNanoseconds, _accumulator;

	public IPhy Phy { get; set; }

	//A frame left for the wire: its bytes, without the checksum the wire ends it with, and when its first bit went.
	public event Action<byte[], long> Sent;

	public long FramesSent { get; private set; }
	public long FramesReceived { get; private set; }

	//Frames that came to the MAC and it did not keep: the receiver off, the ring and the FIFO full, or an address it does not listen to.
	public long FramesIgnored { get; private set; }
	public long FramesFiltered { get; private set; }

	private bool Clocks => Rcc.Enabled(Gate, 1 << 15) && Rcc.Enabled(Gate, 1 << 16) && Rcc.Enabled(Gate, 1 << 17);
	private bool Transmits => (_values[Maccr / 4] & 2) != 0 && (_values[Mtltxqomr / 4] >> 2 & 3) == 2;
	private bool Receives => (_values[Maccr / 4] & 1) != 0;

	public override void Reset()
	{
		Array.Clear(_values);
		_values[Maccr / 4] = 0x8000;
		_values[Maca0hr / 4] = 0x8000FFFF;
		_values[Maca0lr / 4] = 0xFFFFFFFF;
		_fifo.Clear();
		_fifoBytes = 0;
		_sending = _receiveStopped = _managing = false;
		_stamp = null;
		_sendAt = _receiveAt = 0;
		_generation++;
		_clockFrom = Machine.Now;
		_clockNanoseconds = _accumulator = 0;
	}

	private long WireTime(int length) => (Math.Max(length, 60) + 4 + 8 + 12) * 8 * Time.Second / ((Phy?.Megabits ?? 100) * 1_000_000L);

	//Puts a frame on the wire toward the MAC, after any already on it: its bytes without the checksum. It is short of the smallest frame's length no longer when it gets there.
	public void Receive(byte[] frame, long at = 0)
	{
		byte[] whole = Padded(frame);
		long start = Math.Max(Math.Max(at, Machine.Now), _wireIn);
		_wireIn = start + WireTime(frame.Length);
		Machine.Schedule(_wireIn, () => Arrive(whole, start));
	}

	private static byte[] Padded(byte[] frame)
	{
		byte[] whole = new byte[Math.Max(frame.Length, 60)];
		frame.CopyTo(whole, 0);
		return whole;
	}

	private void Arrive(byte[] frame, long time)
	{
		if (!Clocked || !Receives || Phy?.Linked != true)
		{
			FramesIgnored++;
			return;
		}
		if (!Wanted(frame))
		{
			FramesFiltered++;
			return;
		}
		if (_fifoBytes + frame.Length > FifoSize)
		{
			FramesIgnored++;
			_values[Mtlrxqmpocr / 4] = Math.Min(_values[Mtlrxqmpocr / 4] + 1, 0x7FF);
			return;
		}
		_fifo.Enqueue((frame, Clock(time)));
		_fifoBytes += frame.Length;
		Store();
	}

	//The filter: this station's own address, broadcast, and the groups the hash table has.
	private bool Wanted(byte[] frame)
	{
		uint filter = _values[Macpfr / 4];
		if ((filter & (1u << 31 | 1)) != 0)
			return true;
		if ((frame[0] & 1) == 0)
		{
			uint low = _values[Maca0lr / 4], high = _values[Maca0hr / 4];
			bool own = frame[0] == (byte)low && frame[1] == (byte)(low >> 8) && frame[2] == (byte)(low >> 16) && frame[3] == (byte)(low >> 24) && frame[4] == (byte)high && frame[5] == (byte)(high >> 8);
			return own || (filter & 2) != 0 && Hashed(frame);
		}
		bool broadcast = true;
		for (int i = 0; i < 6; i++)
			broadcast &= frame[i] == 0xFF;
		if (broadcast)
			return (filter & 1 << 5) == 0;
		return (filter & 1 << 4) != 0 || (filter & 1 << 2) != 0 && Hashed(frame);
	}

	private bool Hashed(byte[] frame)
	{
		uint crc = uint.MaxValue;
		for (int i = 0; i < 6; i++)
			for (int bit = 0; bit < 8; bit++)
			{
				uint next = (crc ^ (uint)(frame[i] >> bit)) & 1;
				crc = crc >> 1 ^ (next != 0 ? 0xEDB88320 : 0);
			}
		//The upper six bits of the checksum with its bits in the other order.
		uint place = 0;
		for (int i = 0; i < 6; i++)
			place = place << 1 | ~crc >> i & 1;
		return (_values[(place < 32 ? Macht0r : Macht1r) / 4] >> (int)(place & 31) & 1) != 0;
	}

	//Moves frames from the FIFO into the ring, each with its stamp in the descriptor after it, while the DMA runs and has descriptors.
	private void Store()
	{
		while ((_stamp != null || _fifo.Count > 0) && (_values[Dmacrxcr / 4] & 1) != 0)
		{
			if (_receiveStopped || (Memory(_receiveAt + 12) & Own) == 0)
			{
				_receiveStopped = true;
				Raise(ReceiveStarved);
				return;
			}
			if (_stamp is long clock)
			{
				Memory(_receiveAt, (uint)(clock % 1_000_000_000));
				Memory(_receiveAt + 4, (uint)(clock / 1_000_000_000));
				Memory(_receiveAt + 8, 0);
				Memory(_receiveAt + 12, Context);
				NextReceive();
				_stamp = null;
				continue;
			}
			(byte[] frame, long stamp) = _fifo.Peek();
			_fifo.Dequeue();
			_fifoBytes -= frame.Length;
			if (!Fill(frame, stamp))
				return;
			FramesReceived++;
		}
	}

	private bool Fill(byte[] frame, long stamp)
	{
		uint room = _values[Dmacrxcr / 4] >> 1 & 0x3FF0;
		if (room == 0)
		{
			Violate("the Ethernet receive buffers have no size: RBSZ is 0");
			return false;
		}
		bool stripped = (_values[Maccr / 4] & 1 << 21) != 0;
		byte[] whole = frame;
		if (!stripped)
			whole = [.. frame, 0, 0, 0, 0];
		bool stamped = Stamps(frame);
		uint wanted = 0;
		for (int at = 0; at < whole.Length;)
		{
			uint descriptor = _receiveAt;
			uint control = Memory(descriptor + 12);
			if ((control & Own) == 0 || _receiveStopped)
			{
				//The ring ran out within a frame: the rest of it is lost.
				_receiveStopped = true;
				Raise(ReceiveStarved);
				return false;
			}
			wanted = control;
			int size = (int)Math.Min(room, (uint)(whole.Length - at));
			uint buffer = Memory(descriptor);
			for (int i = 0; i < size; i++)
				Machine.Shared.Write8(buffer + (uint)i, whole[at + i]);
			bool first = at == 0;
			at += size;
			bool last = at == whole.Length;
			uint status = (first ? First : 0) | (last ? Last | 1u << 26 | (uint)whole.Length : 0);
			Memory(descriptor, 0);
			Memory(descriptor + 4, last && stamped ? 1u << 14 : 0);
			Memory(descriptor + 8, 0);
			Memory(descriptor + 12, status);
			NextReceive();
		}
		if (stamped)
			_stamp = stamp;
		if ((wanted & 1 << 30) != 0)
			Raise(ReceiveDone);
		return true;
	}

	//Whether an incoming frame is one the MAC is asked to stamp: every one, or PTP's event messages over UDP.
	private bool Stamps(byte[] frame)
	{
		uint control = _values[Mactscr / 4];
		if ((control & 1) == 0)
			return false;
		if ((control & 1 << 8) != 0)
			return true;
		return (control & 1 << 13) != 0 && frame.Length >= 44 && frame[12] == 8 && frame[13] == 0 && frame[23] == 17 && frame[36] == 0x01 && frame[37] == 0x3F && (frame[42] & 15) < 4;
	}

	private void NextReceive()
	{
		_receiveAt = Next(_receiveAt, Dmacrxdlar, Dmacrxrlr);
		if (_receiveAt == _values[Dmacrxdtpr / 4])
			_receiveStopped = true;
	}

	private uint Next(uint descriptor, uint start, uint length)
	{
		uint step = 16 + (_values[Dmaccr / 4] >> 18 & 7) * 8;
		uint first = _values[start / 4];
		return descriptor >= first + (_values[length / 4] & 0x3FF) * step ? first : descriptor + step;
	}

	//Sends the next frame in the ring, when the DMA runs and the wire is free.
	private void Send()
	{
		if (_sending || (_values[Dmactxcr / 4] & 1) == 0 || !Transmits)
			return;
		if (_sendAt == _values[Dmactxdtpr / 4])
		{
			Raise(TransmitStarved);
			return;
		}
		uint descriptor = _sendAt;
		uint control = Memory(descriptor + 12);
		if ((control & Own) == 0)
		{
			Raise(TransmitStarved);
			return;
		}
		List<byte> frame = [];
		bool stamp = false;
		List<uint> used = [];
		while (true)
		{
			if ((control & Own) == 0 || (control & (Context | 1 << 18 | 3 << 16 | 3 << 26)) != 0)
				throw new NotModeled($"the Ethernet descriptor at 0x{descriptor:x8} is not a plain buffer of a frame: 0x{control:x8}");
			if (used.Count == 0 && (control & First) == 0)
				Violate($"the Ethernet descriptor at 0x{descriptor:x8} begins a frame without FD");
			uint sizes = Memory(descriptor + 8);
			Append(frame, Memory(descriptor), sizes & 0x3FFF);
			Append(frame, Memory(descriptor + 4), sizes >> 16 & 0x3FFF);
			stamp |= (sizes & 1 << 30) != 0;
			used.Add(descriptor);
			descriptor = Next(descriptor, Dmactxdlar, Dmactxrlr);
			if ((control & Last) != 0)
				break;
			control = Memory(descriptor + 12);
		}
		_sending = true;
		_sendAt = descriptor;
		byte[] whole = Padded(frame.ToArray());
		long start = Machine.Now, clock = Clock(start);
		int generation = _generation;
		Machine.Schedule(start + WireTime(whole.Length), () =>
		{
			if (generation != _generation)
				return;
			_sending = false;
			uint last = used[^1];
			bool stamped = stamp && (_values[Mactscr / 4] & 1) != 0;
			foreach (uint done in used)
				Memory(done + 12, Memory(done + 12) & (First | Last) | (done == last && stamped ? 1u << 17 : 0));
			if (stamped)
			{
				Memory(last, (uint)(clock % 1_000_000_000));
				Memory(last + 4, (uint)(clock / 1_000_000_000));
			}
			Raise(TransmitDone);
			FramesSent++;
			if (Phy?.Linked == true)
				Sent?.Invoke(whole, start);
			Send();
		});
	}

	private void Append(List<byte> frame, uint buffer, uint size)
	{
		try
		{
			for (uint i = 0; i < size; i++)
				frame.Add(Machine.Shared.Read8(buffer + i));
		}
		catch (CpuFault)
		{
			Lost(buffer);
		}
	}

	private uint Memory(uint at)
	{
		try
		{
			return Machine.Shared.Read32(at);
		}
		catch (CpuFault)
		{
			return Lost(at);
		}
	}

	private void Memory(uint at, uint value)
	{
		try
		{
			Machine.Shared.Write32(at, value);
		}
		catch (CpuFault)
		{
			Lost(at);
		}
	}

	private uint Lost(uint at)
	{
		Raise(BusError);
		throw new NotModeled($"the Ethernet DMA cannot reach 0x{at:x8}: {Machine.Chip.NameOf(at)}");
	}

	private void Raise(uint flags)
	{
		_values[Dmacsr / 4] |= flags;
		if ((flags & (TransmitDone | ReceiveDone)) != 0)
			_values[Dmacsr / 4] |= 1 << 15;
	}

	//The MAC's own time, in nanoseconds: it adds SSINC each bus clock, or in the fine method whenever its accumulator overflows, by the addend each bus clock.
	private long Clock(long time) => (long)(_clockNanoseconds + (Accumulated(time) >> 32) * (_values[Macssir / 4] >> 16 & 0xFF));

	private uint _addend;

	//The accumulator with the overflows since the clock was last settled above its 32 bits.
	private Int128 Accumulated(long time)
	{
		if ((_values[Mactscr / 4] & 1) == 0)
			return _accumulator;
		Int128 ticks = (Int128)time * Rcc.Bus / Time.Second - (Int128)_clockFrom * Rcc.Bus / Time.Second;
		return _accumulator + ticks * ((_values[Mactscr / 4] & 2) != 0 ? _addend : 1L << 32);
	}

	//Brings the clock up to now, ahead of a change to how it runs.
	private void Settle()
	{
		Int128 accumulated = Accumulated(Machine.Now);
		_clockNanoseconds += (accumulated >> 32) * (_values[Macssir / 4] >> 16 & 0xFF);
		_accumulator = accumulated & uint.MaxValue;
		_clockFrom = Machine.Now;
	}

	public override uint Read(uint offset)
	{
		switch (offset)
		{
			case Macstsr:
				return (uint)(Clock(Machine.Now) / 1_000_000_000);
			case Macstnr:
				return (uint)(Clock(Machine.Now) % 1_000_000_000);
			case Mtlrxqmpocr:
				uint missed = _values[offset / 4];
				_values[offset / 4] = 0;
				return missed;
			case Dmamr:
				//The DMA's reset ends once every clock it needs runs, the PHY's reference clock among them.
				if ((_values[Dmamr / 4] & 1) != 0 && Clocks && Phy != null && Machine.Device<SysCfg>("SYSCFG").Rmii)
				{
					Reset();
					_values[Dmamr / 4] = 0;
				}
				return _values[Dmamr / 4];
			case 0x110:
				return 0x3041;
			default:
				return _values[offset / 4];
		}
	}

	public override void Write(uint offset, uint value)
	{
		uint was = _values[offset / 4];
		switch (offset)
		{
			case Maccr:
				if ((value & 1 << 12) != 0)
					throw new NotModeled("the Ethernet MAC is put in loopback");
				_values[offset / 4] = value;
				if ((value & 1) != 0 && (value & 1 << 14) == 0 && Phy?.Megabits == 100)
					Violate("the Ethernet MAC runs at 10 Mb/s with its PHY at 100 Mb/s: FES is 0");
				Send();
				return;
			case Macmdioar:
				_values[offset / 4] = value;
				if ((value & 1) != 0)
					Manage(value);
				return;
			case Macmdiodr:
				if (_managing)
					Violate("ETH MACMDIODR is written while the management bus is busy");
				_values[offset / 4] = value;
				return;
			case Mactscr:
				Settle();
				if ((value & 1 << 9) == 0 && (value & 1) != 0)
					throw new NotModeled("the Ethernet MAC's clock counts its fraction in binary: TSCTRLSSR is 0");
				_values[offset / 4] = value & ~0x2Cu;
				if ((value & 1 << 5) != 0)
					_addend = _values[Mactsar / 4];
				if ((value & 1 << 2) != 0)
					_clockNanoseconds = (Int128)_values[Macstsur / 4] * 1_000_000_000 + (_values[Macstnur / 4] & 0x7FFFFFFF);
				if ((value & 1 << 3) != 0)
				{
					Int128 step = (Int128)_values[Macstsur / 4] * 1_000_000_000 + (_values[Macstnur / 4] & 0x7FFFFFFF);
					_clockNanoseconds += (_values[Macstnur / 4] & 1u << 31) != 0 ? -step : step;
				}
				return;
			case Macssir:
				Settle();
				_values[offset / 4] = value;
				return;
			case Macstsr or Macstnr or Mtlrxqmpocr:
				return;
			case Mtltxqomr:
				_values[offset / 4] = value & ~1u;
				Send();
				return;
			case Dmactxdlar:
				_values[offset / 4] = _sendAt = value;
				return;
			case Dmacrxdlar:
				_values[offset / 4] = _receiveAt = value;
				return;
			case Dmactxdtpr:
				_values[offset / 4] = value;
				Send();
				return;
			case Dmacrxdtpr:
				_values[offset / 4] = value;
				_receiveStopped = false;
				Store();
				return;
			case Dmactxcr:
				if ((value & 1 << 12) != 0)
					throw new NotModeled("the Ethernet DMA is asked to segment TCP");
				_values[offset / 4] = value;
				if ((value & ~was & 1) != 0)
					Send();
				return;
			case Dmacrxcr:
				if ((value >> 1 & 15) != 0)
					Violate($"the Ethernet receive buffer size, {value >> 1 & 0x3FFF} bytes, is not a multiple of the bus's 16");
				_values[offset / 4] = value;
				if ((value & ~was & 1) != 0)
					Store();
				return;
			case Dmacsr:
				_values[offset / 4] &= ~value;
				return;
			default:
				_values[offset / 4] = value;
				return;
		}
	}

	//One read or write of the PHY's registers, sixty-four bits of the management clock.
	private void Manage(uint value)
	{
		if (_managing)
		{
			Violate("ETH MACMDIOAR starts a transfer while the management bus is busy");
			return;
		}
		int divider = (value >> 8 & 15) switch
		{
			0 => 42,
			1 => 62,
			2 => 16,
			3 => 26,
			4 => 102,
			5 => 124,
			_ => throw new NotModeled($"the Ethernet management clock is divided by choice {value >> 8 & 15}")
		};
		long clock = Rcc.Bus / divider;
		if (clock > 2_500_000)
			Violate($"the Ethernet management clock runs at {clock / 1000} kHz, over its 2.5 MHz");
		_managing = true;
		int generation = _generation;
		Machine.Schedule(Machine.Now + 64 * Time.Second / clock, () =>
		{
			if (generation != _generation)
				return;
			_managing = false;
			_values[Macmdioar / 4] &= ~1u;
			int phy = (int)(value >> 21 & 31), register = (int)(value >> 16 & 31);
			bool there = Phy != null && Phy.Address == phy;
			if ((value >> 2 & 3) == 3)
				_values[Macmdiodr / 4] = _values[Macmdiodr / 4] & 0xFFFF0000 | (there ? Phy.Read(register) : 0xFFFFu);
			else if (there)
				Phy.Write(register, (ushort)_values[Macmdiodr / 4]);
		});
	}
}
