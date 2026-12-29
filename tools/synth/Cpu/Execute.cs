using System;
using System.Numerics;
using System.Runtime.CompilerServices;

namespace Synth;

//What the integer instructions do. A family is one generic method, specialized by its operation, where its operand comes from and whether it sets the flags.
public sealed unsafe partial class Cpu
{
	private interface ISwitch
	{
		static abstract bool On { get; }
	}

	private readonly struct Yes : ISwitch
	{
		public static bool On => true;
	}

	private readonly struct No : ISwitch
	{
		public static bool On => false;
	}

	//An operand and the carry its shift leaves.
	private interface IOperand
	{
		static abstract uint Get(Cpu c, ref Insn i, ref bool carry);
	}

	private readonly struct Immediate : IOperand
	{
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static uint Get(Cpu c, ref Insn i, ref bool carry)
		{
			if (i.Aux != 0)
				carry = i.Aux == 2;
			return i.Imm;
		}
	}

	private readonly struct Register : IOperand
	{
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static uint Get(Cpu c, ref Insn i, ref bool carry) => c.R[i.Rm];
	}

	private readonly struct Shifted : IOperand
	{
		public static uint Get(Cpu c, ref Insn i, ref bool carry) => Shifts(c.R[i.Rm], i.Shift, i.Amount, ref carry);
	}

	private readonly struct ByRegister : IOperand
	{
		public static uint Get(Cpu c, ref Insn i, ref bool carry) => Shifts(c.R[i.Rm], i.Shift, c.R[i.Ra] & 0xFF, ref carry);
	}

	private static uint Shifts(uint value, Shift shift, uint amount, ref bool carry)
	{
		if (shift == Shift.Rrx)
		{
			bool low = (value & 1) != 0;
			value = value >> 1 | (carry ? 1u << 31 : 0);
			carry = low;
			return value;
		}
		if (amount == 0)
			return value;
		int n = (int)amount;
		switch (shift)
		{
			case Shift.Lsl:
				carry = n <= 32 && (value >> (32 - n) & 1) != 0;
				if (n == 32)
					carry = (value & 1) != 0;
				return n < 32 ? value << n : 0;
			case Shift.Lsr:
				carry = n <= 32 && (value >> (n - 1) & 1) != 0;
				return n < 32 ? value >> n : 0;
			case Shift.Asr:
				if (n >= 32)
				{
					carry = (int)value < 0;
					return carry ? uint.MaxValue : 0;
				}
				carry = (value >> (n - 1) & 1) != 0;
				return (uint)((int)value >> n);
			default:
				value = BitOperations.RotateRight(value, n);
				carry = (int)value < 0;
				return value;
		}
	}

	private interface ILogic
	{
		static abstract uint Of(uint a, uint b);
	}

	private readonly struct And : ILogic
	{
		public static uint Of(uint a, uint b) => a & b;
	}

	private readonly struct Bic : ILogic
	{
		public static uint Of(uint a, uint b) => a & ~b;
	}

	private readonly struct Orr : ILogic
	{
		public static uint Of(uint a, uint b) => a | b;
	}

	private readonly struct Orn : ILogic
	{
		public static uint Of(uint a, uint b) => a | ~b;
	}

	private readonly struct Eor : ILogic
	{
		public static uint Of(uint a, uint b) => a ^ b;
	}

	private readonly struct Mov : ILogic
	{
		public static uint Of(uint a, uint b) => b;
	}

	private readonly struct Mvn : ILogic
	{
		public static uint Of(uint a, uint b) => ~b;
	}

	private static void Logic<TOp, TOperand, TFlags>(Cpu c, ref Insn i) where TOp : struct, ILogic where TOperand : struct, IOperand where TFlags : struct, ISwitch
	{
		bool carry = c.C;
		uint b = TOperand.Get(c, ref i, ref carry);
		uint result = TOp.Of(c.R[i.Rn], b);
		if (TFlags.On)
		{
			c.N = (int)result < 0;
			c.Z = result == 0;
			c.C = carry;
		}
		c.R[i.Rd] = result;
	}

