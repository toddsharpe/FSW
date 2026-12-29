using System.Collections.Generic;

namespace Synth;

//What an instruction does, for the Translator, which writes code for these and has the interpreter run the rest.
internal enum Does
{
	Other,

	//Logic, then its tests.
	And,
	Bic,
	Orr,
	Orn,
	Eor,
	Mov,
	Mvn,
	TestAnd,
	TestEor,

	//Arithmetic, then its comparisons.
	Add,
	Adc,
	Sub,
	Sbc,
	Rsb,
	CompareSub,
	CompareAdd,

	Constant,
	MoveTop,
	AddHigh,
	MoveHigh,
	Nothing,
	IfThen,

	Branch,
	BranchIf,
	BranchLink,
	BranchExchange,
	BranchLinkExchange,
	CompareBranch,
	TableBranch,

	LoadWord,
	LoadHalf,
	LoadByte,
	LoadSignedHalf,
	LoadSignedByte,
	LoadPc,
	LoadDouble,
	LoadMany,
	StoreWord,
	StoreHalf,
	StoreByte,
	StoreDouble,
	StoreMany,

	Extend,
	Reverse,
	CountZeros,
	ExtractSigned,
	Extract,
	Insert,
	Multiply,
	MultiplyFlags,
	MultiplyAdd,
	MultiplySubtract,
	MultiplyHalves,
	MultiplyLong,
	MultiplyLongSigned,
	MultiplyAddLong,
	MultiplyAddLongSigned,
	MultiplyAddAddLong,
	Divide,
	DivideSigned,

	FloatArithmetic,
	FloatAccumulate,
	FloatFused,
	FloatMove,
	FloatRoot,
	FloatConstant,
	DoubleConstant,
	FloatCompare,
	FloatToInteger,
	IntegerToFloat,
	SingleToDouble,
	DoubleToSingle,
	FloatFromCore,
	FloatToCore,
	PairFromCore,
	PairToCore,
	StatusToCore,
	FloatLoad,
	FloatStore,
	DoubleLoad,
	DoubleStore,
	FloatLoadMany,
	FloatStoreMany
}

//Where an instruction's operand or its address comes from.
internal enum From
{
	None,
	Immediate,
	Register,
	Shifted,
	ByRegister,
	Offset,
	Before,
	After,
	Indexed,
	Literal
}

//An instruction's kind, its operand's, whether it sets the flags and whether it is in double precision.
internal readonly record struct Form(Does Does, From From = From.None, bool Flags = false, bool Wide = false);

public sealed unsafe partial class Cpu
{
	private static readonly Dictionary<nint, Form> Forms = Known();

	//What an instruction is, by the function that runs it. One that is not known is Other.
	internal static Form FormOf(ref Insn insn) => Forms.GetValueOrDefault((nint)insn.Run);

