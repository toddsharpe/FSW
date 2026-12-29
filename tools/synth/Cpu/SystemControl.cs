using System;

namespace Synth;

//The core's own registers, from 0xE0000000: the parts of the SCB, the MPU, the FPU's, the caches' and the cycle counter's that code without interrupts uses. A read or write of any other ends the run. The caches hold nothing here: turning them on and cleaning them does nothing.
public sealed class SystemControl(Cpu cpu)
{
	private const uint Scb = 0xE000ED00;
	private const uint Dwt = 0xE0001000;

	//What opens the M7's cycle counter to writes, which are lost until then.
	private const uint Unlock = 0xC5ACCE55;

	//What the M7's 16 KB instruction and data caches report as their shape.
	private const uint InstructionCache = 0xF01FE009;
	private const uint DataCache = 0xF00FE019;

	private readonly uint[] _regionBase = new uint[16];
	private readonly uint[] _regionSize = new uint[16];
	private uint _regionNumber, _mpuControl;
	private uint _ccr, _shcsr, _cfsr, _hfsr, _mmfar, _bfar, _cpacr, _csselr, _demcr, _fpccr, _fpdscr;
	private readonly byte[] _priorities = new byte[12];
	private bool _counting, _counterOpen;

	//The counter's value while it stands, and what the core's clock is ahead of it by while it counts.
	private uint _counter;

	public uint Vectors { get; private set; }
	public bool FpuOn { get; private set; }
	public bool DivideTraps => (_ccr & 1 << 4) != 0;
	public bool DataCacheOn => (_ccr & 1 << 16) != 0;

	//Whether a bus error on data is passed over while the core masks its faults, and noted only.
	public bool IgnoresBusFaults => (_ccr & 1 << 8) != 0;

	internal void Ignored(uint address)
	{
		_cfsr |= 0x8200;
		_bfar = address;
	}

	private bool M7 => cpu.Kind == CoreKind.CortexM7;
	private int Regions => M7 ? 16 : 8;

	public void Reset(uint vectors)
	{
		Vectors = vectors;
		Array.Clear(_regionBase);
		Array.Clear(_regionSize);
		Array.Clear(_priorities);
		_regionNumber = _mpuControl = 0;
		_ccr = M7 ? 0x40200u : 0x200u;
		_shcsr = _cfsr = _hfsr = _mmfar = _bfar = _cpacr = _csselr = _demcr = _fpdscr = 0;
		_fpccr = 0xC0000000;
		FpuOn = false;
		_counting = false;
		_counterOpen = !M7;
		_counter = 0;
	}

	//Notes a fault in the status registers, and returns the exception that takes it.
	internal int Record(CpuFault fault, bool nested)
	{
		int number;
		switch (fault.Kind)
		{
			case FaultKind.SupervisorCall:
				return 11;
			case FaultKind.Breakpoint:
				_hfsr |= 1u << 31;
				return 3;
			case FaultKind.Execute:
				_cfsr |= 1;
				number = 4;
				break;
			case FaultKind.Bus:
				_cfsr |= 0x8200;
				_bfar = fault.Address;
				number = 5;
				break;
			default:
				_cfsr |= fault.Kind switch
				{
					FaultKind.Undefined => 1u << 16,
					FaultKind.State => 1u << 17,
					FaultKind.NoCoprocessor => 1u << 19,
					FaultKind.Unaligned => 1u << 24,
					_ => 1u << 25
				};
				number = 6;
				break;
		}
		if ((_shcsr >> 12 + number & 1) != 0 && !nested)
			return number;
		_hfsr |= 1u << 30;
		return 3;
	}

	//Whether the memory map, or an MPU region over it, keeps code from running at an address.
	public bool ExecuteNever(uint address)
	{
		if ((_mpuControl & 1) != 0)
			for (int i = Regions - 1; i >= 0; i--)
			{
				uint size = _regionSize[i];
				if ((size & 1) == 0)
					continue;
				int bits = (int)(size >> 1 & 31) + 1;
				if (bits == 32 || address >> bits == _regionBase[i] >> bits)
					return (size & 1u << 28) != 0;
			}
		return address >= 0x40000000 && address < 0x60000000 || address >= 0xA0000000;
	}

	private uint Counter => _counting ? (uint)cpu.Clock - _counter : _counter;

	//The trace unit's registers answer only with TRCENA set.
	private void CheckTracing(string does, uint address)
	{
		if ((_demcr & 1 << 24) == 0)
			throw new NotModeled($"{cpu.Name}: {does} the core register 0x{address:x8} at 0x{cpu.At:x8} with DEMCR's TRCENA off, when it does not answer");
	}

