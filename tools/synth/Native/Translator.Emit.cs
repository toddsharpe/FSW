using System.Collections.Generic;
using System.Numerics;

namespace Synth;

//The x64 for each instruction. A value goes from the State to a register, through what the instruction does, and back, and an instruction changes nothing in the State before it is past everything that could send it the interpreter's way.
internal sealed unsafe partial class Translator
{
	private static readonly Place NPlace = new(X.Di, 64), ZPlace = new(X.Di, 65), CPlace = new(X.Di, 66), VPlace = new(X.Di, 67), FloatsPlace = new(X.Di, 70);
	private static readonly Place AtPlace = new(X.Di, 72), StatusPlace = new(X.Di, 76), CyclesPlace = new(X.Di, 80), LimitPlace = new(X.Di, 88), ReachesPlace = new(X.Di, 96);

	private static Place R(int register) => new(X.Di, register * 4);

	private static Place S(int register) => new(X.Di, 128 + register * 4);

	private static Place D(int register) => new(X.Di, 128 + register * 8);

	private static Place Float(bool wide, int register) => wide ? D(register) : S(register);

	private enum Carry
	{
		None,
		Same,
		Inverted
	}

	//Which of the program's flags the processor's own hold right now: N and Z in its sign and zero flags, C in its carry, as it is or the other way up, and V in its overflow.
	private readonly record struct Held(bool Signs, Carry Carry, bool Overflow);

	private static readonly Held Nothing = default;

	private Held _held;
	private Step _step;

	//The cycles of what comes after the instruction being written.
	private int _after;
	private Site* _site;

	//Whether the FPU is known to be on.
	private bool _floats;

	private readonly List<(nint Jump, nint Site)> _slow = [];
	private readonly List<(nint Jump, uint Target, uint At, int After)> _away = [];

	private void Write()
	{
		int cycles = 0;
		foreach (Step step in _steps)
			cycles += 1 + step.More;
		Cycles = cycles;
		_a.AddressWide(X.Ax, new Place(X.Si, cycles));
		_a.DoWide(Alu.Cmp, X.Ax, X.R8);
		_a.Jump(When.Greater, _full);
		_a.MoveWide(X.Si, X.Ax);

		_held = Nothing;
		_floats = false;
		_after = cycles;
		for (int k = 0; k < _steps.Count; k++)
		{
			_step = _steps[k];
			if (!_step.Conditional)
			{
				WriteOne();
				continue;
			}

			//The instructions of an IT block one after another with one condition, none of which changes the flags, share a jump past them.
			int condition = _step.ItAt >> 4, last = k, more = _step.More;
			while (last + 1 < _steps.Count && _steps[last + 1].ItAt != 0 && _steps[last + 1].ItAt >> 4 == condition && !Sets(_steps[last]))
				more += _steps[++last].More;
			byte* past = _a.Jump(Test(condition ^ 1));
			bool floats = _floats;
			for (; k < last; k++)
			{
				_step = _steps[k];
				WriteOne();
			}
			_step = _steps[last];
			WriteOne();
			_floats &= floats;
			if (more != 0)
			{
				byte* over = _a.Jump();
				_a.Land(past);
				_a.DoWide(Alu.Sub, X.Si, (uint)more);
				_a.Land(over);
			}
			else
				_a.Land(past);
			_held = Nothing;
		}
		if (_step.Conditional || !Ends(_step) || _site != null)
			Go(_step.Next);

		foreach ((nint jump, uint target, uint at, int after) in _away)
		{
			_a.Land((byte*)jump);
			_step.At = at;
			_after = after;
			Go(target);
		}
		_away.Clear();
		nint written = 0;
		byte* stub = null;
		foreach ((nint jump, nint site) in _slow)
		{
			if (site != written)
			{
				written = site;
				stub = _a.Here;
				_a.MoveWide(X.Ax, site);
				_a.Jump(_leave);
			}
			Assembler.Land((byte*)jump, stub);
		}
		_slow.Clear();
	}

	//Whether an instruction may change the flags.
	private static bool Sets(in Step step) => step.Form.Flags || step.Form.Does is Does.Other or Does.StatusToCore;

	private void WriteOne()
	{
		_after -= 1 + _step.More;
		_site = null;
		Held held = _held;
		_held = Nothing;
		//A jump from within an IT block takes the rest of the block along, which only the interpreter does.
		bool leaves = _step.It != 0 && (Ends(_step) || _step.Form.Does is Does.BranchIf or Does.CompareBranch);
		if (leaves || !Emit(ref _step.Insn, _step.Form, held))
		{
			//There is no x64 for it, so the interpreter runs it each time.
			_slow.Add(((nint)_a.Jump(), Handing()));
			_floats = false;
		}
		if (_site == null)
			return;
		_site->Floats = _floats;
		_site->Continue = _a.Here;
		//The processor's flags are not what they were after the interpreter's way.
		_held = Nothing;
	}

	//The Site of the instruction being written.
	private nint Handing()
	{
		if (_site == null)
		{
			_site = (Site*)_nextSite;
			_nextSite += sizeof(Site) + 7 & ~7;
			*_site = new Site { Insn = _step.Insn, At = _step.At, Before = _after + _step.More, After = _after, ItAt = _step.ItAt, It = _step.It };
		}
		return (nint)_site;
	}

	//Has the interpreter run the instruction when a condition holds.
	private void Slow(When condition) => _slow.Add(((nint)_a.Jump(condition), Handing()));

	//Ends the block, and goes on to the one at an address, or out when there is none yet.
	private void Go(uint target)
	{
		if (_after != 0)
			_a.DoWide(Alu.Sub, X.Si, (uint)_after);
		_a.Store(AtPlace, _step.At);
		_a.Store(R(15), target);
		Page page = PageOf(target);
		if (page == null)
			_a.Jump(_exit);
		else
			_a.Jump(new Place(X.R9, checked((int)((byte*)(page.Entries + ((target & PageSize - 1) >> 1)) - (byte*)_reaches))));
	}

