using System;
using System.Numerics;
using System.Runtime.CompilerServices;

namespace Synth;

//The FPU: FPv5 on the M7 and single precision FPv4 on the M4. It rounds to nearest, and keeps FPSCR's invalid, divide by zero and overflow flags; underflow and inexact are not kept.
public sealed unsafe partial class Cpu
{
	private const uint Invalid = 1;
	private const uint ByZero = 2;
	private const uint Overflow = 4;
	private const uint DefaultNan = 1 << 25;

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	internal void FpuOn()
	{
		if (!System.FpuOn)
			throw new CpuFault(FaultKind.NoCoprocessor);
		_control |= 4;
		_state->Floats = true;
	}

	[MethodImpl(MethodImplOptions.AggressiveInlining)]
	private ref ulong D(int number) => ref Unsafe.As<uint, ulong>(ref S[number * 2]);

	//The two widths, so each operation is written once.
	private interface IWidth<T> where T : struct, IBinaryFloatingPointIeee754<T>
	{
		static abstract T Get(Cpu c, int register);
		static abstract void Set(Cpu c, int register, T value);
		static abstract bool Signals(T nan);
		static abstract T Quiet(T nan);
		static abstract T Default { get; }
	}

	private readonly struct Single : IWidth<float>
	{
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static float Get(Cpu c, int register) => BitConverter.UInt32BitsToSingle(c.S[register]);

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static void Set(Cpu c, int register, float value) => c.S[register] = BitConverter.SingleToUInt32Bits(value);

		public static bool Signals(float nan) => (BitConverter.SingleToUInt32Bits(nan) & 1u << 22) == 0;
		public static float Quiet(float nan) => BitConverter.UInt32BitsToSingle(BitConverter.SingleToUInt32Bits(nan) | 1u << 22);
		public static float Default => BitConverter.UInt32BitsToSingle(0x7FC00000);
	}

	private readonly struct Double : IWidth<double>
	{
		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static double Get(Cpu c, int register) => BitConverter.UInt64BitsToDouble(c.D(register));

		[MethodImpl(MethodImplOptions.AggressiveInlining)]
		public static void Set(Cpu c, int register, double value) => c.D(register) = BitConverter.DoubleToUInt64Bits(value);

		public static bool Signals(double nan) => (BitConverter.DoubleToUInt64Bits(nan) & 1ul << 51) == 0;
		public static double Quiet(double nan) => BitConverter.UInt64BitsToDouble(BitConverter.DoubleToUInt64Bits(nan) | 1ul << 51);
		public static double Default => BitConverter.UInt64BitsToDouble(0x7FF8000000000000);
	}

	//The result of an operation that made a NaN: the first signaling operand, or else the first quiet one, or else the default.
	private T Nan<T, TWidth>(T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		T made = TWidth.Default;
		bool signaled = false;
		if (T.IsNaN(b))
		{
			made = TWidth.Quiet(b);
			signaled = TWidth.Signals(b);
		}
		if (T.IsNaN(a) && (TWidth.Signals(a) || !signaled))
		{
			made = TWidth.Quiet(a);
			signaled |= TWidth.Signals(a);
		}
		if (signaled || !T.IsNaN(a) && !T.IsNaN(b))
			Fpscr |= Invalid;
		return (Fpscr & DefaultNan) != 0 ? TWidth.Default : made;
	}

	private T Checked<T, TWidth>(T result, T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		if (T.IsFinite(result))
			return result;
		if (T.IsNaN(result))
			return Nan<T, TWidth>(a, b);
		if (T.IsFinite(a) && T.IsFinite(b))
			Fpscr |= Overflow;
		return result;
	}

