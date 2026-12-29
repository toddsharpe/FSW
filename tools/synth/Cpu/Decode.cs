using System.Numerics;

namespace Synth;

//Turns an instruction's encoding into the function that runs it: Thumb-2 as ARMv7E-M defines it, the 16-bit instructions first, then the 32-bit ones by their major opcode.
public sealed unsafe partial class Cpu
{
	private void Decode(uint pc, ref Insn i, bool inIt)
	{
		uint first = Bus.Fetch(pc);
		i = default;
		i.InIt = inIt;
		if (first >> 11 >= 0x1D)
		{
			i.Size = 4;
			Wide(pc, first, Bus.Fetch(pc + 2), ref i);
		}
		else
		{
			i.Size = 2;
			Narrow(pc, first, ref i);
		}
		Waits?.Mark(this, pc, ref i);
	}

	private static void Set(ref Insn i, delegate*<Cpu, ref Insn, void> run) => i.Run = run;

	private static void Set(ref Insn i, delegate*<Cpu, ref Insn, void> run, uint rd, uint rn, uint rm, uint imm = 0)
	{
		i.Run = run;
		i.Rd = (byte)rd;
		i.Rn = (byte)rn;
		i.Rm = (byte)rm;
		i.Imm = imm;
	}

	private static void Jump(ref Insn i, uint target)
	{
		Set(ref i, &Branch, 0, 0, 0, target);
		i.Jump = Synth.Jump.Always;
	}

	private static void Jump(ref Insn i, uint condition, uint target)
	{
		Set(ref i, &BranchIf, condition, 0, 0, target);
		i.Jump = Synth.Jump.Condition;
	}

	private static uint Sign(uint value, int bits) => (uint)((int)(value << 32 - bits) >> 32 - bits);

	private static void Shifting(ref Insn i, uint type, uint amount)
	{
		i.Shift = (Shift)type;
		i.Amount = (byte)amount;
		if (type is 1 or 2 && amount == 0)
			i.Amount = 32;
		if (type == 3 && amount == 0)
			i.Shift = Shift.Rrx;
	}

	private void Narrow(uint pc, uint op, ref Insn i)
	{
		uint rd = op & 7, rn = op >> 3 & 7, rm = op >> 6 & 7;
		uint high = op >> 8 & 7, byte8 = op & 0xFF, imm5 = op >> 6 & 31;
		bool it = i.InIt;
		switch (op >> 11)
		{
			case 0 or 1 or 2:
				Set(ref i, it ? &Logic<Mov, Shifted, No> : &Logic<Mov, Shifted, Yes>, rd, 0, rn);
				Shifting(ref i, op >> 11, imm5);
				if (op >> 11 == 0 && imm5 == 0)
					i.Run = it ? &Logic<Mov, Register, No> : &Logic<Mov, Register, Yes>;
				return;
			case 3:
				if ((op & 0x400) != 0)
				{
					if ((op & 0x200) != 0)
						Set(ref i, it ? &Arithmetic<Sub, Immediate, No> : &Arithmetic<Sub, Immediate, Yes>, rd, rn, 0, rm);
					else
						Set(ref i, it ? &Arithmetic<Add, Immediate, No> : &Arithmetic<Add, Immediate, Yes>, rd, rn, 0, rm);
				}
				else if ((op & 0x200) != 0)
					Set(ref i, it ? &Arithmetic<Sub, Register, No> : &Arithmetic<Sub, Register, Yes>, rd, rn, rm);
				else
					Set(ref i, it ? &Arithmetic<Add, Register, No> : &Arithmetic<Add, Register, Yes>, rd, rn, rm);
				return;
			case 4:
				Set(ref i, it ? &Constant : &Logic<Mov, Immediate, Yes>, high, 0, 0, byte8);
				return;
			case 5:
				Set(ref i, &Compare<Sub, Immediate>, 0, high, 0, byte8);
				return;
			case 6:
				Set(ref i, it ? &Arithmetic<Add, Immediate, No> : &Arithmetic<Add, Immediate, Yes>, high, high, 0, byte8);
				return;
			case 7:
				Set(ref i, it ? &Arithmetic<Sub, Immediate, No> : &Arithmetic<Sub, Immediate, Yes>, high, high, 0, byte8);
				return;
			case 8:
				if ((op & 0x400) != 0)
					NarrowHigh(op, ref i);
				else
					NarrowData(op >> 6 & 15, rd, rn, it, ref i);
				return;
			case 9:
				Set(ref i, &Load<Word, Literal>, high, 0, 0, (pc + 4 & ~3u) + byte8 * 4);
				return;
			case 10 or 11:
				Set(ref i, (op >> 9 & 7) switch
				{
					0 => &Store<Word, Indexed>,
					1 => &Store<Half, Indexed>,
					2 => &Store<Byte, Indexed>,
					3 => &Load<SignedByte, Indexed>,
					4 => &Load<Word, Indexed>,
					5 => &Load<Half, Indexed>,
					6 => &Load<Byte, Indexed>,
					_ => &Load<SignedHalf, Indexed>
				}, rd, rn, rm);
				return;
			case 12:
				Set(ref i, &Store<Word, Offset>, rd, rn, 0, imm5 * 4);
				return;
			case 13:
				Set(ref i, &Load<Word, Offset>, rd, rn, 0, imm5 * 4);
				return;
			case 14:
				Set(ref i, &Store<Byte, Offset>, rd, rn, 0, imm5);
				return;
			case 15:
				Set(ref i, &Load<Byte, Offset>, rd, rn, 0, imm5);
				return;
			case 16:
				Set(ref i, &Store<Half, Offset>, rd, rn, 0, imm5 * 2);
				return;
			case 17:
				Set(ref i, &Load<Half, Offset>, rd, rn, 0, imm5 * 2);
				return;
			case 18:
				Set(ref i, &Store<Word, Offset>, high, 13, 0, byte8 * 4);
				return;
			case 19:
				Set(ref i, &Load<Word, Offset>, high, 13, 0, byte8 * 4);
				return;
			case 20:
				Set(ref i, &Constant, high, 0, 0, (pc + 4 & ~3u) + byte8 * 4);
				return;
			case 21:
				Set(ref i, &Arithmetic<Add, Immediate, No>, high, 13, 0, byte8 * 4);
				return;
			case 22 or 23:
				NarrowMisc(pc, op, ref i);
				return;
			case 24:
				Set(ref i, &StoreMany, 0, high, 0, byte8);
				i.Aux = 1;
				return;
			case 25:
				Set(ref i, &LoadMany, 0, high, 0, byte8);
				i.Aux = 1;
				return;
			case 26 or 27:
				uint condition = op >> 8 & 15;
				if (condition == 14)
					Set(ref i, &Undefined);
				else if (condition == 15)
					Set(ref i, &SupervisorCall);
				else
					Jump(ref i, condition, pc + 4 + Sign(byte8 << 1, 9));
				return;
			default:
				Jump(ref i, pc + 4 + Sign((op & 0x7FF) << 1, 12));
				return;
		}
	}