	//The same for an address in EAX.
	private void Go()
	{
		if (_after != 0)
			_a.DoWide(Alu.Sub, X.Si, (uint)_after);
		_a.Store(AtPlace, _step.At);
		_a.Store(R(15), X.Ax);
		_a.Move(X.Dx, X.Ax);
		_a.Shift(ShiftOp.Shr, X.Dx, 16);
		_a.Shift(ShiftOp.Shl, X.Dx, 5);
		_a.LoadWide(X.Dx, new Place(X.R9, 8, (int)X.Dx));
		_a.DoWide(Alu.Cmp, X.Dx, 0u);
		_a.Jump(When.Equal, _exit);
		_a.Half(X.Ax, X.Ax);
		_a.Shift(ShiftOp.Shl, X.Ax, 2);
		_a.Jump(new Place(X.Dx, 0, (int)X.Ax));
	}

	//Goes to an address when a condition holds, and on when it does not.
	private void Away(When condition, uint target) => _away.Add(((nint)_a.Jump(condition), target, _step.At, _after));

	//What to test for a condition of the program's to hold, after code that finds out when the processor's flags do not hold what it takes.
	private When Test(int condition)
	{
		When passed;
		switch (condition >> 1)
		{
			case 0 when _held.Signs:
				passed = When.Equal;
				break;
			case 1 when _held.Carry != Carry.None:
				passed = _held.Carry == Carry.Same ? When.Below : When.AboveOrEqual;
				break;
			case 2 when _held.Signs:
				passed = When.Negative;
				break;
			case 3 when _held.Overflow:
				passed = When.Overflow;
				break;
			case 4 when _held.Signs && _held.Carry == Carry.Inverted:
				passed = When.Above;
				break;
			case 5 when _held.Signs && _held.Overflow:
				passed = When.GreaterOrEqual;
				break;
			case 6 when _held.Signs && _held.Overflow:
				passed = When.Greater;
				break;
			case 0 or 1 or 2 or 3:
				_a.CompareByte((condition >> 1) switch
				{
					0 => ZPlace,
					1 => CPlace,
					2 => NPlace,
					_ => VPlace
				}, 0);
				passed = When.NotEqual;
				_held = Nothing;
				break;
			case 4:
				_a.LoadByte(X.Ax, CPlace);
				_a.DoByte(Alu.Cmp, X.Ax, ZPlace);
				passed = When.Above;
				_held = Nothing;
				break;
			case 5:
				_a.LoadByte(X.Ax, NPlace);
				_a.DoByte(Alu.Cmp, X.Ax, VPlace);
				passed = When.Equal;
				_held = Nothing;
				break;
			default:
				_a.LoadByte(X.Ax, NPlace);
				_a.DoByte(Alu.Xor, X.Ax, VPlace);
				_a.DoByte(Alu.Or, X.Ax, ZPlace);
				passed = When.Equal;
				_held = Nothing;
				break;
		}
		return (When)((int)passed ^ condition & 1);
	}

	//Keeps the processor's flags as the program's, those that are looked at.
	private void Keep(Held held)
	{
		_held = held;
		if (held.Signs && (_step.Live & Flags.N) != 0)
			_a.Set(When.Negative, NPlace);
		if (held.Signs && (_step.Live & Flags.Z) != 0)
			_a.Set(When.Equal, ZPlace);
		if (held.Carry != Carry.None)
			KeepCarry(held.Carry);
		if (held.Overflow && (_step.Live & Flags.V) != 0)
			_a.Set(When.Overflow, VPlace);
	}

	private void KeepCarry(Carry carry)
	{
		if ((_step.Live & Flags.C) != 0)
			_a.Set(carry == Carry.Same ? When.Below : When.AboveOrEqual, CPlace);
	}

	private void KeepConstant(Flags flag, Place place, bool value)
	{
		if ((_step.Live & flag) != 0)
			_a.StoreByte(place, value ? 1 : 0);
	}

	//Puts the program's C in the processor's carry. It takes EDX.
	private void TakeCarry()
	{
		_a.LoadByte(X.Dx, CPlace);
		_a.DoByte(Alu.Add, X.Dx, 0xFF);
	}

