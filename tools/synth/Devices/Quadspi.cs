using System;
using System.Collections.Generic;

namespace Synth;

//What a QUADSPI sends at the start of a command, and by how many lines each part goes, 0 for none.
public sealed record QuadCommand(byte Instruction, int InstructionLines, uint Address, int AddressLines, int AddressBytes, uint Alternate, int AlternateLines, int DummyCycles, int DataLines, bool Read, int Length);

//A chip on a QUADSPI's bus: a memory, told each command, then given or asked for its bytes one at a time.
public interface IQuadDevice
{
	void Begin(QuadCommand command);
	byte Read();
	void Write(byte value);
	void End();
}

//The QUADSPI in its indirect modes: a command, and the bytes it writes or reads through a FIFO, one bank or the other.
public sealed class Quadspi(Machine machine, uint address) : Device(machine, "QUADSPI", address)
{
	private const uint Cr = 0x00;
	private const uint Dcr = 0x04;
	private const uint Sr = 0x08;
	private const uint Fcr = 0x0C;
	private const uint Dlr = 0x10;
	private const uint Ccr = 0x14;
	private const uint Ar = 0x18;
	private const uint Abr = 0x1C;
	private const uint Dr = 0x20;

	private const uint On = 1;
	private const uint Aborts = 1 << 1;

	private const uint Error = 1;
	private const uint Complete = 1 << 1;
	private const uint Threshold = 1 << 2;
	private const uint Busy = 1 << 5;

	private const int FifoSize = 32;

	private readonly uint[] _values = new uint[16];
	private readonly Queue<byte> _fifo = new();
	private uint _flags;
	private bool _busy, _moving;
	private QuadCommand _command;
	private int _left;
	private int _generation;

	//What is on each of the two banks' chip selects.
	public IQuadDevice[] Banks { get; } = new IQuadDevice[2];

	private IQuadDevice Selected => Banks[_values[Cr / 4] >> 7 & 1];

	//The clock it makes, in Hz.
	public long Clock => Rcc.QuadspiClock / ((_values[Cr / 4] >> 24) + 1);

	public override void Reset()
	{
		Array.Clear(_values);
		_flags = 0;
		Idle();
	}

	private void Idle()
	{
		_fifo.Clear();
		_busy = _moving = false;
		_command = null;
		_generation++;
	}

	private void After(double cycles, Action then)
	{
		int generation = _generation;
		Machine.Schedule(Machine.Now + (long)(cycles * Time.Second / Clock), () =>
		{
			if (generation == _generation)
				then();
		});
	}

	private static int Lines(uint mode) => mode switch
	{
		0 => 0,
		1 => 1,
		2 => 2,
		_ => 4
	};

	//A command starts when the last thing it needs is written: CCR itself, the address, or the first byte to write.
	private void Try(uint written)
	{
		uint value = _values[Ccr / 4];
		int mode = (int)(value >> 26 & 3);
		int addressLines = Lines(value >> 10 & 3), dataLines = Lines(value >> 24 & 3);
		uint last = addressLines != 0 ? Ar : Ccr;
		if (_busy || written != last)
			return;
		if ((_values[Cr / 4] & On) == 0)
		{
			Violate("a QUADSPI command is given while it is off");
			return;
		}
		if (mode > 1 || (value >> 28 & 15) != 0)
			throw new NotModeled($"the QUADSPI polls, maps its memory or uses both edges: CCR is 0x{value:x}");
		int addressBytes = (int)(value >> 12 & 3) + 1;
		_command = new QuadCommand((byte)value, Lines(value >> 8 & 3), _values[Ar / 4], addressLines, addressBytes, _values[Abr / 4], Lines(value >> 14 & 3), (int)(value >> 18 & 31), dataLines, mode == 1, dataLines == 0 ? 0 : (int)_values[Dlr / 4] + 1);
		if (addressLines != 0 && _command.Address >> (int)(_values[Dcr / 4] >> 16 & 31) + 1 != 0)
		{
			_flags |= Error;
			Violate($"the QUADSPI address 0x{_command.Address:x} is past the size DCR gives its memory");
			return;
		}
		_busy = true;
		_left = _command.Length;
		_flags &= ~Complete;
		double cycles = _command.DummyCycles;
		if (_command.InstructionLines != 0)
			cycles += 8.0 / _command.InstructionLines;
		if (addressLines != 0)
			cycles += 8.0 * addressBytes / addressLines;
		if (_command.AlternateLines != 0)
			cycles += 8.0 * ((value >> 16 & 3) + 1) / _command.AlternateLines;
		After(cycles, () =>
		{
			Selected?.Begin(_command);
			if (_left == 0)
				Finish();
			else
				Move();
		});
		_moving = true;
	}