	private static void NarrowData(uint op, uint rd, uint rm, bool it, ref Insn i)
	{
		Set(ref i, op switch
		{
			0 => it ? &Logic<And, Register, No> : &Logic<And, Register, Yes>,
			1 => it ? &Logic<Eor, Register, No> : &Logic<Eor, Register, Yes>,
			2 or 3 or 4 or 7 => it ? &Logic<Mov, ByRegister, No> : &Logic<Mov, ByRegister, Yes>,
			5 => it ? &Arithmetic<Adc, Register, No> : &Arithmetic<Adc, Register, Yes>,
			6 => it ? &Arithmetic<Sbc, Register, No> : &Arithmetic<Sbc, Register, Yes>,
			8 => &Test<And, Register>,
			9 => it ? &Arithmetic<Rsb, Immediate, No> : &Arithmetic<Rsb, Immediate, Yes>,
			10 => &Compare<Sub, Register>,
			11 => &Compare<Add, Register>,
			12 => it ? &Logic<Orr, Register, No> : &Logic<Orr, Register, Yes>,
			13 => it ? &Multiply : &MultiplyFlags,
			14 => it ? &Logic<Bic, Register, No> : &Logic<Bic, Register, Yes>,
			_ => it ? &Logic<Mvn, Register, No> : &Logic<Mvn, Register, Yes>
		}, rd, rd, rm);
		if (op is 2 or 3 or 4 or 7)
		{
			i.Rm = (byte)rd;
			i.Ra = (byte)rm;
			i.Shift = op == 7 ? Shift.Ror : (Shift)(op - 2);
		}
		if (op == 9)
			i.Rn = (byte)rm;
	}

	private static void NarrowHigh(uint op, ref Insn i)
	{
		uint rd = op & 7 | op >> 4 & 8, rm = op >> 3 & 15;
		switch (op >> 8 & 3)
		{
			case 0:
				Set(ref i, rd == 15 || rm == 15 ? &AddHigh : &Arithmetic<Add, Register, No>, rd, rd, rm);
				return;
			case 1:
				Set(ref i, &Compare<Sub, Register>, 0, rd, rm);
				return;
			case 2:
				Set(ref i, rd == 15 || rm == 15 ? &MoveHigh : &Logic<Mov, Register, No>, rd, 0, rm);
				return;
			default:
				Set(ref i, (op & 0x80) != 0 ? &BranchLinkExchange : &BranchExchange, 0, 0, rm);
				return;
		}
	}