	//Writes an instruction, or says there is no x64 for it. A register that is the PC where it is not meant to be goes to the interpreter.
	private bool Emit(ref Insn i, Form form, Held held)
	{
		switch (form.Does)
		{
			case Does.Nothing or Does.IfThen:
				_held = held;
				return true;
			case Does.Constant:
				if (i.Rd == 15)
					return false;
				_a.Store(R(i.Rd), i.Imm);
				_held = held;
				return true;
			case Does.MoveTop:
				if (i.Rd == 15)
					return false;
				_a.LoadHalf(X.Ax, R(i.Rd));
				_a.Do(Alu.Or, X.Ax, i.Imm << 16);
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.And or Does.Bic or Does.Orr or Does.Orn or Does.Eor or Does.TestAnd or Does.TestEor:
				return Logic(ref i, form);
			case Does.Mov or Does.Mvn:
				return Move(ref i, form, held);
			case Does.Add or Does.Adc or Does.Sub or Does.Sbc or Does.Rsb or Does.CompareSub or Does.CompareAdd:
				return Arithmetic(ref i, form);
			case Does.AddHigh or Does.MoveHigh:
				return High(ref i, form.Does == Does.AddHigh);

			case Does.Branch:
				Go(i.Imm);
				return true;
			case Does.BranchIf:
				_held = held;
				Away(Test(i.Rd), i.Imm);
				return true;
			case Does.BranchLink:
				_a.Store(R(14), _step.Next | 1);
				Go(i.Imm);
				return true;
			case Does.CompareBranch:
				if (i.Rn == 15)
					return false;
				_a.Do(Alu.Cmp, R(i.Rn), 0);
				Away(i.Aux == 0 ? When.Equal : When.NotEqual, i.Imm);
				return true;
			case Does.BranchExchange or Does.BranchLinkExchange:
				if (i.Rm == 15)
					return false;
				_a.Load(X.Ax, R(i.Rm));
				CheckTarget(X.Ax);
				if (form.Does == Does.BranchLinkExchange)
					_a.Store(R(14), _step.Next | 1);
				_a.Do(Alu.And, X.Ax, ~1u);
				Go();
				return true;
			case Does.TableBranch:
				return Table(ref i);

			case Does.LoadWord or Does.LoadHalf or Does.LoadByte or Does.LoadSignedHalf or Does.LoadSignedByte or Does.LoadPc:
				return Load(ref i, form);
			case Does.StoreWord or Does.StoreHalf or Does.StoreByte:
				return Store(ref i, form);
			case Does.LoadDouble or Does.StoreDouble:
				return Pair(ref i, form);
			case Does.LoadMany:
				return LoadMany(ref i);
			case Does.StoreMany:
				return StoreMany(ref i);

			case Does.Extend:
				return Extend(ref i);
			case Does.Reverse:
				if (i.Aux == 2 || i.Rm == 15 || i.Rd == 15)
					return false;
				_a.Load(X.Ax, R(i.Rm));
				_a.Reverse(X.Ax);
				if (i.Aux == 1)
					_a.Shift(ShiftOp.Ror, X.Ax, 16);
				else if (i.Aux == 3)
					_a.Shift(ShiftOp.Sar, X.Ax, 16);
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.CountZeros:
				if (i.Rm == 15 || i.Rd == 15)
					return false;
				_a.CountZeros(X.Ax, R(i.Rm));
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.ExtractSigned or Does.Extract:
				if (i.Rn == 15 || i.Rd == 15)
					return false;
				_a.Load(X.Ax, R(i.Rn));
				ShiftBy(ShiftOp.Shl, X.Ax, 32 - i.Amount - (int)i.Aux);
				ShiftBy(form.Does == Does.Extract ? ShiftOp.Shr : ShiftOp.Sar, X.Ax, 32 - (int)i.Aux);
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.Insert:
				if (i.Rd == 15)
					return false;
				uint mask = uint.MaxValue >> 32 - (int)i.Aux << i.Amount;
				_a.Load(X.Ax, R(i.Rd));
				_a.Do(Alu.And, X.Ax, ~mask);
				if (i.Rn != 15)
				{
					_a.Load(X.Cx, R(i.Rn));
					ShiftBy(ShiftOp.Shl, X.Cx, i.Amount);
					_a.Do(Alu.And, X.Cx, mask);
					_a.Do(Alu.Or, X.Ax, X.Cx);
				}
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case >= Does.Multiply and <= Does.DivideSigned:
				return Multiply(ref i, form.Does);
			case >= Does.FloatArithmetic:
				return Floats(ref i, form);
			default:
				return false;
		}
	}

	//A shift by what the interpreter would take of a number: its lowest 5 bits.
	private void ShiftBy(ShiftOp how, X what, int by)
	{
		if ((by & 31) != 0)
			_a.Shift(how, what, by & 31);
	}

	//Rm through its shift, and the carry that leaves when it is kept. It takes EDX.
	private void Shifted(X to, ref Insn i, bool carry)
	{
		if (i.Shift == Shift.Rrx)
		{
			TakeCarry();
			_a.Load(to, R(i.Rm));
			_a.Shift(ShiftOp.Rcr, to, 1);
			if (carry)
				KeepCarry(Carry.Same);
			return;
		}
		_a.Load(to, R(i.Rm));
		if (i.Amount == 32)
		{
			if (carry)
			{
				_a.TakeBit(to, 31);
				KeepCarry(Carry.Same);
			}
			if (i.Shift == Shift.Lsr)
				_a.Move(to, 0u);
			else
				_a.Shift(ShiftOp.Sar, to, 31);
			return;
		}
		_a.Shift(i.Shift switch
		{
			Shift.Lsl => ShiftOp.Shl,
			Shift.Lsr => ShiftOp.Shr,
			Shift.Asr => ShiftOp.Sar,
			_ => ShiftOp.Ror
		}, to, i.Amount);
		if (carry)
			KeepCarry(Carry.Same);
	}

	//Does something to EAX with the instruction's operand, whose shift has put it in ECX.
	private void Operand(Alu what, ref Insn i, From from)
	{
		if (from == From.Immediate)
			_a.Do(what, X.Ax, i.Imm);
		else if (from == From.Register)
			_a.Do(what, X.Ax, R(i.Rm));
		else
			_a.Do(what, X.Ax, X.Cx);
	}

	private bool Logic(ref Insn i, Form form)
	{
		bool test = form.Does is Does.TestAnd or Does.TestEor, inverted = form.Does is Does.Bic or Does.Orn;
		if (i.Rn == 15 || !test && i.Rd == 15 || form.From != From.Immediate && i.Rm == 15)
			return false;
		Alu what = form.Does switch
		{
			Does.And or Does.Bic or Does.TestAnd => Alu.And,
			Does.Orr or Does.Orn => Alu.Or,
			_ => Alu.Xor
		};
		if (form.From == From.Shifted)
			Shifted(X.Cx, ref i, form.Flags);
		else if (inverted && form.From == From.Register)
			_a.Load(X.Cx, R(i.Rm));
		_a.Load(X.Ax, R(i.Rn));
		if (inverted && form.From != From.Immediate)
		{
			_a.Not(X.Cx);
			_a.Do(what, X.Ax, X.Cx);
		}
		else if (inverted)
			_a.Do(what, X.Ax, ~i.Imm);
		else
			Operand(what, ref i, form.From);
		if (form.Flags)
		{
			Keep(new Held(true, Carry.None, false));
			if (form.From == From.Immediate && i.Aux != 0)
				KeepConstant(Flags.C, CPlace, i.Aux == 2);
		}
		if (!test)
			_a.Store(R(i.Rd), X.Ax);
		return true;
	}