	private static void Test<TOp, TOperand>(Cpu c, ref Insn i) where TOp : struct, ILogic where TOperand : struct, IOperand
	{
		bool carry = c.C;
		uint b = TOperand.Get(c, ref i, ref carry);
		uint result = TOp.Of(c.R[i.Rn], b);
		c.N = (int)result < 0;
		c.Z = result == 0;
		c.C = carry;
	}

	//Every sum and difference is an addition of two numbers and a carry, as the architecture defines them.
	private interface IArithmetic
	{
		static abstract uint Left(uint a);
		static abstract uint Right(uint b);
		static abstract bool Carry(bool c);
	}

	private readonly struct Add : IArithmetic
	{
		public static uint Left(uint a) => a;
		public static uint Right(uint b) => b;
		public static bool Carry(bool c) => false;
	}

	private readonly struct Adc : IArithmetic
	{
		public static uint Left(uint a) => a;
		public static uint Right(uint b) => b;
		public static bool Carry(bool c) => c;
	}

	private readonly struct Sub : IArithmetic
	{
		public static uint Left(uint a) => a;
		public static uint Right(uint b) => ~b;
		public static bool Carry(bool c) => true;
	}

	private readonly struct Sbc : IArithmetic
	{
		public static uint Left(uint a) => a;
		public static uint Right(uint b) => ~b;
		public static bool Carry(bool c) => c;
	}