	private static void NarrowMisc(uint pc, uint op, ref Insn i)
	{
		uint rd = op & 7, rm = op >> 3 & 7;
		if ((op & 0x0500) == 0x0100)
		{
			Set(ref i, &CompareBranch, 0, rd, 0, pc + 4 + (op >> 3 & 31) * 2 + (op >> 9 & 1) * 64);
			i.Aux = op >> 11 & 1;
			return;
		}
		switch (op >> 8 & 15)
		{
			case 0:
				uint offset = (op & 0x7F) * 4;
				Set(ref i, &Arithmetic<Add, Immediate, No>, 13, 13, 0, (op & 0x80) != 0 ? 0 - offset : offset);
				return;
			case 2:
				Set(ref i, &Extend, rd, 15, rm);
				i.Aux = (op >> 6 & 3) switch
				{
					0 => 0u,
					1 => 4,
					2 => 1,
					_ => 5
				};
				return;
			case 4 or 5:
				Set(ref i, &StoreMany, 0, 13, 0, op & 0xFF | (op & 0x100) << 6);
				i.Aux = i.Amount = 1;
				return;
			case 6:
				if ((op & 0xE0) == 0x60)
					Set(ref i, &ChangeState, 0, 0, 0, op & 0x1F);
				else
					Set(ref i, &Undefined);
				return;
			case 10:
				uint how = op >> 6 & 3;
				Set(ref i, how == 2 ? &Undefined : &Reverse, rd, 0, rm);
				i.Aux = how;
				return;
			case 12 or 13:
				Set(ref i, &LoadMany, 0, 13, 0, op & 0xFF | (op & 0x100) << 7);
				i.Aux = 1;
				return;
			case 14:
				Set(ref i, &Breakpoint, 0, 0, 0, op & 0xFF);
				return;
			case 15:
				if ((op & 15) != 0)
					Set(ref i, &IfThen, 0, 0, 0, op & 0xFF);
				else
					Hint(op >> 4 & 15, ref i);
				return;
			default:
				Set(ref i, &Undefined);
				return;
		}
	}

	private static void Hint(uint hint, ref Insn i) => Set(ref i, hint is 2 or 3 ? &Sleep : &Nothing);

	private void Wide(uint pc, uint a, uint b, ref Insn i)
	{
		uint op = a >> 4 & 0x7F;
		//Whether Rd, and Ra too, get a result: the architecture does not say what comes of one in the PC.
		bool results = false, twice = false;
		bool tests = (a & 0x10) != 0 && (op >> 1 & 15) is 0 or 4 or 8 or 13;
		switch (a >> 11 & 3)
		{
			case 1:
				if ((op & 0x40) != 0)
					Floats(pc, a, b, ref i);
				else if ((op & 0x20) != 0)
				{
					ShiftedData(op >> 1 & 15, a, b, ref i);
					results = !tests;
				}
				else if ((op & 4) != 0)
				{
					Pairs(pc, a, b, ref i);
					results = twice = true;
				}
				else
					Many(op, a, b, ref i);
				break;
			case 2:
				if ((b & 0x8000) != 0)
					Branches(pc, a, b, ref i);
				else if ((op & 0x20) == 0)
				{
					ImmediateData(op >> 1 & 15, a, b, ref i);
					results = !tests;
				}
				else
				{
					PlainImmediate(pc, op, a, b, ref i);
					results = true;
				}
				break;
			default:
				if ((op & 0x40) != 0)
					Floats(pc, a, b, ref i);
				else if ((op & 0x71) == 0)
					Stores(op, a, b, ref i);
				else if ((op & 0x60) == 0)
					Loads(pc, op, a, b, ref i);
				else
				{
					if ((op & 0x70) == 0x20)
						RegisterData(op, a, b, ref i);
					else if ((op & 0x78) == 0x30)
						Multiplies(op, a, b, ref i);
					else
						LongMultiplies(op, a, b, ref i);
					results = true;
					twice = (op & 0x78) == 0x38 && (op & 7) is not (1 or 3);
				}
				break;
		}
		if (i.Run == null)
			Set(ref i, &Undefined);
		else if (results && i.Rd == 15 || twice && i.Ra == 15)
			Set(ref i, &Unmodeled, 0, 0, 0, a << 16 | b);
	}

	private static void Many(uint op, uint a, uint b, ref Insn i)
	{
		uint how = op >> 3 & 3;
		if (how is not (1 or 2))
			return;
		uint rn = a & 15;
		Set(ref i, (op & 1) != 0 ? &LoadMany : &StoreMany, 0, rn, 0, b & 0xDFFF);
		i.Aux = op >> 1 & 1;
		i.Amount = (byte)(how == 2 ? 1 : 0);
	}

	private static void Pairs(uint pc, uint a, uint b, ref Insn i)
	{
		uint op1 = a >> 7 & 3, op2 = a >> 4 & 3, rn = a & 15, rt = b >> 12, rt2 = b >> 8 & 15;
		if (op1 == 0 && op2 is 0 or 1 && (a & 0x20) == 0)
		{
			Set(ref i, op2 == 0 ? &StoreExclusive : &LoadExclusive, op2 == 0 ? rt2 : rt, rn, rt, (b & 0xFF) * 4);
			i.Aux = 4;
			return;
		}
		if (op1 == 1 && (a & 0x20) == 0)
		{
			uint op3 = b >> 4 & 15;
			if (op2 == 1 && op3 is 0 or 1)
			{
				Set(ref i, &TableBranch, 0, rn, b & 15);
				i.Aux = op3;
			}
			else if (op3 is 4 or 5)
			{
				Set(ref i, op2 == 0 ? &StoreExclusive : &LoadExclusive, op2 == 0 ? b & 15 : rt, rn, rt);
				i.Aux = op3 == 4 ? 1u : 2u;
			}
			return;
		}
		bool load = (a & 0x10) != 0, before = (a & 0x100) != 0, up = (a & 0x80) != 0, back = (a & 0x20) != 0;
		uint offset = (b & 0xFF) * 4;
		if (!up)
			offset = 0 - offset;
		if (rn == 15)
		{
			if (load)
				Set(ref i, &LoadDouble<Literal>, rt, 0, 0, (pc + 4 & ~3u) + offset);
		}
		else if (load)
			Set(ref i, !back ? &LoadDouble<Offset> : before ? &LoadDouble<Before> : &LoadDouble<After>, rt, rn, 0, offset);
		else
			Set(ref i, !back ? &StoreDouble<Offset> : before ? &StoreDouble<Before> : &StoreDouble<After>, rt, rn, 0, offset);
		i.Ra = (byte)rt2;
	}