	private bool Move(ref Insn i, Form form, Held held)
	{
		bool inverted = form.Does == Does.Mvn;
		if (i.Rd == 15 || form.From != From.Immediate && i.Rm == 15 || form.From == From.ByRegister && i.Ra == 15)
			return false;
		if (form.From == From.Immediate)
		{
			uint value = inverted ? ~i.Imm : i.Imm;
			_a.Store(R(i.Rd), value);
			if (!form.Flags)
			{
				_held = held;
				return true;
			}
			KeepConstant(Flags.N, NPlace, (int)value < 0);
			KeepConstant(Flags.Z, ZPlace, value == 0);
			if (i.Aux != 0)
				KeepConstant(Flags.C, CPlace, i.Aux == 2);
			return true;
		}

		if (form.From == From.ByRegister)
			ShiftedByRegister(ref i, form.Flags);
		else if (form.From == From.Shifted)
			Shifted(X.Ax, ref i, form.Flags);
		else
			_a.Load(X.Ax, R(i.Rm));
		if (inverted)
			_a.Not(X.Ax);
		if (form.Flags)
		{
			_a.Test(X.Ax, X.Ax);
			Keep(new Held(true, Carry.None, false));
		}
		else if (form.From == From.Register && !inverted)
			_held = held;
		_a.Store(R(i.Rd), X.Ax);
		return true;
	}

	//Rm shifted by the lowest byte of Ra, in EAX. With the flags, the interpreter takes the amounts that leave the carry as it was or shift everything out.
	private void ShiftedByRegister(ref Insn i, bool flags)
	{
		_a.LoadByte(X.Cx, R(i.Ra));
		_a.Load(X.Ax, R(i.Rm));
		ShiftOp how = i.Shift switch
		{
			Shift.Lsl => ShiftOp.Shl,
			Shift.Lsr => ShiftOp.Shr,
			Shift.Asr => ShiftOp.Sar,
			_ => ShiftOp.Ror
		};
		if (flags)
		{
			_a.Address(X.Dx, new Place(X.Cx, -1));
			_a.Do(Alu.Cmp, X.Dx, 30);
			Slow(When.Above);
			_a.Shift(how, X.Ax);
			KeepCarry(Carry.Same);
			return;
		}
		if (how == ShiftOp.Sar)
		{
			_a.Move(X.Dx, 31);
			_a.Do(Alu.Cmp, X.Cx, 31);
			_a.MoveIf(When.Above, X.Cx, X.Dx);
		}
		_a.Shift(how, X.Ax);
		if (how is ShiftOp.Shl or ShiftOp.Shr)
		{
			_a.Move(X.Dx, 0u);
			_a.Do(Alu.Cmp, X.Cx, 32);
			_a.MoveIf(When.AboveOrEqual, X.Ax, X.Dx);
		}
	}

	private bool Arithmetic(ref Insn i, Form form)
	{
		bool compare = form.Does is Does.CompareSub or Does.CompareAdd;
		if (i.Rn == 15 || !compare && i.Rd == 15 || form.From != From.Immediate && i.Rm == 15)
			return false;
		if (form.From == From.Shifted)
			Shifted(X.Cx, ref i, false);
		Carry carry = Carry.Inverted;
		switch (form.Does)
		{
			case Does.Add or Does.Sub when i.Rd == i.Rn && form.From == From.Immediate:
				_a.Do(form.Does == Does.Add ? Alu.Add : Alu.Sub, R(i.Rd), i.Imm);
				if (form.Flags)
					Keep(new Held(true, form.Does == Does.Add ? Carry.Same : Carry.Inverted, true));
				return true;
			case Does.CompareSub when form.From == From.Immediate:
				_a.Do(Alu.Cmp, R(i.Rn), i.Imm);
				break;
			case Does.CompareSub:
				_a.Load(X.Ax, R(i.Rn));
				Operand(Alu.Cmp, ref i, form.From);
				break;
			case Does.Sub:
				_a.Load(X.Ax, R(i.Rn));
				Operand(Alu.Sub, ref i, form.From);
				break;
			case Does.Rsb:
				if (form.From == From.Immediate)
					_a.Move(X.Ax, i.Imm);
				else if (form.From == From.Register)
					_a.Load(X.Ax, R(i.Rm));
				else
					_a.Move(X.Ax, X.Cx);
				_a.Do(Alu.Sub, X.Ax, R(i.Rn));
				break;
			case Does.Sbc:
				_a.Load(X.Ax, R(i.Rn));
				_a.CompareByte(CPlace, 1);
				Operand(Alu.Sbb, ref i, form.From);
				break;
			case Does.Adc:
				_a.Load(X.Ax, R(i.Rn));
				TakeCarry();
				Operand(Alu.Adc, ref i, form.From);
				carry = Carry.Same;
				break;
			default:
				_a.Load(X.Ax, R(i.Rn));
				Operand(Alu.Add, ref i, form.From);
				carry = Carry.Same;
				break;
		}
		if (form.Flags)
			Keep(new Held(true, carry, true));
		if (!compare)
			_a.Store(R(i.Rd), X.Ax);
		return true;
	}

	//ADD and MOV with the PC on either side.
	private bool High(ref Insn i, bool adds)
	{
		HighValue(X.Ax, i.Rm);
		if (adds)
		{
			HighValue(X.Cx, i.Rn);
			_a.Do(Alu.Add, X.Ax, X.Cx);
		}
		if (i.Rd != 15)
		{
			_a.Store(R(i.Rd), X.Ax);
			return true;
		}
		_a.Do(Alu.And, X.Ax, ~1u);
		Go();
		return true;
	}

	private void HighValue(X to, int register)
	{
		if (register == 15)
			_a.Move(to, _step.At + 4);
		else
			_a.Load(to, R(register));
	}

	//Has the interpreter go to an address without the Thumb bit, or out of an exception.
	private void CheckTarget(X target)
	{
		_a.Test(target, 1);
		Slow(When.Equal);
		_a.Do(Alu.Cmp, target, 0xFFFFFFE0);
		Slow(When.AboveOrEqual);
	}

