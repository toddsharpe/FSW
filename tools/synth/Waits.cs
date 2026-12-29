using System;

namespace Synth;

//Skips the time FSW's programs spend waiting. SleepUntil and SpinUntil turn in a loop until the board's clock reaches a time, doing what little there is to do each time round; here the core sleeps between turns, until the time comes, anything happens on the chip, or a while passes. Synth.Machine runs the same without it, and slower.
public sealed unsafe class Waits
{
	private static readonly string[] Names = ["_ZN7Control8Platform10SleepUntilEx", "_ZN7Control8Platform9SpinUntilEx"];

	private readonly Machine _machine;
	private readonly Core _core;
	private readonly long _step;
	private readonly (uint From, uint To)[] _functions;
	private readonly Rcc _rcc;
	private readonly Timer _low, _middle, _high;
	private long _until;

	//The longest the core sleeps between turns, so what a turn does by the clock alone is at most that late.
	public static readonly long Step = 50 * Time.Microsecond;

	private Waits(Machine machine, Core core, long step, (uint, uint)[] functions)
	{
		_machine = machine;
		_core = core;
		_step = step;
		_functions = functions;
		_rcc = machine.Device<Rcc>("RCC");
		_low = machine.Device<Timer>("TIM3");
		_middle = machine.Device<Timer>("TIM4");
		_high = machine.Device<Timer>("TIM5");
	}

	//Finds the waits in a core's program, when it has them.
	public static void Skip(Machine machine, Core core)
	{
		if (core.Image == null)
			return;
		(uint, uint)[] functions = [];
		foreach (string name in Names)
			if (core.Image.Find(name) is { } symbol)
				functions = [.. functions, (symbol.Address, symbol.Address + symbol.Size)];
		if (functions.Length > 0)
			core.Cpu.Waits = new Waits(machine, core, Step, functions);
	}

	private delegate*<Cpu, ref Insn, void> _first;

	//Looks at an instruction as it is decoded: a wait's first, where its argument is still in R0 and R1, and each branch back to its start.
	internal void Mark(Cpu cpu, uint pc, ref Insn insn)
	{
		foreach ((uint from, uint to) in _functions)
		{
			if (pc < from || pc >= to)
				continue;
			if (pc == from)
			{
				_first = insn.Run;
				insn.Run = &Begin;
			}
			else if (insn.Jump != Jump.None && insn.Imm < pc && insn.Imm >= from)
			{
				insn.Run = insn.Jump == Jump.Condition ? &TurnIf : &Turn;
			}
		}
	}

	private static void Begin(Cpu cpu, ref Insn insn)
	{
		Waits waits = cpu.Waits;
		waits._until = (long)((ulong)cpu.R[1] << 32 | cpu.R[0]);
		waits._first(cpu, ref insn);
	}

	private static void Turn(Cpu cpu, ref Insn insn)
	{
		cpu.R[15] = insn.Imm;
		cpu.Waits.Sleep();
	}

	private static void TurnIf(Cpu cpu, ref Insn insn)
	{
		if (!cpu.Passed(insn.Rd))
			return;
		cpu.R[15] = insn.Imm;
		cpu.Waits.Sleep();
	}

	//The board's clock, as TimerClock reads it: TIM3 carries into TIM4 and that into TIM5, at the timers' clock.
	private long Clock()
	{
		ulong count = (ulong)_high.Read(0x24) << 32 | _middle.Read(0x24) << 16 | _low.Read(0x24);
		return (long)((UInt128)count * 1_000_000_000 / (ulong)_rcc.TimerFrequency(false));
	}

	private void Sleep()
	{
		long left = (_until - Clock()) * Time.Nanosecond;
		//The M4's wait does nothing each turn, so it can sleep to the end.
		long most = _core.Index == 0 ? _step : long.MaxValue;
		if (left > 0)
			_machine.Sleep(_machine.Now + Math.Min(left, most));
	}
}