	//The data processing operations, by the number both the shifted register and the immediate forms give them.
	private static void Data<TOperand>(uint op, bool flags, uint rd, uint rn, ref Insn i) where TOperand : struct, IOperand
	{
		i.Rd = (byte)rd;
		i.Rn = (byte)rn;
		bool test = rd == 15 && flags;
		i.Run = op switch
		{
			0 => test ? &Test<And, TOperand> : flags ? &Logic<And, TOperand, Yes> : &Logic<And, TOperand, No>,
			1 => flags ? &Logic<Bic, TOperand, Yes> : &Logic<Bic, TOperand, No>,
			2 => rn == 15 ? flags ? &Logic<Mov, TOperand, Yes> : &Logic<Mov, TOperand, No> : flags ? &Logic<Orr, TOperand, Yes> : &Logic<Orr, TOperand, No>,
			3 => rn == 15 ? flags ? &Logic<Mvn, TOperand, Yes> : &Logic<Mvn, TOperand, No> : flags ? &Logic<Orn, TOperand, Yes> : &Logic<Orn, TOperand, No>,
			4 => test ? &Test<Eor, TOperand> : flags ? &Logic<Eor, TOperand, Yes> : &Logic<Eor, TOperand, No>,
			8 => test ? &Compare<Add, TOperand> : flags ? &Arithmetic<Add, TOperand, Yes> : &Arithmetic<Add, TOperand, No>,
			10 => flags ? &Arithmetic<Adc, TOperand, Yes> : &Arithmetic<Adc, TOperand, No>,
			11 => flags ? &Arithmetic<Sbc, TOperand, Yes> : &Arithmetic<Sbc, TOperand, No>,
			13 => test ? &Compare<Sub, TOperand> : flags ? &Arithmetic<Sub, TOperand, Yes> : &Arithmetic<Sub, TOperand, No>,
			14 => flags ? &Arithmetic<Rsb, TOperand, Yes> : &Arithmetic<Rsb, TOperand, No>,
			_ => null
		};
	}

	private static void ShiftedData(uint op, uint a, uint b, ref Insn i)
	{
		bool flags = (a & 0x10) != 0;
		uint rn = a & 15, rd = b >> 8 & 15;
		uint amount = b >> 10 & 0x1C | b >> 6 & 3, type = b >> 4 & 3;
		i.Rm = (byte)(b & 15);
		if (op == 6)
		{
			i.Aux = type >> 1;
			i.Rd = (byte)rd;
			i.Rn = (byte)rn;
			i.Run = &PackHalves;
			Shifting(ref i, type & 2, amount);
			return;
		}
		if (type == 0 && amount == 0)
			Data<Register>(op, flags, rd, rn, ref i);
		else
		{
			Data<Shifted>(op, flags, rd, rn, ref i);
			Shifting(ref i, type, amount);
		}
	}

	private static void ImmediateData(uint op, uint a, uint b, ref Insn i)
	{
		uint code = a << 1 & 0x800 | b >> 4 & 0x700 | b & 0xFF;
		uint low = code & 0xFF;
		if (code >> 10 == 0)
			i.Imm = (code >> 8 & 3) switch
			{
				0 => low,
				1 => low << 16 | low,
				2 => low << 24 | low << 8,
				_ => low << 24 | low << 16 | low << 8 | low
			};
		else
		{
			i.Imm = BitOperations.RotateRight(low | 0x80, (int)(code >> 7));
			i.Aux = (int)i.Imm < 0 ? 2u : 1u;
		}
		Data<Immediate>(op, (a & 0x10) != 0, b >> 8 & 15, a & 15, ref i);
	}