	//Makes the address in EAX one of this computer's, in RAX, when it and the words up to another so far after it are in memory. It takes EDX, and ECX when there are more.
	private void ToMemory(bool writes, int last = 0)
	{
		int limit = writes ? 24 : 20;
		_a.Move(X.Dx, X.Ax);
		_a.Shift(ShiftOp.Shr, X.Dx, 16);
		_a.Shift(ShiftOp.Shl, X.Dx, 5);
		_a.Do(Alu.Sub, X.Ax, new Place(X.R9, 16, (int)X.Dx));
		if (last == 0)
			_a.Do(Alu.Cmp, X.Ax, new Place(X.R9, limit, (int)X.Dx));
		else
		{
			_a.Address(X.Cx, new Place(X.Ax, last));
			_a.Do(Alu.Cmp, X.Cx, new Place(X.R9, limit, (int)X.Dx));
		}
		Slow(When.AboveOrEqual);
		_a.DoWide(Alu.Add, X.Ax, new Place(X.R9, 0, (int)X.Dx));
	}

	//Where a word at an address that is known is in this computer's memory, by RAX.
	private Place Known(uint address)
	{
		int reach = (int)(address >> 16) * sizeof(Reach);
		uint offset = address - _reaches[address >> 16].Base;
		if (offset > int.MaxValue / 2)
			offset = int.MaxValue / 2;
		_a.Do(Alu.Cmp, new Place(X.R9, reach + 20), offset);
		Slow(When.BelowOrEqual);
		_a.LoadWide(X.Ax, new Place(X.R9, reach));
		return new Place(X.Ax, (int)offset);
	}

	//The address a load or a store goes to, in EAX.
	private void AddressOf(ref Insn i, From from)
	{
		if (from == From.Indexed)
		{
			_a.Load(X.Ax, R(i.Rm));
			ShiftBy(ShiftOp.Shl, X.Ax, i.Amount);
			_a.Do(Alu.Add, X.Ax, R(i.Rn));
			return;
		}
		_a.Load(X.Ax, R(i.Rn));
		if (from != From.After && i.Imm != 0)
			_a.Do(Alu.Add, X.Ax, i.Imm);
	}

	private void WriteBack(ref Insn i, From from)
	{
		if (from is From.Before or From.After)
			_a.Do(Alu.Add, R(i.Rn), i.Imm);
	}

	private bool Load(ref Insn i, Form form)
	{
		bool toPc = form.Does == Does.LoadPc;
		if (form.From != From.Literal && i.Rn == 15 || form.From == From.Indexed && i.Rm == 15 || !toPc && i.Rd == 15)
			return false;
		Place from;
		if (form.From == From.Literal)
			from = Known(i.Imm);
		else
		{
			AddressOf(ref i, form.From);
			ToMemory(false);
			from = new Place(X.Ax, 0);
		}
		switch (form.Does)
		{
			case Does.LoadHalf:
				_a.LoadHalf(X.Ax, from);
				break;
			case Does.LoadByte:
				_a.LoadByte(X.Ax, from);
				break;
			case Does.LoadSignedHalf:
				_a.LoadSignedHalf(X.Ax, from);
				break;
			case Does.LoadSignedByte:
				_a.LoadSignedByte(X.Ax, from);
				break;
			default:
				_a.Load(X.Ax, from);
				break;
		}
		if (toPc)
			CheckTarget(X.Ax);
		WriteBack(ref i, form.From);
		if (!toPc)
		{
			_a.Store(R(i.Rd), X.Ax);
			return true;
		}
		_a.Do(Alu.And, X.Ax, ~1u);
		Go();
		return true;
	}

	private bool Store(ref Insn i, Form form)
	{
		if (i.Rn == 15 || form.From == From.Indexed && i.Rm == 15 || i.Rd == 15)
			return false;
		AddressOf(ref i, form.From);
		ToMemory(true);
		_a.Load(X.Cx, R(i.Rd));
		Place to = new(X.Ax, 0);
		if (form.Does == Does.StoreWord)
			_a.Store(to, X.Cx);
		else if (form.Does == Does.StoreHalf)
			_a.StoreHalf(to, X.Cx);
		else
			_a.StoreByte(to, X.Cx);
		WriteBack(ref i, form.From);
		return true;
	}

	//Has the interpreter fault an address in EAX that is not a word's.
	private void CheckAligned()
	{
		_a.Test(X.Ax, 3);
		Slow(When.NotEqual);
	}

	private bool Pair(ref Insn i, Form form)
	{
		bool loads = form.Does == Does.LoadDouble;
		if (i.Rn == 15 || i.Rd == 15 || i.Ra == 15 || form.From is From.Literal or From.Indexed)
			return false;
		AddressOf(ref i, form.From);
		CheckAligned();
		ToMemory(!loads, 4);
		if (loads)
		{
			_a.Load(X.Cx, new Place(X.Ax, 0));
			_a.Load(X.Dx, new Place(X.Ax, 4));
			WriteBack(ref i, form.From);
			_a.Store(R(i.Rd), X.Cx);
			_a.Store(R(i.Ra), X.Dx);
			return true;
		}
		_a.Load(X.Cx, R(i.Rd));
		_a.Load(X.Dx, R(i.Ra));
		_a.Store(new Place(X.Ax, 0), X.Cx);
		_a.Store(new Place(X.Ax, 4), X.Dx);
		WriteBack(ref i, form.From);
		return true;
	}

	//The address LDM and STM begin at, made one of this computer's.
	private void ManyFrom(ref Insn i, bool writes, int size)
	{
		_a.Load(X.Ax, R(i.Rn));
		if (i.Amount != 0)
			_a.Do(Alu.Sub, X.Ax, (uint)size);
		CheckAligned();
		ToMemory(writes, size - 4);
	}

	private void ManyBack(ref Insn i, int size)
	{
		if (i.Aux != 0)
			_a.Do(i.Amount != 0 ? Alu.Sub : Alu.Add, R(i.Rn), (uint)size);
	}

