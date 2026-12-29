using System;
using System.Collections.Generic;
using System.Text;

namespace Synth.Tests;

//A NUCLEO-H755 running one driver test, by the image src/platform/stm32h7/tests makes: its cores, and the outside world for the test to act out. The program and the test meet in a mailbox in the core's memory, so a test's own device is never what reports on it.
public sealed class DriverBoard
{
	private const string Made = "make -C src/platform/stm32h7 tests";
	private const uint RunM4 = 0xFFFFFFFF;

	//The mailbox, as DriverTest.h has it.
	private const uint State = 0;
	private const uint Select = 4;
	private const uint Signaled = 8;
	private const uint Answered = 12;
	private const uint Expression = 16;
	private const uint File = 20;
	private const uint Line = 24;
	private const uint TextLength = 28;
	private const uint Text = 32;

	private const uint Ready = 1;
	private const uint Running = 2;
	private const uint Passed = 3;
	private const uint Failed = 4;

	private readonly Core _core;
	private readonly uint _mailbox;
	private readonly string _test;

	public Nucleo Board { get; } = new();
	public Machine Machine => Board.Machine;

	//What the UART's TX pin sent since the test began.
	public List<byte> Sent { get; } = [];

	public static Image Drivers(string core) => Repo.Program($"tests/drivers_{core}.elf", Made);

	//The tests an image has, by the table its linker made of them.
	public static IReadOnlyList<string> Tests(string core)
	{
		Machine machine = new(Stm32H7.H755);
		Image image = Drivers(core);
		machine.Load(core, image);
		Bus bus = machine.Core(core).Cpu.Bus;
		List<string> tests = [];
		for (uint at = image.Find("__start_driver_tests").Address; at < image.Find("__stop_driver_tests").Address; at += 8)
			tests.Add(String(bus, bus.Read32(at)));
		return tests;
	}

	//Boots the board and has a core begin a test. The M7's program brings the board up for the M4, and then only waits.
	public DriverBoard(string core, string test)
	{
		_test = $"{test} on the {core}";
		int index = ((List<string>)Tests(core)).IndexOf(test);
		if (index < 0)
			Assert.Fail($"the {core}'s driver tests have no {test}");
		Image m7 = Drivers("m7");
		Board.Load(m7, core == "m4" ? Drivers("m4") : null);
		if (core == "m4")
		{
			Core first = Machine.Core("m7");
			uint mailbox = m7.Find("driver_test_mailbox").Address;
			Boot(first, mailbox);
			first.Cpu.Bus.Write32(mailbox + Select, RunM4);
		}
		_core = Machine.Core(core);
		_mailbox = Drivers(core).Find("driver_test_mailbox").Address;
		Boot(_core, _mailbox);
		Board.Usart3.Transmitted += Sent.Add;
		_core.Cpu.Bus.Write32(_mailbox + Select, (uint)index + 1);
	}

	private void Boot(Core core, uint mailbox)
	{
		if (!Machine.RunUntil(() => core.On && core.Cpu.Bus.Read32(mailbox) == Ready, 100 * Time.Millisecond))
			Assert.Fail($"{_test}: the {core.Name} did not start: it is at {core.Where}");
	}

	private uint Read(uint offset) => _core.Cpu.Bus.Read32(_mailbox + offset);

	//Runs until the test signals a value, by DriverTest::Signal.
	public void WaitFor(uint signal, long limit = 200 * Time.Millisecond)
	{
		if (!Machine.RunUntil(() => Read(Signaled) == signal || Read(State) > Running, limit) || Read(Signaled) != signal)
			Assert.Fail($"{_test}: signal {signal} did not come: {Report()}");
	}

	//Lets the test go on from DriverTest::WaitForAnswer.
	public void Answer(uint value = 1) => _core.Cpu.Bus.Write32(_mailbox + Answered, value);

	//Runs the test to its end, and fails here if a check in it did, or if the driver broke a rule of the chip's that was not expected of it.
	public void Finish(long limit = 300 * Time.Millisecond, string breaks = null)
	{
		Machine.RunUntil(() => Read(State) > Running, limit);
		if (Read(State) != Passed)
			Assert.Fail($"{_test}: {Report()}");
		foreach (Violation violation in Machine.Violations)
			if (breaks == null || !violation.Text.Contains(breaks, StringComparison.Ordinal))
				Assert.Fail($"{_test}: {violation}");
		if (breaks != null && Machine.Violations.Count == 0)
			Assert.Fail($"{_test} broke no rule, and should have: {breaks}");
	}

	private string Report()
	{
		string printed = Printed();
		string said = printed.Length > 0 ? $"\nit printed: {printed}" : "";
		if (Read(State) == Failed)
			return $"{String(_core.Cpu.Bus, Read(File))}:{Read(Line)}: {String(_core.Cpu.Bus, Read(Expression))}{said}";
		(Device device, uint offset) = Machine.LastTouched;
		string on = device == null ? "" : $", and last touched {Machine.Chip.NameOf(device.Address + offset)}";
		return $"it is still at {_core.Where}{on}{said}";
	}

	//What the test and the drivers it uses printed.
	public string Printed()
	{
		StringBuilder text = new();
		for (uint i = 0; i < Read(TextLength); i++)
			text.Append((char)_core.Cpu.Bus.Read8(_mailbox + Text + i));
		return text.ToString();
	}

	private static string String(Bus bus, uint at)
	{
		StringBuilder text = new();
		for (; bus.Read8(at) != 0; at++)
			text.Append((char)bus.Read8(at));
		return text.ToString();
	}
}