	private static void PlainImmediate(uint pc, uint op, uint a, uint b, ref Insn i)
	{
		uint rn = a & 15, rd = b >> 8 & 15;
		uint imm12 = a << 1 & 0x800 | b >> 4 & 0x700 | b & 0xFF;
		uint amount = b >> 10 & 0x1C | b >> 6 & 3;
		uint width = b & 31;
		switch (op & 31)
		{
			case 0:
				Set(ref i, rn == 15 ? &Constant : &Arithmetic<Add, Immediate, No>, rd, rn, 0, rn == 15 ? (pc + 4 & ~3u) + imm12 : imm12);
				return;
			case 10:
				Set(ref i, rn == 15 ? &Constant : &Arithmetic<Sub, Immediate, No>, rd, rn, 0, rn == 15 ? (pc + 4 & ~3u) - imm12 : imm12);
				return;
			case 4:
				Set(ref i, &Constant, rd, 0, 0, rn << 12 | imm12);
				return;
			case 12:
				Set(ref i, &MoveTop, rd, 0, 0, rn << 12 | imm12);
				return;
			case 16 or 18:
				if ((op & 2) != 0 && amount == 0)
				{
					Set(ref i, &SaturateHalvesSigned, rd, rn, 0);
					i.Aux = (b & 15) + 1;
					return;
				}
				Set(ref i, &SaturateSigned, rd, rn, 0);
				i.Aux = width + 1;
				Shifting(ref i, op & 2, amount);
				return;
			case 24 or 26:
				if ((op & 2) != 0 && amount == 0)
				{
					Set(ref i, &SaturateHalvesUnsigned, rd, rn, 0);
					i.Aux = b & 15;
					return;
				}
				Set(ref i, &SaturateUnsigned, rd, rn, 0);
				i.Aux = width;
				Shifting(ref i, op & 2, amount);
				return;
			case 20:
				Set(ref i, &ExtractSigned, rd, rn, 0);
				i.Amount = (byte)amount;
				i.Aux = width + 1;
				return;
			case 28:
				Set(ref i, &Extract, rd, rn, 0);
				i.Amount = (byte)amount;
				i.Aux = width + 1;
				return;
			case 22:
				if (width < amount)
					return;
				Set(ref i, &Insert, rd, rn, 0);
				i.Amount = (byte)amount;
				i.Aux = width - amount + 1;
				return;
		}
	}

	private static void Branches(uint pc, uint a, uint b, ref Insn i)
	{
		uint s = a >> 10 & 1, j1 = b >> 13 & 1, j2 = b >> 11 & 1;
		if ((b & 0x5000) != 0)
		{
			uint i1 = ~(j1 ^ s) & 1, i2 = ~(j2 ^ s) & 1;
			uint offset = Sign(s << 24 | i1 << 23 | i2 << 22 | (a & 0x3FF) << 12 | (b & 0x7FF) << 1, 25);
			if ((b & 0x4000) == 0)
				Jump(ref i, pc + 4 + offset);
			else if ((b & 0x1000) != 0)
				Set(ref i, &BranchLink, 0, 0, 0, pc + 4 + offset);
			return;
		}
		uint condition = a >> 6 & 15;
		if (condition < 14)
		{
			Jump(ref i, condition, pc + 4 + Sign(s << 20 | j2 << 19 | j1 << 18 | (a & 0x3F) << 12 | (b & 0x7FF) << 1, 21));
			return;
		}
		switch (a >> 4 & 0x7F)
		{
			case 0x38 or 0x39:
				Set(ref i, &MoveToSpecial, 0, a & 15, 0, b & 0xFF);
				i.Aux = b >> 10 & 3;
				return;
			case 0x3A:
				if ((b & 0x700) == 0)
					Hint(b & 0xFF, ref i);
				return;
			case 0x3B:
				Set(ref i, (b >> 4 & 15) == 2 ? &ClearExclusive : &Nothing);
				return;
			case 0x3E or 0x3F when (b >> 8 & 15) != 15:
				Set(ref i, &MoveFromSpecial, b >> 8 & 15, 0, 0, b & 0xFF);
				return;
		}
	}

	private static void Stores(uint op, uint a, uint b, ref Insn i)
	{
		uint size = op >> 1 & 3, rn = a & 15, rt = b >> 12;
		if (rn == 15 || size == 3)
			return;
		if ((op & 8) != 0)
			Set(ref i, size == 0 ? &Store<Byte, Offset> : size == 1 ? &Store<Half, Offset> : &Store<Word, Offset>, rt, rn, 0, b & 0xFFF);
		else if ((b & 0x800) != 0)
		{
			uint offset = (b & 0x200) != 0 ? b & 0xFF : 0 - (b & 0xFF);
			bool before = (b & 0x400) != 0, back = (b & 0x100) != 0;
			if (!before && !back)
				return;
			if (!back || (b & 0x700) == 0x600)
				Set(ref i, size == 0 ? &Store<Byte, Offset> : size == 1 ? &Store<Half, Offset> : &Store<Word, Offset>, rt, rn, 0, offset);
			else if (before)
				Set(ref i, size == 0 ? &Store<Byte, Before> : size == 1 ? &Store<Half, Before> : &Store<Word, Before>, rt, rn, 0, offset);
			else
				Set(ref i, size == 0 ? &Store<Byte, After> : size == 1 ? &Store<Half, After> : &Store<Word, After>, rt, rn, 0, offset);
		}
		else if ((b & 0xFC0) == 0)
		{
			Set(ref i, size == 0 ? &Store<Byte, Indexed> : size == 1 ? &Store<Half, Indexed> : &Store<Word, Indexed>, rt, rn, b & 15);
			i.Amount = (byte)(b >> 4 & 3);
		}
	}

	private static delegate*<Cpu, ref Insn, void> Loading<TAddress>(uint size, bool signed) where TAddress : struct, IAddress => size switch
	{
		0 => signed ? &Load<SignedByte, TAddress> : &Load<Byte, TAddress>,
		1 => signed ? &Load<SignedHalf, TAddress> : &Load<Half, TAddress>,
		_ => &Load<Word, TAddress>
	};