	private bool LoadMany(ref Insn i)
	{
		int size = BitOperations.PopCount(i.Imm) * 4;
		if (size == 0 || i.Rn == 15)
			return false;
		bool toPc = (i.Imm & 1u << 15) != 0;
		ManyFrom(ref i, false, size);
		if (toPc)
		{
			_a.Load(X.Cx, new Place(X.Ax, size - 4));
			CheckTarget(X.Cx);
		}
		int from = 0;
		for (uint left = i.Imm & 0x7FFF; left != 0; left &= left - 1, from += 4)
		{
			_a.Load(X.Dx, new Place(X.Ax, from));
			_a.Store(R(BitOperations.TrailingZeroCount(left)), X.Dx);
		}
		if ((i.Imm >> i.Rn & 1) == 0)
			ManyBack(ref i, size);
		if (!toPc)
			return true;
		_a.Move(X.Ax, X.Cx);
		_a.Do(Alu.And, X.Ax, ~1u);
		Go();
		return true;
	}

	private bool StoreMany(ref Insn i)
	{
		int size = BitOperations.PopCount(i.Imm) * 4;
		if (size == 0 || i.Rn == 15 || (i.Imm & 1u << 15) != 0)
			return false;
		ManyFrom(ref i, true, size);
		int to = 0;
		for (uint left = i.Imm; left != 0; left &= left - 1, to += 4)
		{
			_a.Load(X.Dx, R(BitOperations.TrailingZeroCount(left)));
			_a.Store(new Place(X.Ax, to), X.Dx);
		}
		ManyBack(ref i, size);
		return true;
	}

	private bool Table(ref Insn i)
	{
		if (i.Rm == 15)
			return false;
		HighValue(X.Ax, i.Rn);
		_a.Load(X.Cx, R(i.Rm));
		if (i.Aux != 0)
			_a.Do(Alu.Add, X.Cx, X.Cx);
		_a.Do(Alu.Add, X.Ax, X.Cx);
		ToMemory(false);
		if (i.Aux != 0)
			_a.LoadHalf(X.Cx, new Place(X.Ax, 0));
		else
			_a.LoadByte(X.Cx, new Place(X.Ax, 0));
		_a.Address(X.Ax, new Place(X.Cx, (int)(_step.At + 4), (int)X.Cx));
		Go();
		return true;
	}

	private bool Extend(ref Insn i)
	{
		if (i.Aux is 2 or 3 || i.Rm == 15 || i.Rd == 15)
			return false;
		bool bytes = i.Aux >= 4, signed = i.Aux is 0 or 4;
		if (bytes || i.Amount <= 16)
		{
			Place from = new(X.Di, i.Rm * 4 + i.Amount / 8);
			if (bytes && signed)
				_a.LoadSignedByte(X.Ax, from);
			else if (bytes)
				_a.LoadByte(X.Ax, from);
			else if (signed)
				_a.LoadSignedHalf(X.Ax, from);
			else
				_a.LoadHalf(X.Ax, from);
		}
		else
		{
			_a.Load(X.Ax, R(i.Rm));
			_a.Shift(ShiftOp.Ror, X.Ax, i.Amount);
			if (signed)
				_a.SignedHalf(X.Ax, X.Ax);
			else
				_a.Half(X.Ax, X.Ax);
		}
		if (i.Rn != 15)
			_a.Do(Alu.Add, X.Ax, R(i.Rn));
		_a.Store(R(i.Rd), X.Ax);
		return true;
	}

	private bool Multiply(ref Insn i, Does does)
	{
		if (i.Rn == 15 || i.Rm == 15 || i.Rd == 15)
			return false;
		switch (does)
		{
			case Does.Multiply or Does.MultiplyFlags:
				_a.Load(X.Ax, R(i.Rn));
				_a.Multiply(X.Ax, R(i.Rm));
				if (does == Does.MultiplyFlags)
				{
					_a.Test(X.Ax, X.Ax);
					Keep(new Held(true, Carry.None, false));
				}
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.MultiplyAdd or Does.MultiplySubtract:
				if (i.Ra == 15)
					return false;
				_a.Load(X.Cx, R(i.Rn));
				_a.Multiply(X.Cx, R(i.Rm));
				_a.Load(X.Ax, R(i.Ra));
				_a.Do(does == Does.MultiplyAdd ? Alu.Add : Alu.Sub, X.Ax, X.Cx);
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.MultiplyHalves:
				_a.LoadSignedHalf(X.Ax, new Place(X.Di, i.Rn * 4 + (int)(i.Aux >> 1 & 1) * 2));
				_a.LoadSignedHalf(X.Cx, new Place(X.Di, i.Rm * 4 + (int)(i.Aux & 1) * 2));
				_a.Multiply(X.Ax, X.Cx);
				if (i.Ra != 15)
				{
					//The sum that does not fit sets Q.
					_a.Do(Alu.Add, X.Ax, R(i.Ra));
					Slow(When.Overflow);
				}
				_a.Store(R(i.Rd), X.Ax);
				return true;
			case Does.Divide or Does.DivideSigned:
				bool signed = does == Does.DivideSigned;
				_a.Load(X.Cx, R(i.Rm));
				if (signed)
				{
					//By 0, and by -1, which may not fit.
					_a.Address(X.Dx, new Place(X.Cx, 1));
					_a.Do(Alu.Cmp, X.Dx, 1);
					Slow(When.BelowOrEqual);
				}
				else
				{
					_a.Test(X.Cx, X.Cx);
					Slow(When.Equal);
				}
				_a.Load(X.Ax, R(i.Rn));
				if (signed)
				{
					_a.SignIntoDx();
					_a.DivideSigned(X.Cx);
				}
				else
				{
					_a.Move(X.Dx, 0u);
					_a.Divide(X.Cx);
				}
				_a.Store(R(i.Rd), X.Ax);
				return true;
			default:
				if (i.Ra == 15)
					return false;
				_a.Load(X.Ax, R(i.Rn));
				if (does is Does.MultiplyLongSigned or Does.MultiplyAddLongSigned)
					_a.MultiplySigned(R(i.Rm));
				else
					_a.Multiply(R(i.Rm));
				if (does is Does.MultiplyAddLong or Does.MultiplyAddLongSigned)
				{
					_a.Do(Alu.Add, X.Ax, R(i.Ra));
					_a.Do(Alu.Adc, X.Dx, R(i.Rd));
				}
				else if (does == Does.MultiplyAddAddLong)
				{
					_a.Do(Alu.Add, X.Ax, R(i.Rd));
					_a.Do(Alu.Adc, X.Dx, 0u);
					_a.Do(Alu.Add, X.Ax, R(i.Ra));
					_a.Do(Alu.Adc, X.Dx, 0u);
				}
				_a.Store(R(i.Ra), X.Ax);
				_a.Store(R(i.Rd), X.Dx);
				return true;
		}
	}

