using System;

namespace Synth;

//An x64 register, by the number instructions give it.
internal enum X
{
	Ax,
	Cx,
	Dx,
	Bx,
	Sp,
	Bp,
	Si,
	Di,
	R8,
	R9,
	R10,
	R11
}

//Memory an x64 instruction names: a register, a second one added when Index is not -1, and a displacement.
internal readonly record struct Place(X Base, int Displacement, int Index = -1);

//The two-operand integer instructions, by the number their encodings share.
internal enum Alu
{
	Add,
	Or,
	Adc,
	Sbb,
	And,
	Sub,
	Xor,
	Cmp
}

internal enum ShiftOp
{
	Ror = 1,
	Rcr = 3,
	Shl = 4,
	Shr = 5,
	Sar = 7
}

//x64's conditions, by the number jcc, setcc and cmovcc share.
internal enum When
{
	Overflow,
	NoOverflow,
	Below,
	AboveOrEqual,
	Equal,
	NotEqual,
	BelowOrEqual,
	Above,
	Negative,
	NotNegative,
	Parity,
	NoParity,
	Less,
	GreaterOrEqual,
	LessOrEqual,
	Greater
}

//Writes x64 instructions, one after another. It has the ones the Translator uses, on 32 bits unless a name says otherwise.
internal unsafe struct Assembler(byte* at)
{
	public byte* Here = at;

	private void Byte(int value) => *Here++ = (byte)value;

	private void Word(int value)
	{
		*(int*)Here = value;
		Here += 4;
	}

	//An instruction's prefix, REX, opcode and operands, the second in memory. The opcode is up to three bytes, the first in its lowest.
	private void Encode(int prefix, bool wide, int opcode, int register, Place m)
	{
		if (prefix != 0)
			Byte(prefix);
		int rex = (wide ? 8 : 0) | (register >> 3) << 2 | (m.Index >= 8 ? 2 : 0) | (int)m.Base >> 3;
		if (rex != 0)
			Byte(0x40 | rex);
		Opcode(opcode);
		int low = (int)m.Base & 7;
		int mode = m.Displacement == 0 && low != 5 ? 0 : m.Displacement == (sbyte)m.Displacement ? 1 : 2;
		bool scaled = m.Index >= 0 || low == 4;
		Byte(mode << 6 | (register & 7) << 3 | (scaled ? 4 : low));
		if (scaled)
			Byte((m.Index >= 0 ? m.Index & 7 : 4) << 3 | low);
		if (mode == 1)
			Byte(m.Displacement);
		else if (mode == 2)
			Word(m.Displacement);
	}

	private void Encode(int prefix, bool wide, int opcode, int register, int other)
	{
		if (prefix != 0)
			Byte(prefix);
		int rex = (wide ? 8 : 0) | (register >> 3) << 2 | other >> 3;
		if (rex != 0)
			Byte(0x40 | rex);
		Opcode(opcode);
		Byte(0xC0 | (register & 7) << 3 | other & 7);
	}

	private void Opcode(int opcode)
	{
		do
		{
			Byte(opcode);
			opcode >>= 8;
		} while (opcode != 0);
	}

	public void Load(X to, Place from) => Encode(0, false, 0x8B, (int)to, from);
	public void LoadWide(X to, Place from) => Encode(0, true, 0x8B, (int)to, from);
	public void Store(Place to, X from) => Encode(0, false, 0x89, (int)from, to);
	public void StoreWide(Place to, X from) => Encode(0, true, 0x89, (int)from, to);
	public void StoreHalf(Place to, X from) => Encode(0x66, false, 0x89, (int)from, to);

	//The lowest byte of AX, CX, DX or BX.
	public void StoreByte(Place to, X from) => Encode(0, false, 0x88, (int)from, to);

	public void LoadByte(X to, Place from) => Encode(0, false, 0xB60F, (int)to, from);
	public void LoadHalf(X to, Place from) => Encode(0, false, 0xB70F, (int)to, from);
	public void LoadSignedByte(X to, Place from) => Encode(0, false, 0xBE0F, (int)to, from);
	public void LoadSignedHalf(X to, Place from) => Encode(0, false, 0xBF0F, (int)to, from);

	public void Store(Place to, uint value)
	{
		Encode(0, false, 0xC7, 0, to);
		Word((int)value);
	}

	public void StoreByte(Place to, int value)
	{
		Encode(0, false, 0xC6, 0, to);
		Byte(value);
	}