	private static void Loads(uint pc, uint op, uint a, uint b, ref Insn i)
	{
		uint size = op >> 1 & 3, rn = a & 15, rt = b >> 12;
		bool signed = (op & 0x10) != 0;
		if (size == 3 || size == 2 && signed)
			return;
		bool toPc = rt == 15 && size == 2;
		if (rt == 15 && size != 2)
		{
			//PLD and PLI, which hint at memory to come.
			Set(ref i, &Nothing);
			return;
		}
		if (rn == 15)
		{
			uint literal = (op & 8) != 0 ? (pc + 4 & ~3u) + (b & 0xFFF) : (pc + 4 & ~3u) - (b & 0xFFF);
			Set(ref i, toPc ? &LoadPc<Literal> : Loading<Literal>(size, signed), rt, 0, 0, literal);
		}
		else if ((op & 8) != 0)
			Set(ref i, toPc ? &LoadPc<Offset> : Loading<Offset>(size, signed), rt, rn, 0, b & 0xFFF);
		else if ((b & 0x800) != 0)
		{
			uint offset = (b & 0x200) != 0 ? b & 0xFF : 0 - (b & 0xFF);
			bool before = (b & 0x400) != 0, back = (b & 0x100) != 0;
			if (!before && !back)
				return;
			if (!back || (b & 0x700) == 0x600)
				Set(ref i, toPc ? &LoadPc<Offset> : Loading<Offset>(size, signed), rt, rn, 0, offset);
			else if (before)
				Set(ref i, toPc ? &LoadPc<Before> : Loading<Before>(size, signed), rt, rn, 0, offset);
			else
				Set(ref i, toPc ? &LoadPc<After> : Loading<After>(size, signed), rt, rn, 0, offset);
		}
		else if ((b & 0xFC0) == 0)
		{
			Set(ref i, toPc ? &LoadPc<Indexed> : Loading<Indexed>(size, signed), rt, rn, b & 15);
			i.Amount = (byte)(b >> 4 & 3);
		}
	}

	private static void RegisterData(uint op, uint a, uint b, ref Insn i)
	{
		uint rn = a & 15, rd = b >> 8 & 15, rm = b & 15;
		if ((b & 0xF000) != 0xF000)
			return;
		if ((op & 8) == 0 && (b & 0xF0) == 0)
		{
			Set(ref i, (op & 1) != 0 ? &Logic<Mov, ByRegister, Yes> : &Logic<Mov, ByRegister, No>, rd, 0, rn);
			i.Ra = (byte)rm;
			i.Shift = (Shift)(op >> 1 & 3);
		}
		else if ((op & 8) == 0 && (b & 0x80) != 0)
		{
			if ((op & 7) > 5)
				return;
			Set(ref i, &Extend, rd, rn, rm);
			i.Aux = op & 7;
			i.Amount = (byte)((b >> 4 & 3) * 8);
		}
		else if ((op & 8) != 0 && (b & 0x80) == 0)
		{
			if ((op & 7) is 3 or 7 || (b >> 4 & 3) == 3)
				return;
			Set(ref i, &Parallel, rd, rn, rm, op & 7);
			i.Aux = b >> 4 & 7;
		}
		else if ((op & 0xC) == 8 && (b & 0xC0) == 0x80)
		{
			uint how = b >> 4 & 3;
			switch (op & 3)
			{
				case 0:
					Set(ref i, &SaturatingAdd, rd, rn, rm);
					i.Aux = how;
					return;
				case 1:
					Set(ref i, &Reverse, rd, 0, rm);
					i.Aux = how;
					return;
				case 2:
					if (how == 0)
						Set(ref i, &Select, rd, rn, rm);
					return;
				default:
					if (how == 0)
						Set(ref i, &CountZeros, rd, 0, rm);
					return;
			}
		}
	}

	private static void Multiplies(uint op, uint a, uint b, ref Insn i)
	{
		uint how = b >> 4 & 3, ra = b >> 12;
		if ((b & 0xC0) != 0)
			return;
		delegate*<Cpu, ref Insn, void> run = (op & 7) switch
		{
			0 => how == 0 ? ra == 15 ? &Multiply : &MultiplyAdd : how == 1 ? &MultiplySubtract : null,
			1 => &MultiplyHalves,
			2 or 4 => how < 2 ? &MultiplyDual : null,
			3 => how < 2 ? &MultiplyWordHalf : null,
			5 or 6 => how < 2 ? &MultiplyMost : null,
			_ => how == 0 ? &Differences : null
		};
		Set(ref i, run, b >> 8 & 15, a & 15, b & 15);
		i.Ra = (byte)ra;
		i.Aux = (op & 7) is 4 or 6 ? how | 2 : how;
	}

	private static void LongMultiplies(uint op, uint a, uint b, ref Insn i)
	{
		uint how = b >> 4 & 15;
		delegate*<Cpu, ref Insn, void> run = (op & 7) switch
		{
			0 => how == 0 ? &MultiplyLongSigned : null,
			1 => how == 15 ? &DivideSigned : null,
			2 => how == 0 ? &MultiplyLong : null,
			3 => how == 15 ? &Divide : null,
			4 => how == 0 ? &MultiplyAddLongSigned : (how & 12) == 8 ? &MultiplyHalvesLong : (how & 14) == 12 ? &MultiplyDualLong : null,
			5 => (how & 14) == 12 ? &MultiplyDualLong : null,
			6 => how == 0 ? &MultiplyAddLong : how == 6 ? &MultiplyAddAddLong : null,
			_ => null
		};
		Set(ref i, run, b >> 8 & 15, a & 15, b & 15);
		i.Ra = (byte)(b >> 12);
		i.Aux = (op & 7) == 5 ? how & 1 | 2 : how & 3;
	}