	private T Sum<T, TWidth>(T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T> => Checked<T, TWidth>(a + b, a, b);

	private T Difference<T, TWidth>(T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T> => Checked<T, TWidth>(a - b, a, b);

	private T Product<T, TWidth>(T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T> => Checked<T, TWidth>(a * b, a, b);

	private T Quotient<T, TWidth>(T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		if (T.IsZero(b) && T.IsFinite(a) && !T.IsZero(a))
		{
			Fpscr |= ByZero;
			return a / b;
		}
		return Checked<T, TWidth>(a / b, a, b);
	}

	private T Fused<T, TWidth>(T add, T a, T b) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		T result = T.FusedMultiplyAdd(a, b, add);
		if (T.IsFinite(result))
			return result;
		if (!T.IsNaN(result))
		{
			if (T.IsFinite(add) && T.IsFinite(a) && T.IsFinite(b))
				Fpscr |= Overflow;
			return result;
		}
		bool invalid = T.IsInfinity(a) && T.IsZero(b) || T.IsZero(a) && T.IsInfinity(b);
		if (T.IsNaN(add) && !TWidth.Signals(add) && invalid)
		{
			Fpscr |= Invalid;
			return TWidth.Default;
		}
		if (T.IsNaN(add) && (TWidth.Signals(add) || !(T.IsNaN(a) && TWidth.Signals(a)) && !(T.IsNaN(b) && TWidth.Signals(b))))
			return Nan<T, TWidth>(add, T.Zero);
		return Nan<T, TWidth>(a, b);
	}

	private static void FloatArithmetic<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T n = TWidth.Get(c, i.Rn), m = TWidth.Get(c, i.Rm);
		TWidth.Set(c, i.Rd, i.Aux switch
		{
			0 => c.Sum<T, TWidth>(n, m),
			1 => c.Difference<T, TWidth>(n, m),
			2 => c.Product<T, TWidth>(n, m),
			3 => -c.Product<T, TWidth>(n, m),
			_ => c.Quotient<T, TWidth>(n, m)
		});
	}

	//VMLA, VMLS, VNMLS and VNMLA round the product and then the sum: Aux bit 0 negates the product, bit 1 the register added to.
	private static void FloatAccumulate<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T product = c.Product<T, TWidth>(TWidth.Get(c, i.Rn), TWidth.Get(c, i.Rm));
		T add = TWidth.Get(c, i.Rd);
		TWidth.Set(c, i.Rd, c.Sum<T, TWidth>((i.Aux & 2) != 0 ? -add : add, (i.Aux & 1) != 0 ? -product : product));
	}