	private static Dictionary<nint, Form> Known()
	{
		Dictionary<nint, Form> forms = [];

		void Is(delegate*<Cpu, ref Insn, void> run, Form form) => forms[(nint)run] = form;

		void Logic<TOp>(Does does) where TOp : struct, ILogic
		{
			Is(&Cpu.Logic<TOp, Immediate, Yes>, new(does, From.Immediate, true));
			Is(&Cpu.Logic<TOp, Immediate, No>, new(does, From.Immediate));
			Is(&Cpu.Logic<TOp, Register, Yes>, new(does, From.Register, true));
			Is(&Cpu.Logic<TOp, Register, No>, new(does, From.Register));
			Is(&Cpu.Logic<TOp, Shifted, Yes>, new(does, From.Shifted, true));
			Is(&Cpu.Logic<TOp, Shifted, No>, new(does, From.Shifted));
		}

		void Test<TOp>(Does does) where TOp : struct, ILogic
		{
			Is(&Cpu.Test<TOp, Immediate>, new(does, From.Immediate, true));
			Is(&Cpu.Test<TOp, Register>, new(does, From.Register, true));
			Is(&Cpu.Test<TOp, Shifted>, new(does, From.Shifted, true));
		}

		void Arithmetic<TOp>(Does does) where TOp : struct, IArithmetic
		{
			Is(&Cpu.Arithmetic<TOp, Immediate, Yes>, new(does, From.Immediate, true));
			Is(&Cpu.Arithmetic<TOp, Immediate, No>, new(does, From.Immediate));
			Is(&Cpu.Arithmetic<TOp, Register, Yes>, new(does, From.Register, true));
			Is(&Cpu.Arithmetic<TOp, Register, No>, new(does, From.Register));
			Is(&Cpu.Arithmetic<TOp, Shifted, Yes>, new(does, From.Shifted, true));
			Is(&Cpu.Arithmetic<TOp, Shifted, No>, new(does, From.Shifted));
		}

		void Compare<TOp>(Does does) where TOp : struct, IArithmetic
		{
			Is(&Cpu.Compare<TOp, Immediate>, new(does, From.Immediate, true));
			Is(&Cpu.Compare<TOp, Register>, new(does, From.Register, true));
			Is(&Cpu.Compare<TOp, Shifted>, new(does, From.Shifted, true));
		}

		void Transfers<TAddress>(From from) where TAddress : struct, IAddress
		{
			Is(&Load<Word, TAddress>, new(Does.LoadWord, from));
			Is(&Load<Half, TAddress>, new(Does.LoadHalf, from));
			Is(&Load<Byte, TAddress>, new(Does.LoadByte, from));
			Is(&Load<SignedHalf, TAddress>, new(Does.LoadSignedHalf, from));
			Is(&Load<SignedByte, TAddress>, new(Does.LoadSignedByte, from));
			Is(&LoadPc<TAddress>, new(Does.LoadPc, from));
			Is(&LoadDouble<TAddress>, new(Does.LoadDouble, from));
			Is(&Store<Word, TAddress>, new(Does.StoreWord, from));
			Is(&Store<Half, TAddress>, new(Does.StoreHalf, from));
			Is(&Store<Byte, TAddress>, new(Does.StoreByte, from));
			Is(&StoreDouble<TAddress>, new(Does.StoreDouble, from));
		}

		Logic<And>(Does.And);
		Logic<Bic>(Does.Bic);
		Logic<Orr>(Does.Orr);
		Logic<Orn>(Does.Orn);
		Logic<Eor>(Does.Eor);
		Logic<Mov>(Does.Mov);
		Logic<Mvn>(Does.Mvn);
		Is(&Cpu.Logic<Mov, ByRegister, Yes>, new(Does.Mov, From.ByRegister, true));
		Is(&Cpu.Logic<Mov, ByRegister, No>, new(Does.Mov, From.ByRegister));
		Test<And>(Does.TestAnd);
		Test<Eor>(Does.TestEor);
		Arithmetic<Add>(Does.Add);
		Arithmetic<Adc>(Does.Adc);
		Arithmetic<Sub>(Does.Sub);
		Arithmetic<Sbc>(Does.Sbc);
		Arithmetic<Rsb>(Does.Rsb);
		Compare<Sub>(Does.CompareSub);
		Compare<Add>(Does.CompareAdd);

		Is(&Constant, new(Does.Constant));
		Is(&MoveTop, new(Does.MoveTop));
		Is(&AddHigh, new(Does.AddHigh));
		Is(&MoveHigh, new(Does.MoveHigh));
		Is(&Nothing, new(Does.Nothing));
		Is(&IfThen, new(Does.IfThen));
		Is(&Branch, new(Does.Branch));
		Is(&BranchIf, new(Does.BranchIf));
		Is(&BranchLink, new(Does.BranchLink));
		Is(&BranchExchange, new(Does.BranchExchange));
		Is(&BranchLinkExchange, new(Does.BranchLinkExchange));
		Is(&CompareBranch, new(Does.CompareBranch));
		Is(&TableBranch, new(Does.TableBranch));

		Transfers<Offset>(From.Offset);
		Transfers<Before>(From.Before);
		Transfers<After>(From.After);
		Transfers<Indexed>(From.Indexed);
		Transfers<Literal>(From.Literal);
		Is(&LoadMany, new(Does.LoadMany));
		Is(&StoreMany, new(Does.StoreMany));

		Is(&Extend, new(Does.Extend));
		Is(&Reverse, new(Does.Reverse));
		Is(&CountZeros, new(Does.CountZeros));
		Is(&ExtractSigned, new(Does.ExtractSigned));
		Is(&Extract, new(Does.Extract));
		Is(&Insert, new(Does.Insert));
		Is(&Multiply, new(Does.Multiply));
		Is(&MultiplyFlags, new(Does.MultiplyFlags, Flags: true));
		Is(&MultiplyAdd, new(Does.MultiplyAdd));
		Is(&MultiplySubtract, new(Does.MultiplySubtract));
		Is(&MultiplyHalves, new(Does.MultiplyHalves));
		Is(&MultiplyLong, new(Does.MultiplyLong));
		Is(&MultiplyLongSigned, new(Does.MultiplyLongSigned));
		Is(&MultiplyAddLong, new(Does.MultiplyAddLong));
		Is(&MultiplyAddLongSigned, new(Does.MultiplyAddLongSigned));
		Is(&MultiplyAddAddLong, new(Does.MultiplyAddAddLong));
		Is(&Divide, new(Does.Divide));
		Is(&DivideSigned, new(Does.DivideSigned));

		Is(&FloatArithmetic<float, Single>, new(Does.FloatArithmetic));
		Is(&FloatArithmetic<double, Double>, new(Does.FloatArithmetic, Wide: true));
		Is(&FloatAccumulate<float, Single>, new(Does.FloatAccumulate));
		Is(&FloatAccumulate<double, Double>, new(Does.FloatAccumulate, Wide: true));
		Is(&FloatFused<float, Single>, new(Does.FloatFused));
		Is(&FloatFused<double, Double>, new(Does.FloatFused, Wide: true));
		Is(&FloatMove<float, Single>, new(Does.FloatMove));
		Is(&FloatMove<double, Double>, new(Does.FloatMove, Wide: true));
		Is(&FloatRoot<float, Single>, new(Does.FloatRoot));
		Is(&FloatRoot<double, Double>, new(Does.FloatRoot, Wide: true));
		Is(&FloatCompare<float, Single>, new(Does.FloatCompare));
		Is(&FloatCompare<double, Double>, new(Does.FloatCompare, Wide: true));
		Is(&FloatToInteger<float, Single>, new(Does.FloatToInteger));
		Is(&FloatToInteger<double, Double>, new(Does.FloatToInteger, Wide: true));
		Is(&IntegerToFloat<float, Single>, new(Does.IntegerToFloat));
		Is(&IntegerToFloat<double, Double>, new(Does.IntegerToFloat, Wide: true));
		Is(&FloatConstant, new(Does.FloatConstant));
		Is(&DoubleConstant, new(Does.DoubleConstant));
		Is(&SingleToDouble, new(Does.SingleToDouble));
		Is(&DoubleToSingle, new(Does.DoubleToSingle, Wide: true));
		Is(&FloatFromCore, new(Does.FloatFromCore));
		Is(&FloatToCore, new(Does.FloatToCore));
		Is(&PairFromCore, new(Does.PairFromCore));
		Is(&PairToCore, new(Does.PairToCore));
		Is(&StatusToCore, new(Does.StatusToCore));
		Is(&FloatLoad, new(Does.FloatLoad));
		Is(&FloatStore, new(Does.FloatStore));
		Is(&DoubleLoad, new(Does.DoubleLoad));
		Is(&DoubleStore, new(Does.DoubleStore));
		Is(&FloatLoadMany, new(Does.FloatLoadMany));
		Is(&FloatStoreMany, new(Does.FloatStoreMany));
		return forms;
	}
}