	public void Move(X to, X from) => Encode(0, false, 0x8B, (int)to, (int)from);
	public void MoveWide(X to, X from) => Encode(0, true, 0x8B, (int)to, (int)from);
	public void Byte(X to, X from) => Encode(0, false, 0xB60F, (int)to, (int)from);
	public void Half(X to, X from) => Encode(0, false, 0xB70F, (int)to, (int)from);
	public void SignedByte(X to, X from) => Encode(0, false, 0xBE0F, (int)to, (int)from);
	public void SignedHalf(X to, X from) => Encode(0, false, 0xBF0F, (int)to, (int)from);

	//The 32 bits of a register as 64 signed ones.
	public void SignedWord(X to, X from) => Encode(0, true, 0x63, (int)to, (int)from);

	public void Move(X to, uint value)
	{
		if ((int)to >= 8)
			Byte(0x41);
		Byte(0xB8 | (int)to & 7);
		Word((int)value);
	}

	public void MoveWide(X to, nint value)
	{
		Byte(0x48 | (int)to >> 3);
		Byte(0xB8 | (int)to & 7);
		*(nint*)Here = value;
		Here += 8;
	}

	public void Do(Alu what, X to, X from) => Encode(0, false, (int)what << 3 | 3, (int)to, (int)from);
	public void Do(Alu what, X to, Place from) => Encode(0, false, (int)what << 3 | 3, (int)to, from);
	public void DoWide(Alu what, X to, X from) => Encode(0, true, (int)what << 3 | 3, (int)to, (int)from);
	public void DoWide(Alu what, X to, Place from) => Encode(0, true, (int)what << 3 | 3, (int)to, from);

	public void Do(Alu what, X to, uint value) => DoValue(what, false, to, value);
	public void DoWide(Alu what, X to, uint value) => DoValue(what, true, to, value);

	private void DoValue(Alu what, bool wide, X to, uint value)
	{
		bool small = (int)value == (sbyte)value;
		Encode(0, wide, small ? 0x83 : 0x81, (int)what, (int)to);
		if (small)
			Byte((int)value);
		else
			Word((int)value);
	}

	public void Do(Alu what, Place to, uint value)
	{
		bool small = (int)value == (sbyte)value;
		Encode(0, false, small ? 0x83 : 0x81, (int)what, to);
		if (small)
			Byte((int)value);
		else
			Word((int)value);
	}

	public void DoByte(Alu what, X to, Place from) => Encode(0, false, (int)what << 3 | 2, (int)to, from);

	public void DoByte(Alu what, X to, int value)
	{
		Encode(0, false, 0x80, (int)what, (int)to);
		Byte(value);
	}

	public void CompareByte(Place with, int value)
	{
		Encode(0, false, 0x80, (int)Alu.Cmp, with);
		Byte(value);
	}

	public void Test(X a, X b) => Encode(0, false, 0x85, (int)b, (int)a);

	public void Test(X a, uint value)
	{
		Encode(0, false, 0xF7, 0, (int)a);
		Word((int)value);
	}

	public void Shift(ShiftOp how, X what, int by)
	{
		Encode(0, false, 0xC1, (int)how, (int)what);
		Byte(by);
	}

	public void ShiftWide(ShiftOp how, X what, int by)
	{
		Encode(0, true, 0xC1, (int)how, (int)what);
		Byte(by);
	}

	//By CL, of which the lowest 5 bits count.
	public void Shift(ShiftOp how, X what) => Encode(0, false, 0xD3, (int)how, (int)what);

	public void Not(X what) => Encode(0, false, 0xF7, 2, (int)what);
	public void Negate(X what) => Encode(0, false, 0xF7, 3, (int)what);

	//EDX:EAX is EAX by an operand, or EAX and the rest EDX are EDX:EAX over one.
	public void Multiply(Place by) => Encode(0, false, 0xF7, 4, by);
	public void MultiplySigned(Place by) => Encode(0, false, 0xF7, 5, by);
	public void Divide(X by) => Encode(0, false, 0xF7, 6, (int)by);
	public void DivideSigned(X by) => Encode(0, false, 0xF7, 7, (int)by);
	public void SignIntoDx() => Byte(0x99);