	public uint Read(uint address, uint size)
	{
		if (size != 4)
			return Read(address & ~3u, 4) >> (int)(address & 3) * 8 & uint.MaxValue >> (int)(32 - size * 8);
		switch (address)
		{
			case Scb:
				return M7 ? 0x411FC271u : 0x410FC241u;
			case Scb + 0x04:
				return cpu.Exception;
			case Scb + 0x08:
				return Vectors;
			case Scb + 0x0C:
				return 0xFA050000;
			case Scb + 0x14:
				return _ccr;
			case Scb + 0x18 or Scb + 0x1C or Scb + 0x20:
				return BitConverter.ToUInt32(_priorities, (int)(address - Scb - 0x18));
			case Scb + 0x24:
				return _shcsr;
			case Scb + 0x28:
				return _cfsr;
			case Scb + 0x2C:
				return _hfsr;
			case Scb + 0x30:
				return 0;
			case Scb + 0x34:
				return _mmfar;
			case Scb + 0x38:
				return _bfar;
			case Scb + 0x78 when M7:
				return 0x09000003;
			case Scb + 0x7C when M7:
				return 0x8303C003;
			case Scb + 0x80 when M7:
				return (_csselr & 1) != 0 ? InstructionCache : DataCache;
			case Scb + 0x84 when M7:
				return _csselr;
			case Scb + 0x88:
				return _cpacr;
			case Scb + 0x90:
				return (uint)Regions << 8;
			case Scb + 0x94:
				return _mpuControl;
			case Scb + 0x98:
				return _regionNumber;
			case Scb + 0x9C:
				return _regionBase[_regionNumber] | _regionNumber;
			case Scb + 0xA0:
				return _regionSize[_regionNumber];
			case Scb + 0xFC:
				return _demcr;
			case Scb + 0x234:
				return _fpccr;
			case Scb + 0x23C:
				return _fpdscr;
			case Dwt:
				CheckTracing("reads", address);
				return 0x40000000 | (_counting ? 1u : 0);
			case Dwt + 0x04:
				CheckTracing("reads", address);
				return Counter;
			default:
				throw Unknown("reads", address);
		}
	}

	public void Write(uint address, uint value, uint size)
	{
		if (address >= Scb + 0x18 && address < Scb + 0x24)
		{
			for (uint i = 0; i < size; i++)
				_priorities[address + i - Scb - 0x18] = (byte)(value >> (int)(8 * i));
			return;
		}
		if (size != 4)
			throw Unknown("writes part of", address);
		switch (address)
		{
			case Scb + 0x08:
				Vectors = value & ~0x7Fu;
				return;
			case Scb + 0x0C:
				if (value >> 16 == 0x5FA && (value & 4) != 0)
					cpu.AskReset();
				return;
			case Scb + 0x14:
				_ccr = value & 0x0007031B | 0x200;
				return;
			case Scb + 0x24:
				_shcsr = value;
				return;
			case Scb + 0x28:
				_cfsr &= ~value;
				return;
			case Scb + 0x2C:
				_hfsr &= ~value;
				return;
			case Scb + 0x34:
				_mmfar = value;
				return;
			case Scb + 0x38:
				_bfar = value;
				return;
			case Scb + 0x84 when M7:
				_csselr = value & 15;
				return;
			case Scb + 0x88:
				_cpacr = value & 0x00F00000;
				FpuOn = (_cpacr >> 20 & 3) is 1 or 3;
				cpu.FloatsChanged();
				return;
			case Scb + 0x94:
				_mpuControl = value & 7;
				cpu.Bus.DropAll();
				return;
			case Scb + 0x98:
				_regionNumber = Region(value & 0xFF);
				return;
			case Scb + 0x9C:
				if ((value & 16) != 0)
					_regionNumber = Region(value & 15);
				_regionBase[_regionNumber] = value & ~31u;
				cpu.Bus.DropAll();
				return;
			case Scb + 0xA0:
				_regionSize[_regionNumber] = value;
				cpu.Bus.DropAll();
				return;
			case Scb + 0xFC:
				_demcr = value;
				return;
			case Scb + 0x234:
				_fpccr = value;
				return;
			case Scb + 0x23C:
				_fpdscr = value;
				return;
			case Dwt when (value & 0x0FFFFFFE) == 0:
				CheckTracing("writes", address);
				if (!_counterOpen || (value & 1) != 0 == _counting)
					return;
				_counter = (uint)cpu.Clock - _counter;
				_counting = !_counting;
				return;
			case Dwt + 0x04:
				CheckTracing("writes", address);
				if (_counterOpen)
					_counter = _counting ? (uint)cpu.Clock - value : value;
				return;
			case Dwt + 0xFB0 when M7:
				CheckTracing("writes", address);
				_counterOpen = value == Unlock;
				return;
			case >= Scb + 0x250 and <= Scb + 0x278 when M7:
				return;
			default:
				throw Unknown("writes", address);
		}
	}

	private uint Region(uint number) => number < Regions ? number : throw new NotModeled($"{cpu.Name}: MPU region {number} of {Regions}, at 0x{cpu.At:x8}");

	private NotModeled Unknown(string does, uint address) => new($"{cpu.Name}: {does} the core register 0x{address:x8} at 0x{cpu.At:x8}, which Synth does not model");
}