	private readonly struct Rsb : IArithmetic
	{
		public static uint Left(uint a) => ~a;
		public static uint Right(uint b) => b;
		public static bool Carry(bool c) => true;
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	private uint SumFlags(uint a, uint b, bool carry)
	{
		ulong wide = (ulong)a + b + (carry ? 1u : 0u);
		uint result = (uint)wide;
		N = (int)result < 0;
		Z = result == 0;
		C = wide >> 32 != 0;
		V = (~(a ^ b) & (a ^ result)) >> 31 != 0;
		return result;
	}

	private static void Arithmetic<TOp, TOperand, TFlags>(Cpu c, ref Insn i) where TOp : struct, IArithmetic where TOperand : struct, IOperand where TFlags : struct, ISwitch
	{
		bool unused = c.C;
		uint b = TOp.Right(TOperand.Get(c, ref i, ref unused));
		uint a = TOp.Left(c.R[i.Rn]);
		bool carry = TOp.Carry(c.C);
		c.R[i.Rd] = TFlags.On ? c.SumFlags(a, b, carry) : a + b + (carry ? 1u : 0u);
	}

	private static void Compare<TOp, TOperand>(Cpu c, ref Insn i) where TOp : struct, IArithmetic where TOperand : struct, IOperand
	{
		bool unused = c.C;
		uint b = TOp.Right(TOperand.Get(c, ref i, ref unused));
		c.SumFlags(TOp.Left(c.R[i.Rn]), b, TOp.Carry(c.C));
	}

	//ADD and MOV may name PC, as the source or the destination.
	private uint RegisterOrPc(int number) => number == 15 ? At + 4 : R[number];

	private static void AddHigh(Cpu c, ref Insn i)
	{
		uint result = c.RegisterOrPc(i.Rn) + c.RegisterOrPc(i.Rm);
		if (i.Rd == 15)
			c.R[15] = result & ~1u;
		else
			c.R[i.Rd] = result;
	}

	private static void MoveHigh(Cpu c, ref Insn i)
	{
		uint result = c.RegisterOrPc(i.Rm);
		if (i.Rd == 15)
			c.R[15] = result & ~1u;
		else
			c.R[i.Rd] = result;
	}

	private static void MoveTop(Cpu c, ref Insn i) => c.R[i.Rd] = c.R[i.Rd] & 0xFFFF | i.Imm << 16;

	private static void Constant(Cpu c, ref Insn i) => c.R[i.Rd] = i.Imm;

	private static void Nothing(Cpu c, ref Insn i)
	{
	}

	private static void Undefined(Cpu c, ref Insn i) => throw new CpuFault(FaultKind.Undefined);

	private static void Unmodeled(Cpu c, ref Insn i) => throw new NotModeled($"{c.Name}: the instruction 0x{i.Imm:x} at 0x{c.At:x8}, which Synth does not model");

	private static void Branch(Cpu c, ref Insn i) => c.R[15] = i.Imm;

	private static void BranchIf(Cpu c, ref Insn i)
	{
		if (c.Passed(i.Rd))
			c.R[15] = i.Imm;
	}

	private static void BranchLink(Cpu c, ref Insn i)
	{
		c.R[14] = c.R[15] | 1;
		c.R[15] = i.Imm;
	}

	private static void BranchExchange(Cpu c, ref Insn i) => c.Interwork(c.RegisterOrPc(i.Rm));

	private static void BranchLinkExchange(Cpu c, ref Insn i)
	{
		uint target = c.R[i.Rm];
		c.R[14] = c.R[15] | 1;
		c.Interwork(target);
	}

	private static void CompareBranch(Cpu c, ref Insn i)
	{
		if ((c.R[i.Rn] == 0) == (i.Aux == 0))
			c.R[15] = i.Imm;
	}

	private static void TableBranch(Cpu c, ref Insn i)
	{
		uint table = i.Rn == 15 ? c.At + 4 : c.R[i.Rn];
		uint offset = i.Aux == 0 ? c.Bus.Read8(table + c.R[i.Rm]) : c.Bus.Read16(table + c.R[i.Rm] * 2);
		c.R[15] = c.At + 4 + offset * 2;
	}

	private static void IfThen(Cpu c, ref Insn i) => c.It = (byte)i.Imm;

	private static void SupervisorCall(Cpu c, ref Insn i) => throw new CpuFault(FaultKind.SupervisorCall);

	private static void Breakpoint(Cpu c, ref Insn i) => throw new CpuFault(FaultKind.Breakpoint);

	private static void Sleep(Cpu c, ref Insn i) => throw new NotModeled($"{c.Name}: wfi or wfe at 0x{c.At:x8}, which waits for an interrupt or an event");

	private static void ChangeState(Cpu c, ref Insn i)
	{
		uint set = (i.Imm >> 4) & 1;
		if ((i.Imm & 2) != 0)
			c.Primask = set;
		if ((i.Imm & 1) != 0)
			c.Faultmask = set;
	}

	private static void MoveFromSpecial(Cpu c, ref Insn i) => c.R[i.Rd] = c.Special(i.Imm);

	private static void MoveToSpecial(Cpu c, ref Insn i) => c.Special(i.Imm, i.Aux, c.R[i.Rn]);

	//Loads and stores: what moves, and where its address comes from.
	private interface ITransfer
	{
		static abstract uint Load(Bus bus, uint address);
		static abstract void Store(Bus bus, uint address, uint value);
	}

	private readonly struct Word : ITransfer
	{
		public static uint Load(Bus bus, uint address) => bus.Read32(address);
		public static void Store(Bus bus, uint address, uint value) => bus.Write32(address, value);
	}

	private readonly struct Half : ITransfer
	{
		public static uint Load(Bus bus, uint address) => bus.Read16(address);
		public static void Store(Bus bus, uint address, uint value) => bus.Write16(address, (ushort)value);
	}

	private readonly struct Byte : ITransfer
	{
		public static uint Load(Bus bus, uint address) => bus.Read8(address);
		public static void Store(Bus bus, uint address, uint value) => bus.Write8(address, (byte)value);
	}

	private readonly struct SignedHalf : ITransfer
	{
		public static uint Load(Bus bus, uint address) => (uint)(short)bus.Read16(address);
		public static void Store(Bus bus, uint address, uint value) => throw new InvalidOperationException();
	}

	private readonly struct SignedByte : ITransfer
	{
		public static uint Load(Bus bus, uint address) => (uint)(sbyte)bus.Read8(address);
		public static void Store(Bus bus, uint address, uint value) => throw new InvalidOperationException();
	}

	private interface IAddress
	{
		static abstract uint Of(Cpu c, ref Insn i, out uint back);
		static abstract bool Writes { get; }
	}

	private readonly struct Offset : IAddress
	{
		public static bool Writes => false;

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static uint Of(Cpu c, ref Insn i, out uint back)
		{
			back = 0;
			return c.R[i.Rn] + i.Imm;
		}
	}

	private readonly struct Before : IAddress
	{
		public static bool Writes => true;
		public static uint Of(Cpu c, ref Insn i, out uint back) => back = c.R[i.Rn] + i.Imm;
	}

	private readonly struct After : IAddress
	{
		public static bool Writes => true;

		public static uint Of(Cpu c, ref Insn i, out uint back)
		{
			uint address = c.R[i.Rn];
			back = address + i.Imm;
			return address;
		}
	}

	private readonly struct Indexed : IAddress
	{
		public static bool Writes => false;

		public static uint Of(Cpu c, ref Insn i, out uint back)
		{
			back = 0;
			return c.R[i.Rn] + (c.R[i.Rm] << i.Amount);
		}
	}

	private readonly struct Literal : IAddress
	{
		public static bool Writes => false;

		public static uint Of(Cpu c, ref Insn i, out uint back)
		{
			back = 0;
			return i.Imm;
		}
	}

	private static void Load<TTransfer, TAddress>(Cpu c, ref Insn i) where TTransfer : struct, ITransfer where TAddress : struct, IAddress
	{
		uint value = TTransfer.Load(c.Bus, TAddress.Of(c, ref i, out uint back));
		if (TAddress.Writes)
			c.R[i.Rn] = back;
		c.R[i.Rd] = value;
	}

	private static void LoadPc<TAddress>(Cpu c, ref Insn i) where TAddress : struct, IAddress
	{
		uint value = c.Bus.Read32(TAddress.Of(c, ref i, out uint back));
		if (TAddress.Writes)
			c.R[i.Rn] = back;
		c.Interwork(value);
	}

	private static void Store<TTransfer, TAddress>(Cpu c, ref Insn i) where TTransfer : struct, ITransfer where TAddress : struct, IAddress
	{
		TTransfer.Store(c.Bus, TAddress.Of(c, ref i, out uint back), c.R[i.Rd]);
		if (TAddress.Writes)
			c.R[i.Rn] = back;
	}

	private static void LoadDouble<TAddress>(Cpu c, ref Insn i) where TAddress : struct, IAddress
	{
		uint address = Aligned(TAddress.Of(c, ref i, out uint back));
		uint low = c.Bus.Read32(address);
		uint high = c.Bus.Read32(address + 4);
		if (TAddress.Writes)
			c.R[i.Rn] = back;
		c.R[i.Rd] = low;
		c.R[i.Ra] = high;
	}

	private static void StoreDouble<TAddress>(Cpu c, ref Insn i) where TAddress : struct, IAddress
	{
		uint address = Aligned(TAddress.Of(c, ref i, out uint back));
		c.Bus.Write32(address, c.R[i.Rd]);
		c.Bus.Write32(address + 4, c.R[i.Ra]);
		if (TAddress.Writes)
			c.R[i.Rn] = back;
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	private static uint Aligned(uint address, uint size = 4) => (address & size - 1) == 0 ? address : throw new CpuFault(FaultKind.Unaligned, address);

	//LDM and STM: Imm is the registers, Aux whether the base is written back, and Amount whether they go below it.
	private static void LoadMany(Cpu c, ref Insn i)
	{
		uint list = i.Imm;
		uint size = (uint)BitOperations.PopCount(list) * 4;
		uint start = c.R[i.Rn];
		uint address = Aligned(i.Amount != 0 ? start - size : start);
		uint back = i.Amount != 0 ? start - size : start + size;
		c.Cycles += size >> 3;
		uint target = 0;
		uint kept = 0;
		for (uint left = list; left != 0; left &= left - 1)
		{
			int register = BitOperations.TrailingZeroCount(left);
			uint value = c.Bus.Read32(address);
			address += 4;
			if (register == 15)
				target = value;
			else if (register == i.Rn)
				kept = value;
			else
				c.R[register] = value;
		}
		if ((list >> i.Rn & 1) != 0)
			c.R[i.Rn] = kept;
		else if (i.Aux != 0)
			c.R[i.Rn] = back;
		if ((list & 1u << 15) != 0)
			c.Interwork(target);
	}

	private static void StoreMany(Cpu c, ref Insn i)
	{
		uint size = (uint)BitOperations.PopCount(i.Imm) * 4;
		uint start = c.R[i.Rn];
		uint address = Aligned(i.Amount != 0 ? start - size : start);
		uint back = i.Amount != 0 ? start - size : start + size;
		c.Cycles += size >> 3;
		for (uint left = i.Imm; left != 0; left &= left - 1)
		{
			c.Bus.Write32(address, c.R[BitOperations.TrailingZeroCount(left)]);
			address += 4;
		}
		if (i.Aux != 0)
			c.R[i.Rn] = back;
	}

	//The exclusive monitor: a store succeeds when nothing took the claim since the load. Both cores run on one thread, so a claim is lost only to a write from the other core.
	private static void LoadExclusive(Cpu c, ref Insn i)
	{
		uint size = i.Aux;
		uint address = Aligned(c.R[i.Rn] + i.Imm, size);
		uint value = size == 4 ? c.Bus.Read32(address) : size == 2 ? c.Bus.Read16(address) : c.Bus.Read8(address);
		c.Bus.Claim(address, value, size);
		c.R[i.Rd] = value;
	}

	private static void StoreExclusive(Cpu c, ref Insn i)
	{
		uint size = i.Aux;
		uint address = Aligned(c.R[i.Rn] + i.Imm, size);
		if (!c.Bus.Claimed(address, size))
		{
			c.R[i.Rd] = 1;
			return;
		}
		uint value = c.R[i.Rm];
		if (size == 4)
			c.Bus.Write32(address, value);
		else if (size == 2)
			c.Bus.Write16(address, (ushort)value);
		else
			c.Bus.Write8(address, (byte)value);
		c.R[i.Rd] = 0;
	}

	private static void ClearExclusive(Cpu c, ref Insn i) => c.Bus.Unclaim();

	private static void Extend(Cpu c, ref Insn i)
	{
		uint value = BitOperations.RotateRight(c.R[i.Rm], i.Amount);
		uint add = i.Rn == 15 ? 0 : c.R[i.Rn];
		c.R[i.Rd] = i.Aux switch
		{
			0 => add + (uint)(short)value,
			1 => add + (ushort)value,
			2 => (ushort)(add + (uint)(sbyte)value) | ((add >> 16) + (uint)(sbyte)(value >> 16)) << 16,
			3 => (ushort)(add + (byte)value) | ((add >> 16) + (byte)(value >> 16)) << 16,
			4 => add + (uint)(sbyte)value,
			_ => add + (byte)value
		};
	}

	private static void Reverse(Cpu c, ref Insn i)
	{
		uint value = c.R[i.Rm];
		c.R[i.Rd] = i.Aux switch
		{
			0 => (value << 24) | (value << 8 & 0xFF0000) | (value >> 8 & 0xFF00) | value >> 24,
			1 => (value << 8 & 0xFF00FF00) | (value >> 8 & 0x00FF00FF),
			2 => Bits(value),
			_ => (uint)(short)(value << 8 | value >> 8 & 0xFF)
		};

		static uint Bits(uint value)
		{
			value = value >> 1 & 0x55555555 | (value & 0x55555555) << 1;
			value = value >> 2 & 0x33333333 | (value & 0x33333333) << 2;
			value = value >> 4 & 0x0F0F0F0F | (value & 0x0F0F0F0F) << 4;
			value = value >> 8 & 0x00FF00FF | (value & 0x00FF00FF) << 8;
			return value >> 16 | value << 16;
		}
	}

	private static void CountZeros(Cpu c, ref Insn i) => c.R[i.Rd] = (uint)BitOperations.LeadingZeroCount(c.R[i.Rm]);

	private static void Select(Cpu c, ref Insn i)
	{
		uint result = 0;
		for (int k = 0; k < 4; k++)
			result |= ((c.Ge >> k & 1) != 0 ? c.R[i.Rn] : c.R[i.Rm]) & 0xFFu << 8 * k;
		c.R[i.Rd] = result;
	}

	//Bit fields: Amount is the lowest bit, Aux the width.
	private static void ExtractSigned(Cpu c, ref Insn i) => c.R[i.Rd] = (uint)((int)(c.R[i.Rn] << (int)(32 - i.Amount - i.Aux)) >> (int)(32 - i.Aux));

	private static void Extract(Cpu c, ref Insn i) => c.R[i.Rd] = c.R[i.Rn] << (int)(32 - i.Amount - i.Aux) >> (int)(32 - i.Aux);

	private static void Insert(Cpu c, ref Insn i)
	{
		uint mask = uint.MaxValue >> (int)(32 - i.Aux) << i.Amount;
		uint from = i.Rn == 15 ? 0 : c.R[i.Rn];
		c.R[i.Rd] = c.R[i.Rd] & ~mask | from << i.Amount & mask;
	}

	private static void PackHalves(Cpu c, ref Insn i)
	{
		bool unused = false;
		uint shifted = Shifts(c.R[i.Rm], i.Shift, i.Amount, ref unused);
		c.R[i.Rd] = i.Aux != 0 ? c.R[i.Rn] & 0xFFFF0000 | shifted & 0xFFFF : shifted & 0xFFFF0000 | c.R[i.Rn] & 0xFFFF;
	}

	private uint Saturate(long value, long low, long high)
	{
		if (value < low)
		{
			Q = true;
			return (uint)low;
		}
		if (value > high)
		{
			Q = true;
			return (uint)high;
		}
		return (uint)value;
	}

	private static void SaturateSigned(Cpu c, ref Insn i)
	{
		bool unused = false;
		int value = (int)Shifts(c.R[i.Rn], i.Shift, i.Amount, ref unused);
		c.R[i.Rd] = c.Saturate(value, -(1L << (int)i.Aux - 1), (1L << (int)i.Aux - 1) - 1);
	}

	private static void SaturateUnsigned(Cpu c, ref Insn i)
	{
		bool unused = false;
		int value = (int)Shifts(c.R[i.Rn], i.Shift, i.Amount, ref unused);
		c.R[i.Rd] = c.Saturate(value, 0, (1L << (int)i.Aux) - 1);
	}

	private static void SaturateHalvesSigned(Cpu c, ref Insn i)
	{
		long low = -(1L << (int)i.Aux - 1), high = -low - 1;
		uint value = c.R[i.Rn];
		uint bottom = c.Saturate((short)value, low, high) & 0xFFFF;
		c.R[i.Rd] = c.Saturate((short)(value >> 16), low, high) << 16 | bottom;
	}

	private static void SaturateHalvesUnsigned(Cpu c, ref Insn i)
	{
		long high = (1L << (int)i.Aux) - 1;
		uint value = c.R[i.Rn];
		uint bottom = c.Saturate((short)value, 0, high);
		c.R[i.Rd] = c.Saturate((short)(value >> 16), 0, high) << 16 | bottom;
	}

	//QADD, QDADD, QSUB and QDSUB, by Aux: bit 0 doubles Rn first, bit 1 subtracts.
	private static void SaturatingAdd(Cpu c, ref Insn i)
	{
		long n = (int)c.R[i.Rn];
		if ((i.Aux & 1) != 0)
			n = (int)c.Saturate(n * 2, int.MinValue, int.MaxValue);
		long m = (int)c.R[i.Rm];
		c.R[i.Rd] = c.Saturate((i.Aux & 2) != 0 ? m - n : m + n, int.MinValue, int.MaxValue);
	}

	//The parallel adds and subtracts: Imm is the operation, ADD8, ADD16, ASX, (none), SUB8, SUB16 and SAX as the encoding numbers them, and Aux how each result is made: signed, saturated, halved, then the unsigned three.
	private static void Parallel(Cpu c, ref Insn i)
	{
		uint n = c.R[i.Rn], m = c.R[i.Rm];
		bool unsigned = (i.Aux & 4) != 0;
		uint kind = i.Aux & 3;
		uint ge = 0, result = 0;
		if (i.Imm is 0 or 4)
		{
			for (int k = 0; k < 4; k++)
			{
				int a = unsigned ? (byte)(n >> 8 * k) : (sbyte)(n >> 8 * k);
				int b = unsigned ? (byte)(m >> 8 * k) : (sbyte)(m >> 8 * k);
				int sum = i.Imm == 0 ? a + b : a - b;
				bool carried = unsigned ? i.Imm == 0 ? sum >= 0x100 : sum >= 0 : sum >= 0;
				if (carried)
					ge |= 1u << k;
				int made = kind switch
				{
					0 => sum,
					1 => unsigned ? Math.Clamp(sum, 0, 255) : Math.Clamp(sum, -128, 127),
					_ => sum >> 1
				};
				result |= (uint)(byte)made << 8 * k;
			}
		}
		else
		{
			bool cross = i.Imm is 2 or 6;
			for (int k = 0; k < 2; k++)
			{
				int other = cross ? 1 - k : k;
				int a = unsigned ? (ushort)(n >> 16 * k) : (short)(n >> 16 * k);
				int b = unsigned ? (ushort)(m >> 16 * other) : (short)(m >> 16 * other);
				bool adds = i.Imm switch
				{
					1 => true,
					5 => false,
					2 => k == 1,
					_ => k == 0
				};
				int sum = adds ? a + b : a - b;
				bool carried = unsigned ? adds ? sum >= 0x10000 : sum >= 0 : sum >= 0;
				if (carried)
					ge |= 3u << 2 * k;
				int made = kind switch
				{
					0 => sum,
					1 => unsigned ? Math.Clamp(sum, 0, 65535) : Math.Clamp(sum, -32768, 32767),
					_ => sum >> 1
				};
				result |= (uint)(ushort)made << 16 * k;
			}
		}
		if (kind == 0)
			c.Ge = ge;
		c.R[i.Rd] = result;
	}

	private static void Multiply(Cpu c, ref Insn i) => c.R[i.Rd] = c.R[i.Rn] * c.R[i.Rm];

	private static void MultiplyFlags(Cpu c, ref Insn i)
	{
		uint result = c.R[i.Rn] * c.R[i.Rm];
		c.N = (int)result < 0;
		c.Z = result == 0;
		c.R[i.Rd] = result;
	}

	private static void MultiplyAdd(Cpu c, ref Insn i) => c.R[i.Rd] = c.R[i.Ra] + c.R[i.Rn] * c.R[i.Rm];

	private static void MultiplySubtract(Cpu c, ref Insn i) => c.R[i.Rd] = c.R[i.Ra] - c.R[i.Rn] * c.R[i.Rm];

	private static int Top(uint value, uint top) => top != 0 ? (int)value >> 16 : (short)value;

	//An accumulator of PC is none.
	private long Accumulator(int register) => register == 15 ? 0 : (int)R[register];

	private uint Accumulated(long value)
	{
		if (value != (int)value)
			Q = true;
		return (uint)value;
	}

	private static void MultiplyHalves(Cpu c, ref Insn i) => c.R[i.Rd] = c.Accumulated(c.Accumulator(i.Ra) + (long)Top(c.R[i.Rn], i.Aux >> 1) * Top(c.R[i.Rm], i.Aux & 1));

	private static void MultiplyWordHalf(Cpu c, ref Insn i) => c.R[i.Rd] = c.Accumulated(c.Accumulator(i.Ra) + ((long)(int)c.R[i.Rn] * Top(c.R[i.Rm], i.Aux) >> 16));

	//SMLAD and SMLSD: Aux bit 0 swaps Rm's halves, bit 1 subtracts.
	private long Dual(ref Insn i)
	{
		uint m = (i.Aux & 1) != 0 ? BitOperations.RotateRight(R[i.Rm], 16) : R[i.Rm];
		long low = (long)(short)R[i.Rn] * (short)m;
		long high = (long)((int)R[i.Rn] >> 16) * ((int)m >> 16);
		return (i.Aux & 2) != 0 ? low - high : low + high;
	}

	private static void MultiplyDual(Cpu c, ref Insn i) => c.R[i.Rd] = c.Accumulated(c.Dual(ref i) + c.Accumulator(i.Ra));

	//SMMLA and SMMLS: Aux bit 0 rounds, bit 1 subtracts.
	private static void MultiplyMost(Cpu c, ref Insn i)
	{
		long sum = i.Ra == 15 ? 0 : (long)(int)c.R[i.Ra] << 32;
		long product = (long)(int)c.R[i.Rn] * (int)c.R[i.Rm];
		sum = (i.Aux & 2) != 0 ? sum - product : sum + product;
		if ((i.Aux & 1) != 0)
			sum += 0x80000000;
		c.R[i.Rd] = (uint)(sum >> 32);
	}

	private static void Differences(Cpu c, ref Insn i)
	{
		uint n = c.R[i.Rn], m = c.R[i.Rm], sum = i.Ra == 15 ? 0 : c.R[i.Ra];
		for (int k = 0; k < 32; k += 8)
			sum += (uint)Math.Abs((int)(byte)(n >> k) - (byte)(m >> k));
		c.R[i.Rd] = sum;
	}

	private ulong Long(ref Insn i) => (ulong)R[i.Rd] << 32 | R[i.Ra];

	private void Long(ref Insn i, ulong value)
	{
		R[i.Ra] = (uint)value;
		R[i.Rd] = (uint)(value >> 32);
	}

	private static void MultiplyLongSigned(Cpu c, ref Insn i) => c.Long(ref i, (ulong)((long)(int)c.R[i.Rn] * (int)c.R[i.Rm]));

	private static void MultiplyLong(Cpu c, ref Insn i) => c.Long(ref i, (ulong)c.R[i.Rn] * c.R[i.Rm]);

	private static void MultiplyAddLongSigned(Cpu c, ref Insn i) => c.Long(ref i, c.Long(ref i) + (ulong)((long)(int)c.R[i.Rn] * (int)c.R[i.Rm]));

	private static void MultiplyAddLong(Cpu c, ref Insn i) => c.Long(ref i, c.Long(ref i) + (ulong)c.R[i.Rn] * c.R[i.Rm]);

	private static void MultiplyAddAddLong(Cpu c, ref Insn i) => c.Long(ref i, (ulong)c.R[i.Rn] * c.R[i.Rm] + c.R[i.Rd] + c.R[i.Ra]);

	private static void MultiplyHalvesLong(Cpu c, ref Insn i) => c.Long(ref i, c.Long(ref i) + (ulong)((long)Top(c.R[i.Rn], i.Aux >> 1) * Top(c.R[i.Rm], i.Aux & 1)));

	private static void MultiplyDualLong(Cpu c, ref Insn i) => c.Long(ref i, c.Long(ref i) + (ulong)c.Dual(ref i));

	private static void DivideSigned(Cpu c, ref Insn i)
	{
		int n = (int)c.R[i.Rn], m = (int)c.R[i.Rm];
		c.R[i.Rd] = m == 0 ? c.DivideByZero() : n == int.MinValue && m == -1 ? 0x80000000 : (uint)(n / m);
	}

	private static void Divide(Cpu c, ref Insn i)
	{
		uint m = c.R[i.Rm];
		c.R[i.Rd] = m == 0 ? c.DivideByZero() : c.R[i.Rn] / m;
	}

	private uint DivideByZero() => System.DivideTraps ? throw new CpuFault(FaultKind.DivideByZero) : 0u;
}
