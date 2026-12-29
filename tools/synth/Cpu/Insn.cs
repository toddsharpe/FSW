namespace Synth;

//One decoded instruction: the function that runs it and what the encoding gave it. Rd, Rn, Rm and Ra are register numbers, S or D ones for the FPU.
public unsafe struct Insn
{
	public delegate*<Cpu, ref Insn, void> Run;
	public uint Imm;
	public uint Aux;
	public byte Rd;
	public byte Rn;
	public byte Rm;
	public byte Ra;
	public Shift Shift;
	public byte Amount;
	public byte Size;
	public bool InIt;
	public Jump Jump;
}

//Whether an instruction is a branch to Imm, taken always or by the condition in Rd.
public enum Jump : byte
{
	None,
	Always,
	Condition
}

public enum Shift : byte
{
	Lsl,
	Lsr,
	Asr,
	Ror,
	Rrx
}