	public void Multiply(X to, Place by) => Encode(0, false, 0xAF0F, (int)to, by);
	public void Multiply(X to, X by) => Encode(0, false, 0xAF0F, (int)to, (int)by);
	public void CountZeros(X to, Place from) => Encode(0xF3, false, 0xBD0F, (int)to, from);

	public void Reverse(X what)
	{
		Byte(0x0F);
		Byte(0xC8 | (int)what);
	}

	//Puts a bit of a register in the carry.
	public void TakeBit(X from, int bit)
	{
		Encode(0, false, 0xBA0F, 4, (int)from);
		Byte(bit);
	}

	public void ClearBit(bool wide, X of, int bit)
	{
		Encode(0, wide, 0xBA0F, 6, (int)of);
		Byte(bit);
	}

	public void ChangeBit(bool wide, X of, int bit)
	{
		Encode(0, wide, 0xBA0F, 7, (int)of);
		Byte(bit);
	}

	public void Address(X to, Place of) => Encode(0, false, 0x8D, (int)to, of);
	public void AddressWide(X to, Place of) => Encode(0, true, 0x8D, (int)to, of);

	public void Set(When condition, Place to) => Encode(0, false, 0x900F | (int)condition << 8, 0, to);
	public void MoveIf(When condition, X to, X from) => Encode(0, false, 0x400F | (int)condition << 8, (int)to, (int)from);

	//The FPU's, by XMM register, in single precision or double.
	private static int Precision(bool wide) => wide ? 0xF2 : 0xF3;

	public void FloatLoad(bool wide, int to, Place from) => Encode(Precision(wide), false, 0x100F, to, from);
	public void FloatStore(bool wide, Place to, int from) => Encode(Precision(wide), false, 0x110F, from, to);

	//0x58 adds, 0x59 multiplies, 0x5C subtracts, 0x5E divides and 0x51 is the root.
	public void Float(bool wide, int opcode, int to, Place by) => Encode(Precision(wide), false, 0x0F | opcode << 8, to, by);
	public void Float(bool wide, int opcode, int to, int by) => Encode(Precision(wide), false, 0x0F | opcode << 8, to, by);

	public void FloatCompare(bool wide, int a, Place b) => Encode(wide ? 0x66 : 0, false, 0x2E0F, a, b);
	public void FloatCompare(bool wide, int a, int b) => Encode(wide ? 0x66 : 0, false, 0x2E0F, a, b);
	public void FloatZero(int what) => Encode(0, false, 0x570F, what, what);
	public void FloatBits(bool wide, X to, int from) => Encode(0x66, wide, 0x7E0F, from, (int)to);
	public void FloatFromBits(bool wide, int to, X from) => Encode(0x66, wide, 0x6E0F, to, (int)from);

	//From an integer of 64 bits.
	public void FloatFrom(bool wide, int to, X from) => Encode(Precision(wide), true, 0x2A0F, to, (int)from);

	//To an integer of 64 bits, toward zero or to nearest.
	public void FloatTo(bool wide, bool truncates, X to, Place from) => Encode(Precision(wide), true, truncates ? 0x2C0F : 0x2D0F, (int)to, from);

	//The other precision, from the one named.
	public void FloatConvert(bool wide, int to, Place from) => Encode(Precision(wide), false, 0x5A0F, to, from);

	//to += a * b, rounded once: VFMADD231SS or SD, on XMM registers 0 to 7.
	public void FloatFused(bool wide, int to, int a, int b)
	{
		Byte(0xC4);
		Byte(0xE2);
		Byte((wide ? 0x80 : 0) | (~a & 15) << 3 | 1);
		Byte(0xB9);
		Byte(0xC0 | to << 3 | b);
	}

	//A jump whose place Land gives it once it is known.
	public byte* Jump(When condition)
	{
		Byte(0x0F);
		Byte(0x80 | (int)condition);
		Here += 4;
		return Here;
	}

	public byte* Jump()
	{
		Byte(0xE9);
		Here += 4;
		return Here;
	}

	public readonly void Land(byte* jump) => Land(jump, Here);

	public static void Land(byte* jump, byte* to) => *(int*)(jump - 4) = checked((int)(to - jump));

	public void Jump(byte* to) => Land(Jump(), to);

	public void Jump(When condition, byte* to) => Land(Jump(condition), to);

	public void Jump(Place to) => Encode(0, false, 0xFF, 4, to);
	public void Jump(X to) => Encode(0, false, 0xFF, 4, (int)to);
	public void Return() => Byte(0xC3);
}