	//The FPU's instructions, coprocessors 10 and 11. Vector registers are numbered as S registers for single precision and D registers for double.
	private void Floats(uint pc, uint a, uint b, ref Insn i)
	{
		if ((b & 0xE00) != 0xA00)
			return;
		bool wide = (b & 0x100) != 0;
		uint vd = b >> 12, vn = a & 15, vm = b & 15;
		uint dBit = a >> 6 & 1, nBit = b >> 7 & 1, mBit = b >> 5 & 1;
		uint sd = vd << 1 | dBit, sn = vn << 1 | nBit, sm = vm << 1 | mBit;
		if ((a & 0x200) == 0)
		{
			if ((a & 0x1000) == 0)
				FloatTransfers(pc, a, b, wide, wide ? vd * 2 : sd, ref i);
			return;
		}
		if ((b & 0x10) != 0)
		{
			if ((a & 0x1000) == 0)
				FloatCore(a, b, wide, sn, ref i);
			return;
		}
		//A D register past 15 does not exist, and the M4 does no arithmetic in double precision.
		if (wide && !Doubles)
			return;
		if ((a & 0x1000) != 0)
		{
			if (Doubles)
				FloatNewer(a, b, wide, dBit, nBit, mBit, ref i);
			return;
		}
		uint op = b >> 6 & 1;
		uint d = wide ? vd : sd, n = wide ? vn : sn, m = wide ? vm : sm;
		if (wide && (dBit | mBit) != 0 && (a & 0xB0) != 0xB0)
			return;
		switch (a >> 4 & 0xB)
		{
			case 0:
				Set(ref i, wide ? &FloatAccumulate<double, Double> : &FloatAccumulate<float, Single>, d, n, m);
				i.Aux = op;
				return;
			case 1:
				Set(ref i, wide ? &FloatAccumulate<double, Double> : &FloatAccumulate<float, Single>, d, n, m);
				i.Aux = 2 | op;
				return;
			case 2:
				Set(ref i, wide ? &FloatArithmetic<double, Double> : &FloatArithmetic<float, Single>, d, n, m);
				i.Aux = 2 + op;
				return;
			case 3:
				Set(ref i, wide ? &FloatArithmetic<double, Double> : &FloatArithmetic<float, Single>, d, n, m);
				i.Aux = op;
				return;
			case 8:
				if (op != 0)
					return;
				Set(ref i, wide ? &FloatArithmetic<double, Double> : &FloatArithmetic<float, Single>, d, n, m);
				i.Aux = 4;
				return;
			case 9:
				Set(ref i, wide ? &FloatFused<double, Double> : &FloatFused<float, Single>, d, n, m);
				i.Aux = 2 | op;
				return;
			case 10:
				Set(ref i, wide ? &FloatFused<double, Double> : &FloatFused<float, Single>, d, n, m);
				i.Aux = op;
				return;
			case 11:
				if (op == 0)
					FloatImmediate(vn << 4 | vm, wide, d, ref i);
				else
					FloatOther(vn, nBit, wide, sd, sm, vd, vm, d, m, b, ref i);
				return;
		}
	}

	private static void FloatImmediate(uint code, bool wide, uint d, ref Insn i)
	{
		uint sign = code >> 7 & 1, high = code >> 6 & 1, rest = code & 0x3F;
		if (wide)
			Set(ref i, &DoubleConstant, d, 0, 0, sign << 31 | (high ^ 1) << 30 | high * 0x3FC00000 | rest << 16);
		else
			Set(ref i, &FloatConstant, d, 0, 0, sign << 31 | (high ^ 1) << 30 | high * 0x3E000000 | rest << 19);
	}