	//Has the interpreter run a block's first FPU instruction when the FPU is off, or on and not yet used.
	private void CheckFloats()
	{
		if (_floats)
			return;
		_a.CompareByte(FloatsPlace, 0);
		Slow(When.Equal);
		_floats = true;
	}

	//Keeps XMM0 as a register, unless it is infinite or not a number: what that does to FPSCR is the interpreter's.
	private void KeepFloat(bool wide, int register, bool negated = false)
	{
		_a.FloatBits(wide, X.Ax, 0);
		if (wide)
		{
			_a.AddressWide(X.Cx, new Place(X.Ax, 0, (int)X.Ax));
			_a.ShiftWide(ShiftOp.Shr, X.Cx, 53);
			_a.Do(Alu.Cmp, X.Cx, 0x7FF);
			Slow(When.Equal);
			if (negated)
				_a.ChangeBit(true, X.Ax, 63);
			_a.StoreWide(D(register), X.Ax);
			return;
		}
		_a.Address(X.Cx, new Place(X.Ax, 0, (int)X.Ax));
		_a.Do(Alu.Cmp, X.Cx, 0xFF000000);
		Slow(When.AboveOrEqual);
		if (negated)
			_a.ChangeBit(false, X.Ax, 31);
		_a.Store(S(register), X.Ax);
	}

	private void LoadFloat(bool wide, int to, int register, bool negated)
	{
		if (!negated)
		{
			_a.FloatLoad(wide, to, Float(wide, register));
			return;
		}
		if (wide)
			_a.LoadWide(X.Ax, D(register));
		else
			_a.Load(X.Ax, S(register));
		_a.ChangeBit(wide, X.Ax, wide ? 63 : 31);
		_a.FloatFromBits(wide, to, X.Ax);
	}

