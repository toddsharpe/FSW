using System;

namespace Synth;

public enum FaultKind
{
	Bus,
	Execute,
	Undefined,
	State,
	NoCoprocessor,
	Unaligned,
	DivideByZero,
	SupervisorCall,
	Breakpoint
}

//Raised by an instruction that faults; the core takes it as its exception. Address is the memory that could not be reached.
public sealed class CpuFault(FaultKind kind, uint address = 0) : Exception($"{kind} fault at 0x{address:x8}")
{
	public FaultKind Kind => kind;
	public uint Address => address;
}

//Something the firmware did that Synth has no model of. It ends the run: what came after would not be what the chip does.
public sealed class NotModeled(string what) : Exception(what);