	//VFMA, VFMS, VFNMS and VFNMA round once, the same bits of Aux negating.
	private static void FloatFused<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T n = TWidth.Get(c, i.Rn), add = TWidth.Get(c, i.Rd);
		TWidth.Set(c, i.Rd, c.Fused<T, TWidth>((i.Aux & 2) != 0 ? -add : add, (i.Aux & 1) != 0 ? -n : n, TWidth.Get(c, i.Rm)));
	}

	private static void FloatMove<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T m = TWidth.Get(c, i.Rm);
		TWidth.Set(c, i.Rd, i.Aux switch
		{
			0 => m,
			1 => T.Abs(m),
			_ => -m
		});
	}

	private static void FloatRoot<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T m = TWidth.Get(c, i.Rm);
		TWidth.Set(c, i.Rd, T.IsNaN(m) ? c.Nan<T, TWidth>(m, T.Zero) : m < T.Zero ? c.Nan<T, TWidth>(T.Zero, T.Zero) : T.Sqrt(m));
	}

	private static void FloatConstant(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.S[i.Rd] = i.Imm;
	}

	private static void DoubleConstant(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.D(i.Rd) = (ulong)i.Imm << 32;
	}

	//Aux bit 0 compares with zero, and bit 1 makes a quiet NaN invalid too.
	private static void FloatCompare<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T a = TWidth.Get(c, i.Rd), b = (i.Aux & 1) != 0 ? T.Zero : TWidth.Get(c, i.Rm);
		uint flags;
		if (T.IsNaN(a) || T.IsNaN(b))
		{
			flags = 3;
			if ((i.Aux & 2) != 0 || T.IsNaN(a) && TWidth.Signals(a) || T.IsNaN(b) && TWidth.Signals(b))
				c.Fpscr |= Invalid;
		}
		else
			flags = a == b ? 6u : a < b ? 8u : 2u;
		c.Fpscr = c.Fpscr & 0x0FFFFFFF | flags << 28;
	}

	private static void FloatSelect<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		bool passed = i.Aux switch
		{
			0 => c.Z,
			1 => c.V,
			2 => c.N == c.V,
			_ => !c.Z && c.N == c.V
		};
		TWidth.Set(c, i.Rd, TWidth.Get(c, passed ? i.Rn : i.Rm));
	}

	//VMAXNM and VMINNM, by Aux: a number is chosen over a quiet NaN.
	private static void FloatExtreme<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T n = TWidth.Get(c, i.Rn), m = TWidth.Get(c, i.Rm);
		T result;
		if (T.IsNaN(n) && TWidth.Signals(n) || T.IsNaN(m) && TWidth.Signals(m) || T.IsNaN(n) && T.IsNaN(m))
			result = c.Nan<T, TWidth>(n, m);
		else if (T.IsNaN(n))
			result = m;
		else if (T.IsNaN(m))
			result = n;
		else if (n == m)
			result = T.IsNegative(n) == (i.Aux != 0) ? n : m;
		else
			result = n < m == (i.Aux != 0) ? n : m;
		TWidth.Set(c, i.Rd, result);
	}

	//How a number is made whole: 0 to nearest with ties away, 1 to nearest with ties even, 2 up, 3 down, 4 toward zero, 5 as FPSCR says.
	private T Whole<T>(T value, uint how) where T : struct, IBinaryFloatingPointIeee754<T>
	{
		if (how == 5)
			how = (Fpscr >> 22 & 3) switch
			{
				0 => 1,
				1 => 2,
				2 => 3,
				_ => 4
			};
		return how switch
		{
			0 => T.Round(value, MidpointRounding.AwayFromZero),
			1 => T.Round(value, MidpointRounding.ToEven),
			2 => T.Ceiling(value),
			3 => T.Floor(value),
			_ => T.Truncate(value)
		};
	}

	private static void FloatRound<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		T m = TWidth.Get(c, i.Rm);
		TWidth.Set(c, i.Rd, T.IsNaN(m) ? c.Nan<T, TWidth>(m, T.Zero) : T.CopySign(c.Whole(m, i.Aux), m));
	}

	private uint Integer<T, TWidth>(T value, uint how, bool signed, int fraction = 0, int size = 32) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		if (T.IsNaN(value))
		{
			Fpscr |= Invalid;
			return 0;
		}
		double whole = Whole(double.CreateChecked(value) * Math.ScaleB(1, fraction), how);
		double low = signed ? -Math.ScaleB(1, size - 1) : 0;
		double high = Math.ScaleB(1, signed ? size - 1 : size) - 1;
		if (whole < low || whole > high)
		{
			Fpscr |= Invalid;
			whole = whole < low ? low : high;
		}
		return (uint)(long)whole;
	}

	//Float to integer, in an S register: Aux is how it is rounded, and Imm whether it is signed.
	private static void FloatToInteger<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		c.S[i.Rd] = c.Integer<T, TWidth>(TWidth.Get(c, i.Rm), i.Aux, i.Imm != 0);
	}

	private static void IntegerToFloat<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		TWidth.Set(c, i.Rd, i.Imm != 0 ? T.CreateChecked((int)c.S[i.Rm]) : T.CreateChecked(c.S[i.Rm]));
	}

	//To and from fixed point, in place: Amount is the bits after the point, Rm the size, Imm whether it is signed.
	private static void FloatToFixed<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		uint value = c.Integer<T, TWidth>(TWidth.Get(c, i.Rd), 4, i.Imm != 0, (sbyte)i.Amount, i.Rm);
		if (typeof(T) == typeof(double))
			c.D(i.Rd) = i.Imm != 0 ? (ulong)(int)value : value;
		else
			c.S[i.Rd] = value;
	}

	private static void FixedToFloat<T, TWidth>(Cpu c, ref Insn i) where T : struct, IBinaryFloatingPointIeee754<T> where TWidth : struct, IWidth<T>
	{
		c.FpuOn();
		uint bits = typeof(T) == typeof(double) ? (uint)c.D(i.Rd) : c.S[i.Rd];
		double value = i.Rm == 16 ? i.Imm != 0 ? (short)bits : (ushort)bits : i.Imm != 0 ? (int)bits : bits;
		TWidth.Set(c, i.Rd, T.CreateChecked(value * Math.ScaleB(1, -(sbyte)i.Amount)));
	}

	private static void SingleToDouble(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint bits = c.S[i.Rm];
		float value = BitConverter.UInt32BitsToSingle(bits);
		if (float.IsNaN(value))
		{
			if (Single.Signals(value))
				c.Fpscr |= Invalid;
			c.D(i.Rd) = (c.Fpscr & DefaultNan) != 0 ? 0x7FF8000000000000 : (ulong)(bits & 1u << 31) << 32 | 0x7FF8000000000000 | (ulong)(bits & 0x3FFFFF) << 29;
			return;
		}
		Double.Set(c, i.Rd, value);
	}

	private static void DoubleToSingle(Cpu c, ref Insn i)
	{
		c.FpuOn();
		ulong bits = c.D(i.Rm);
		double value = BitConverter.UInt64BitsToDouble(bits);
		if (double.IsNaN(value))
		{
			if (Double.Signals(value))
				c.Fpscr |= Invalid;
			c.S[i.Rd] = (c.Fpscr & DefaultNan) != 0 ? 0x7FC00000 : (uint)(bits >> 32) & 1u << 31 | 0x7FC00000 | (uint)(bits >> 29) & 0x3FFFFF;
			return;
		}
		float made = (float)value;
		if (float.IsInfinity(made) && double.IsFinite(value))
			c.Fpscr |= Overflow;
		Single.Set(c, i.Rd, made);
	}

	//Half precision in half of an S register: Aux bit 0 is the top half, and bit 1 that the other side is a double.
	private static void HalfToFloat(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint bits = c.S[i.Rm] >> ((i.Aux & 1) != 0 ? 16 : 0) & 0xFFFF;
		global::System.Half half = BitConverter.UInt16BitsToHalf((ushort)bits);
		bool wide = (i.Aux & 2) != 0;
		if (global::System.Half.IsNaN(half))
		{
			if ((bits & 0x200) == 0)
				c.Fpscr |= Invalid;
			bool plain = (c.Fpscr & DefaultNan) != 0;
			if (wide)
				c.D(i.Rd) = plain ? 0x7FF8000000000000 : (ulong)(bits & 0x8000) << 48 | 0x7FF8000000000000 | (ulong)(bits & 0x1FF) << 42;
			else
				c.S[i.Rd] = plain ? 0x7FC00000 : (bits & 0x8000) << 16 | 0x7FC00000 | (bits & 0x1FF) << 13;
			return;
		}
		if (wide)
			Double.Set(c, i.Rd, (double)half);
		else
			Single.Set(c, i.Rd, (float)half);
	}

	private static void FloatToHalf(Cpu c, ref Insn i)
	{
		c.FpuOn();
		bool wide = (i.Aux & 2) != 0;
		double value = wide ? Double.Get(c, i.Rm) : Single.Get(c, i.Rm);
		uint made;
		if (double.IsNaN(value))
		{
			bool signals = wide ? Double.Signals(value) : Single.Signals(Single.Get(c, i.Rm));
			if (signals)
				c.Fpscr |= Invalid;
			uint kept = wide ? (uint)(c.D(i.Rm) >> 42) & 0x1FF | (uint)(c.D(i.Rm) >> 48) & 0x8000 : c.S[i.Rm] >> 13 & 0x1FF | c.S[i.Rm] >> 16 & 0x8000;
			made = (c.Fpscr & DefaultNan) != 0 ? 0x7E00 : 0x7E00 | kept;
		}
		else
		{
			global::System.Half half = (global::System.Half)value;
			if (global::System.Half.IsInfinity(half) && double.IsFinite(value))
				c.Fpscr |= Overflow;
			made = BitConverter.HalfToUInt16Bits(half);
		}
		c.S[i.Rd] = (i.Aux & 1) != 0 ? c.S[i.Rd] & 0xFFFF | made << 16 : c.S[i.Rd] & 0xFFFF0000 | made;
	}

	private static void FloatFromCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.S[i.Rn] = c.R[i.Rd];
	}

	private static void FloatToCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.R[i.Rd] = c.S[i.Rn];
	}

	//Two core registers and two S registers in a row, or one D register.
	private static void PairFromCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.S[i.Rm] = c.R[i.Rd];
		c.S[i.Rm + 1] = c.R[i.Rn];
	}

	private static void PairToCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.R[i.Rd] = c.S[i.Rm];
		c.R[i.Rn] = c.S[i.Rm + 1];
	}

	private static void StatusToCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		if (i.Rd == 15)
			c.Flags(c.Fpscr & 0xF0000000 | (c.Q ? 1u << 27 : 0));
		else
			c.R[i.Rd] = c.Fpscr;
	}

	private static void StatusFromCore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint value = c.R[i.Rd] & 0xF7C0009F;
		if ((value & 0x05C00000) != 0)
			throw new NotModeled($"{c.Name}: FPSCR 0x{value:x8} at 0x{c.At:x8}: Synth rounds to nearest, keeps denormals and has IEEE half precision only");
		c.Fpscr = value;
	}

	//Rn is the base, or PC when Imm is already the address; Rd counts S registers.
	private static void FloatLoad(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.S[i.Rd] = c.Bus.Read32(Aligned(i.Rn == 15 ? i.Imm : c.R[i.Rn] + i.Imm));
	}

	private static void FloatStore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		c.Bus.Write32(Aligned(c.R[i.Rn] + i.Imm), c.S[i.Rd]);
	}

	private static void DoubleLoad(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint address = Aligned(i.Rn == 15 ? i.Imm : c.R[i.Rn] + i.Imm);
		uint low = c.Bus.Read32(address);
		c.S[i.Rd + 1] = c.Bus.Read32(address + 4);
		c.S[i.Rd] = low;
	}

	private static void DoubleStore(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint address = Aligned(c.R[i.Rn] + i.Imm);
		c.Bus.Write32(address, c.S[i.Rd]);
		c.Bus.Write32(address + 4, c.S[i.Rd + 1]);
	}

	//VLDM and VSTM, so VPUSH and VPOP too: Imm S registers from Rd, Aux whether the base is written back, Amount whether they go below it.
	private static void FloatLoadMany(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint size = i.Imm * 4;
		uint start = c.R[i.Rn];
		uint address = Aligned(i.Amount != 0 ? start - size : start);
		c.Cycles += i.Imm >> 1;
		for (uint k = 0; k < i.Imm; k++)
			c.S[i.Rd + (int)k] = c.Bus.Read32(address + k * 4);
		if (i.Aux != 0)
			c.R[i.Rn] = i.Amount != 0 ? start - size : start + size;
	}

	private static void FloatStoreMany(Cpu c, ref Insn i)
	{
		c.FpuOn();
		uint size = i.Imm * 4;
		uint start = c.R[i.Rn];
		uint address = Aligned(i.Amount != 0 ? start - size : start);
		c.Cycles += i.Imm >> 1;
		for (uint k = 0; k < i.Imm; k++)
			c.Bus.Write32(address + k * 4, c.S[i.Rd + (int)k]);
		if (i.Aux != 0)
			c.R[i.Rn] = i.Amount != 0 ? start - size : start + size;
	}
}