	private bool Floats(ref Insn i, Form form)
	{
		bool wide = form.Wide;
		const int add = 0x58, multiply = 0x59, subtract = 0x5C, divide = 0x5E, root = 0x51;
		switch (form.Does)
		{
			case Does.FloatArithmetic:
				CheckFloats();
				_a.FloatLoad(wide, 0, Float(wide, i.Rn));
				_a.Float(wide, i.Aux switch
				{
					0 => add,
					1 => subtract,
					2 or 3 => multiply,
					_ => divide
				}, 0, Float(wide, i.Rm));
				KeepFloat(wide, i.Rd, i.Aux == 3);
				return true;
			case Does.FloatAccumulate:
				CheckFloats();
				_a.FloatLoad(wide, 1, Float(wide, i.Rn));
				_a.Float(wide, multiply, 1, Float(wide, i.Rm));
				LoadFloat(wide, 0, i.Rd, (i.Aux & 2) != 0);
				_a.Float(wide, (i.Aux & 1) != 0 ? subtract : add, 0, 1);
				KeepFloat(wide, i.Rd);
				return true;
			case Does.FloatFused:
				CheckFloats();
				LoadFloat(wide, 0, i.Rd, (i.Aux & 2) != 0);
				LoadFloat(wide, 1, i.Rn, (i.Aux & 1) != 0);
				_a.FloatLoad(wide, 2, Float(wide, i.Rm));
				_a.FloatFused(wide, 0, 1, 2);
				KeepFloat(wide, i.Rd);
				return true;
			case Does.FloatRoot:
				CheckFloats();
				_a.FloatZero(0);
				_a.Float(wide, root, 0, Float(wide, i.Rm));
				KeepFloat(wide, i.Rd);
				return true;
			case Does.FloatMove:
				CheckFloats();
				if (wide)
					_a.LoadWide(X.Ax, D(i.Rm));
				else
					_a.Load(X.Ax, S(i.Rm));
				if (i.Aux == 1)
					_a.ClearBit(wide, X.Ax, wide ? 63 : 31);
				else if (i.Aux != 0)
					_a.ChangeBit(wide, X.Ax, wide ? 63 : 31);
				if (wide)
					_a.StoreWide(D(i.Rd), X.Ax);
				else
					_a.Store(S(i.Rd), X.Ax);
				return true;
			case Does.FloatConstant:
				CheckFloats();
				_a.Store(S(i.Rd), i.Imm);
				return true;
			case Does.DoubleConstant:
				CheckFloats();
				_a.MoveWide(X.Ax, (nint)((ulong)i.Imm << 32));
				_a.StoreWide(D(i.Rd), X.Ax);
				return true;
			case Does.FloatCompare:
				CheckFloats();
				_a.FloatLoad(wide, 0, Float(wide, i.Rd));
				if ((i.Aux & 1) != 0)
				{
					_a.FloatZero(1);
					_a.FloatCompare(wide, 0, 1);
				}
				else
					_a.FloatCompare(wide, 0, Float(wide, i.Rm));
				Slow(When.Parity);
				_a.Move(X.Cx, 2u << 28);
				_a.Move(X.Dx, 8u << 28);
				_a.MoveIf(When.Below, X.Cx, X.Dx);
				_a.Move(X.Dx, 6u << 28);
				_a.MoveIf(When.Equal, X.Cx, X.Dx);
				_a.Load(X.Ax, StatusPlace);
				_a.Do(Alu.And, X.Ax, 0x0FFFFFFF);
				_a.Do(Alu.Or, X.Ax, X.Cx);
				_a.Store(StatusPlace, X.Ax);
				return true;
			case Does.StatusToCore:
				CheckFloats();
				_a.Load(X.Ax, StatusPlace);
				if (i.Rd != 15)
				{
					_a.Store(R(i.Rd), X.Ax);
					return true;
				}
				_a.TakeBit(X.Ax, 31);
				_a.Set(When.Below, NPlace);
				_a.TakeBit(X.Ax, 30);
				_a.Set(When.Below, ZPlace);
				_a.TakeBit(X.Ax, 29);
				_a.Set(When.Below, CPlace);
				_a.TakeBit(X.Ax, 28);
				_a.Set(When.Below, VPlace);
				return true;

			//A program cannot have FPSCR round any way but to nearest here, as cvtsd2si does.
			case Does.FloatToInteger when i.Aux is 4 or 5:
				CheckFloats();
				_a.FloatTo(wide, i.Aux == 4, X.Ax, Float(wide, i.Rm));
				if (i.Imm != 0)
					_a.SignedWord(X.Cx, X.Ax);
				else
					_a.Move(X.Cx, X.Ax);
				_a.DoWide(Alu.Cmp, X.Cx, X.Ax);
				Slow(When.NotEqual);
				_a.Store(S(i.Rd), X.Ax);
				return true;
			case Does.IntegerToFloat:
				CheckFloats();
				_a.Load(X.Ax, S(i.Rm));
				if (i.Imm != 0)
					_a.SignedWord(X.Ax, X.Ax);
				_a.FloatZero(0);
				_a.FloatFrom(wide, 0, X.Ax);
				_a.FloatStore(wide, Float(wide, i.Rd), 0);
				return true;
			case Does.SingleToDouble:
				CheckFloats();
				_a.FloatLoad(false, 1, S(i.Rm));
				_a.FloatCompare(false, 1, 1);
				Slow(When.Parity);
				_a.FloatZero(0);
				_a.FloatConvert(false, 0, S(i.Rm));
				_a.FloatStore(true, D(i.Rd), 0);
				return true;
			case Does.DoubleToSingle:
				CheckFloats();
				_a.FloatZero(0);
				_a.FloatConvert(true, 0, D(i.Rm));
				KeepFloat(false, i.Rd);
				return true;

			case Does.FloatFromCore or Does.FloatToCore:
				if (i.Rd == 15)
					return false;
				CheckFloats();
				(Place from, Place to) = form.Does == Does.FloatFromCore ? (R(i.Rd), S(i.Rn)) : (S(i.Rn), R(i.Rd));
				_a.Load(X.Ax, from);
				_a.Store(to, X.Ax);
				return true;
			case Does.PairFromCore:
				if (i.Rd == 15 || i.Rn == 15 || i.Rm == 31)
					return false;
				CheckFloats();
				_a.Load(X.Ax, R(i.Rd));
				_a.Load(X.Cx, R(i.Rn));
				_a.ShiftWide(ShiftOp.Shl, X.Cx, 32);
				_a.DoWide(Alu.Or, X.Ax, X.Cx);
				_a.StoreWide(S(i.Rm), X.Ax);
				return true;
			case Does.PairToCore:
				if (i.Rd == 15 || i.Rn == 15 || i.Rm == 31)
					return false;
				CheckFloats();
				_a.Load(X.Ax, S(i.Rm));
				_a.Load(X.Cx, S(i.Rm + 1));
				_a.Store(R(i.Rd), X.Ax);
				_a.Store(R(i.Rn), X.Cx);
				return true;

			case Does.FloatLoad or Does.DoubleLoad:
				CheckFloats();
				bool two = form.Does == Does.DoubleLoad;
				FloatAddress(ref i);
				ToMemory(false, two ? 4 : 0);
				if (two)
				{
					_a.LoadWide(X.Ax, new Place(X.Ax, 0));
					_a.StoreWide(S(i.Rd), X.Ax);
				}
				else
				{
					_a.Load(X.Ax, new Place(X.Ax, 0));
					_a.Store(S(i.Rd), X.Ax);
				}
				return true;
			case Does.FloatStore or Does.DoubleStore:
				if (i.Rn == 15)
					return false;
				CheckFloats();
				two = form.Does == Does.DoubleStore;
				FloatAddress(ref i);
				ToMemory(true, two ? 4 : 0);
				if (two)
				{
					_a.LoadWide(X.Cx, S(i.Rd));
					_a.StoreWide(new Place(X.Ax, 0), X.Cx);
				}
				else
				{
					_a.Load(X.Cx, S(i.Rd));
					_a.Store(new Place(X.Ax, 0), X.Cx);
				}
				return true;
			case Does.FloatLoadMany or Does.FloatStoreMany:
				return ManyFloats(ref i, form.Does == Does.FloatLoadMany);
			default:
				return false;
		}
	}

	private void FloatAddress(ref Insn i)
	{
		if (i.Rn == 15)
			_a.Move(X.Ax, i.Imm);
		else
			AddressOf(ref i, From.Offset);
		CheckAligned();
	}

	private bool ManyFloats(ref Insn i, bool loads)
	{
		if (i.Rn == 15)
			return false;
		int count = (int)i.Imm;
		CheckFloats();
		ManyFrom(ref i, !loads, count * 4);
		bool twos = ((i.Rd | count) & 1) == 0;
		for (int k = 0; k < count; k += twos ? 2 : 1)
		{
			(Place from, Place to) = loads ? (new Place(X.Ax, k * 4), S(i.Rd + k)) : (S(i.Rd + k), new Place(X.Ax, k * 4));
			if (twos)
			{
				_a.LoadWide(X.Dx, from);
				_a.StoreWide(to, X.Dx);
			}
			else
			{
				_a.Load(X.Dx, from);
				_a.Store(to, X.Dx);
			}
		}
		ManyBack(ref i, count * 4);
		return true;
	}
}