	//Moves the next byte between the FIFO and the bus, while the FIFO has one, or room for one.
	private void Move()
	{
		_moving = false;
		if (_left == 0 || (_command.Read ? _fifo.Count >= FifoSize : _fifo.Count == 0))
			return;
		_moving = true;
		After(8.0 / _command.DataLines, () =>
		{
			if (_command.Read)
				_fifo.Enqueue(Selected?.Read() ?? 0xFF);
			else
			{
				byte value = _fifo.Dequeue();
				Selected?.Write(value);
			}
			if (--_left == 0)
				Finish();
			else
				Move();
		});
	}

	private void Finish()
	{
		Selected?.End();
		_moving = false;
		_flags |= Complete;
		//A read is busy until its last byte has been taken.
		if (!_command.Read || _fifo.Count == 0)
			_busy = false;
	}

	public override uint Read(uint offset) => ReadPart(offset, 0, 4);

	public override uint ReadPart(uint offset, int at, int size)
	{
		uint value;
		switch (offset)
		{
			case Sr:
				int threshold = (int)(_values[Cr / 4] >> 8 & 31) + 1;
				bool reached = _command?.Read == true ? _fifo.Count >= threshold || (_flags & Complete) != 0 && _fifo.Count > 0 : _busy && FifoSize - _fifo.Count >= threshold;
				value = _flags | (reached ? Threshold : 0) | (_busy ? Busy : 0) | (uint)_fifo.Count << 8;
				break;
			case Dr:
				value = 0;
				if (_command?.Read != true || _fifo.Count == 0)
				{
					Violate("QUADSPI DR is read with nothing there");
					return 0;
				}
				for (int i = 0; i < size && _fifo.Count > 0; i++)
					value |= (uint)_fifo.Dequeue() << 8 * i;
				if (_fifo.Count == 0 && _left == 0)
					_busy = false;
				if (!_moving && _left > 0)
					Move();
				return value;
			default:
				value = offset < 0x40 ? _values[offset / 4] : 0;
				break;
		}
		return value >> at * 8 & uint.MaxValue >> 32 - size * 8;
	}

	protected override uint Stored(uint offset) => offset < 0x40 ? _values[offset / 4] : 0;

	public override void WritePart(uint offset, uint value, int at, int size)
	{
		if (offset == Dr)
			Push(value, size);
		else
			base.WritePart(offset, value, at, size);
	}

	private void Push(uint value, int size)
	{
		if (!_busy || _command.Read)
		{
			Violate("QUADSPI DR is written with no command to write by");
			return;
		}
		for (int i = 0; i < size; i++)
		{
			if (_fifo.Count >= FifoSize)
			{
				Violate("QUADSPI DR is written with no room in its FIFO");
				return;
			}
			_fifo.Enqueue((byte)(value >> 8 * i));
		}
		if (!_moving)
			Move();
	}

	public override void Write(uint offset, uint value)
	{
		switch (offset)
		{
			case Cr:
				if ((value & 0x001F0044) != 0)
					throw new NotModeled($"the QUADSPI asks for interrupts, DMA or both banks: CR is 0x{value:x}");
				if (_busy && ((_values[Cr / 4] ^ value) & ~Aborts) != 0)
					Violate("QUADSPI CR changes while it is busy");
				_values[Cr / 4] = value & ~Aborts;
				if ((value & Aborts) != 0 && _busy)
				{
					Selected?.End();
					Idle();
					_flags |= Complete;
				}
				return;
			case Sr:
				return;
			case Fcr:
				_flags &= ~(value & 0x1B);
				return;
			case Dr:
				Push(value, 4);
				return;
			case Dcr or Dlr or Ccr or Ar or Abr:
				if (_busy)
				{
					Violate($"{NameOf(offset)} is written while the QUADSPI is busy");
					return;
				}
				_values[offset / 4] = value;
				if (offset is Ccr or Ar)
					Try(offset);
				return;
			default:
				if (offset < 0x40)
					_values[offset / 4] = value;
				return;
		}
	}
}