	private static void FloatOther(uint op, uint top, bool wide, uint sd, uint sm, uint vd, uint vm, uint d, uint m, uint b, ref Insn i)
	{
		switch (op)
		{
			case 0 or 1:
				if (op == 1 && top == 1)
				{
					Set(ref i, wide ? &FloatRoot<double, Double> : &FloatRoot<float, Single>, d, 0, m);
					return;
				}
				Set(ref i, wide ? &FloatMove<double, Double> : &FloatMove<float, Single>, d, 0, m);
				i.Aux = op == 1 ? 2 : top;
				return;
			case 2:
				Set(ref i, &HalfToFloat, wide ? vd : sd, 0, sm);
				i.Aux = top | (wide ? 2u : 0);
				return;
			case 3:
				Set(ref i, &FloatToHalf, sd, 0, wide ? vm : sm);
				i.Aux = top | (wide ? 2u : 0);
				return;
			case 4 or 5:
				Set(ref i, wide ? &FloatCompare<double, Double> : &FloatCompare<float, Single>, d, 0, m);
				i.Aux = op & 1 | top << 1;
				return;
			case 6:
				Set(ref i, wide ? &FloatRound<double, Double> : &FloatRound<float, Single>, d, 0, m);
				i.Aux = top == 0 ? 5u : 4u;
				return;
			case 7:
				if (top == 0)
				{
					Set(ref i, wide ? &FloatRound<double, Double> : &FloatRound<float, Single>, d, 0, m);
					i.Aux = 5;
				}
				else if (wide)
					Set(ref i, &DoubleToSingle, sd, 0, vm);
				else
					Set(ref i, &SingleToDouble, vd, 0, sm);
				return;
			case 8:
				Set(ref i, wide ? &IntegerToFloat<double, Double> : &IntegerToFloat<float, Single>, d, 0, sm, top);
				return;
			case 10 or 11 or 14 or 15:
				uint size = top != 0 ? 32u : 16;
				uint bits = (b & 15) << 1 | b >> 5 & 1;
				bool from = op < 14;
				Set(ref i, from ? wide ? &FixedToFloat<double, Double> : &FixedToFloat<float, Single> : wide ? &FloatToFixed<double, Double> : &FloatToFixed<float, Single>, d, 0, size, ~op & 1);
				i.Amount = (byte)(size - bits);
				return;
			case 12 or 13:
				Set(ref i, wide ? &FloatToInteger<double, Double> : &FloatToInteger<float, Single>, sd, 0, m, op & 1);
				i.Aux = top != 0 ? 4u : 5u;
				return;
		}
	}

	private static void FloatNewer(uint a, uint b, bool wide, uint dBit, uint nBit, uint mBit, ref Insn i)
	{
		uint vd = b >> 12, vn = a & 15, vm = b & 15, op = b >> 6 & 1;
		uint d = wide ? vd : vd << 1 | dBit, n = wide ? vn : vn << 1 | nBit, m = wide ? vm : vm << 1 | mBit;
		if ((a & 0x80) == 0)
		{
			if (op != 0)
				return;
			Set(ref i, wide ? &FloatSelect<double, Double> : &FloatSelect<float, Single>, d, n, m);
			i.Aux = a >> 4 & 3;
		}
		else if ((a & 0x30) == 0)
		{
			Set(ref i, wide ? &FloatExtreme<double, Double> : &FloatExtreme<float, Single>, d, n, m);
			i.Aux = op;
		}
		else if ((a & 0x3C) == 0x38 && (b & 0xC0) == 0x40)
		{
			Set(ref i, wide ? &FloatRound<double, Double> : &FloatRound<float, Single>, d, 0, m);
			i.Aux = a & 3;
		}
		else if ((a & 0x3C) == 0x3C && op != 0)
		{
			Set(ref i, wide ? &FloatToInteger<double, Double> : &FloatToInteger<float, Single>, vd << 1 | dBit, 0, m, nBit);
			i.Aux = a & 3;
		}
	}

	private static void FloatCore(uint a, uint b, bool wide, uint sn, ref Insn i)
	{
		uint op = a >> 5 & 7;
		bool toCore = (a & 0x10) != 0;
		uint rt = b >> 12;
		if (!wide)
		{
			if (op == 0 && rt != 15)
				Set(ref i, toCore ? &FloatToCore : &FloatFromCore, rt, sn, 0);
			else if (op == 7 && (a & 15) == 1)
				Set(ref i, toCore ? &StatusToCore : &StatusFromCore, rt, 0, 0);
			else if (op == 7 && toCore)
				Set(ref i, &Unmodeled, 0, 0, 0, a << 16 | b);
			return;
		}
		//One word of a D register.
		if ((b & 0x60) == 0 && (op & 6) == 0 && (b & 0x80) == 0 && rt != 15)
			Set(ref i, toCore ? &FloatToCore : &FloatFromCore, rt, (a & 15) * 2 + (op & 1), 0);
	}

	private static void FloatTransfers(uint pc, uint a, uint b, bool wide, uint d, ref Insn i)
	{
		bool before = (a & 0x100) != 0, up = (a & 0x80) != 0, back = (a & 0x20) != 0, load = (a & 0x10) != 0;
		uint rn = a & 15, count = b & 0xFF;
		if (!before && !up)
		{
			if ((a & 0x40) == 0 || (b & 0xD0) != 0x10 || back || rn == 15 || b >> 12 == 15)
				return;
			uint m = wide ? (b & 15) * 2 : (b & 15) << 1 | b >> 5 & 1;
			Set(ref i, load ? &PairToCore : &PairFromCore, b >> 12, rn, m);
			return;
		}
		if (before && !back)
		{
			uint offset = up ? count * 4 : 0 - count * 4;
			if (rn == 15)
				offset += pc + 4 & ~3u;
			Set(ref i, wide ? load ? &DoubleLoad : &DoubleStore : load ? &FloatLoad : &FloatStore, d, rn, 0, offset);
			return;
		}
		if (before && up)
			return;
		if (wide)
			count &= ~1u;
		if (count == 0 || d + count > 32)
			return;
		Set(ref i, load ? &FloatLoadMany : &FloatStoreMany, d, rn, 0, count);
		i.Aux = back ? 1u : 0;
		i.Amount = (byte)(before ? 1 : 0);
	}
}
