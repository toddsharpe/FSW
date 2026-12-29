using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;

namespace Synth.Tests;

//Translated code against the interpreter, which InstructionTest holds to QEMU: two of the same core run the same code, and are to be the same at every stop.
[TestClass]
public class TranslatorTest
{
	private const int CodeSize = 0x4000;
	private const int RamSize = 0x1000;

	private static Cpu Make(CoreKind kind, bool translated)
	{
		Cpu cpu = new Machine(Stm32H7.H755).Core(kind == CoreKind.CortexM7 ? "m7" : "m4").Cpu;
		if (!translated)
			cpu.Interpret();
		else if (cpu.Translator == null)
			Assert.Inconclusive("nothing is translated on this computer");
		return cpu;
	}

	private static string State(Cpu cpu) => $"cycles {cpu.Cycles}, at {cpu.At:x8}, IT {cpu.It:x}, PSR {cpu.Apsr:x8}, FPSCR {cpu.Fpscr:x8}, CONTROL {cpu.Control}, exception {cpu.Exception}, R {string.Join(" ", cpu.R.ToArray().Select(value => $"{value:x}"))}, S {string.Join(" ", cpu.S.ToArray().Select(value => $"{value:x}"))}";

	//Every encoding InstructionTest has.
	private static List<byte[]> Encodings()
	{
		using Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("vectors.bin");
		using MemoryStream copy = new();
		stream.CopyTo(copy);
		byte[] all = copy.ToArray();
		List<byte[]> made = [];
		for (int at = 0; at < all.Length;)
		{
			int length = all[at], changes = all[at + 3];
			bool floats = (all[at + 2] & 2) != 0;
			at += 4;
			made.Add(all[at..(at + length)]);
			at += length + 4 * (15 + (floats ? 32 : 0) + 2) + 5 * changes;
		}
		return made;
	}

	//A jump of some kind, or what comes before a few instructions that depend on the flags.
	private static byte[] Jump(Random random)
	{
		uint near = (uint)random.Next(256), condition = (uint)random.Next(14), register = (uint)random.Next(8);
		uint made = random.Next(12) switch
		{
			0 or 1 or 2 => 0xD000 | condition << 8 | near,
			3 or 4 => 0xB100 | (uint)random.Next(2) << 11 | near & 0xF8 | register,
			5 => 0xE000 | near,
			6 => 0xF800F000 | near << 16,
			7 => 0x4770,
			8 => 0x46F7,
			9 => 0xBD00 | near,
			_ => 0xBF00 | condition << 4 | (uint)random.Next(1, 16)
		};
		byte[] bytes = new byte[4];
		BinaryPrimitives.WriteUInt32LittleEndian(bytes, made);
		return made > 0xFFFF ? bytes : bytes[..2];
	}

	//Instructions in no order, over registers that are numbers, addresses and neither, stopped after a few cycles at a time: whatever they come to, faults and all.
	[TestMethod]
	[DataRow(CoreKind.CortexM7)]
	[DataRow(CoreKind.CortexM4)]
	public void DoesWhatTheInterpreterDoes(CoreKind kind)
	{
		const int programs = 24, rounds = 250;
		List<byte[]> encodings = Encodings();
		Cpu[] both = [Make(kind, false), Make(kind, true)];
		uint vectors = kind == CoreKind.CortexM7 ? 0x08000000u : 0x08100000;
		uint code = vectors + 0x10000, ram = kind == CoreKind.CortexM7 ? 0x20008000u : 0x10008000;
		long cycles = 0;
		for (int seed = 0; seed < programs; seed++)
		{
			Random random = new(seed);
			byte[] program = new byte[CodeSize];
			for (int at = 0; at < CodeSize - 8;)
			{
				byte[] next = random.Next(8) == 0 ? Jump(random) : encodings[random.Next(encodings.Count)];
				next.CopyTo(program, at);
				at += next.Length;
			}
			byte[] table = new byte[64];
			for (int i = 0; i < 16; i++)
				BinaryPrimitives.WriteUInt32LittleEndian(table.AsSpan(i * 4), code + (uint)random.Next(CodeSize / 4) * 2 | 1);
			byte[] data = new byte[RamSize];
			random.NextBytes(data);
			foreach (Cpu cpu in both)
			{
				byte[] flash = cpu.Bus.Find(vectors, out uint from).Data;
				table.CopyTo(flash, from);
				program.CopyTo(flash, from + 0x10000);
				data.CopyTo(cpu.Bus.Find(ram, out uint to).Data, to);
				cpu.Bus.DropAll();
			}
			for (int round = 0; round < rounds; round++)
			{
				uint[] registers = [.. Enumerable.Range(0, 48).Select(i => i < 13 ? Value(random, code, ram) : i < 16 ? 0 : Number(random))];
				uint start = code + (uint)random.Next(CodeSize / 4) * 2, flags = (uint)random.NextInt64(1L << 32) & 0xF80F0000;
				uint floats = random.Next(8) == 0 ? 0 : 0x00F00000u;
				int[] steps = [.. Enumerable.Range(0, 8).Select(_ => random.Next(1, 90))];
				List<string>[] states = [[], []];
				string began = "";
				for (int k = 0; k < 2; k++)
				{
					Cpu cpu = both[k];
					cpu.Reset(vectors);
					cpu.System.Write(0xE000ED88, floats, 4);
					cpu.Apsr = flags;
					cpu.At = 0;
					registers.AsSpan(0, 16).CopyTo(cpu.R);
					registers.AsSpan(16).CopyTo(cpu.S);
					cpu.R[13] = ram + 0x800;
					cpu.R[14] = code + (start & 0xFFE) | 1;
					cpu.R[15] = start;
					cpu.Cycles = 0;
					began = State(cpu);
					try
					{
						foreach (int step in steps)
						{
							cpu.Run(cpu.Cycles + step);
							states[k].Add(State(cpu));
						}
					}
					catch (NotModeled what)
					{
						states[k].Add($"{what.Message}: {State(cpu)}");
					}
				}
				cycles += both[0].Cycles;
				for (int i = 0; i < Math.Max(states[0].Count, states[1].Count); i++)
					Assert.AreEqual(states[0].ElementAtOrDefault(i), states[1].ElementAtOrDefault(i), $"program {seed}, round {round} from {start:x8}, stop {i}, after {(i == 0 ? began : states[0][i - 1])}, with {Convert.ToHexString(program, (int)(start - code), 128)}");
				Assert.IsTrue(both[0].Bus.Find(ram, out _).Data.AsSpan().SequenceEqual(both[1].Bus.Find(ram, out _).Data), $"program {seed}, round {round} from {start:x8}: memory");
			}
		}
		Assert.IsTrue(cycles > programs * rounds * 12, $"only {cycles} cycles");
	}

	//Code in memory that changes, a halfword at a time, once it has run: from address 0, in the middle of it, and across 64 KB.
	[TestMethod]
	[DataRow(0u)]
	[DataRow(0x20008000u)]
	[DataRow(0x2000FFF0u)]
	public void NoticesThatCodeChanged(uint code)
	{
		const int count = 16;
		foreach (bool translated in (bool[])[false, true])
		{
			Cpu cpu = Make(CoreKind.CortexM7, translated);
			cpu.System.Reset(0x08000000);

			uint Run()
			{
				cpu.R[0] = 0;
				cpu.R[15] = code;
				cpu.Run(cpu.Cycles + count);
				cpu.Run(cpu.Cycles + 20);
				Assert.AreEqual(code + count * 2, cpu.R[15]);
				return cpu.R[0];
			}

			//ADDS R0, #1, and a branch to itself after the last.
			for (uint i = 0; i < count; i++)
				cpu.Bus.Write16(code + i * 2, 0x3001);
			cpu.Bus.Write16(code + count * 2, 0xE7FE);
			Assert.AreEqual((uint)count, Run());
			for (uint i = 0; i < count; i++)
			{
				cpu.Bus.Write16(code + i * 2, 0x3003);
				Assert.AreEqual(count + 2 * (i + 1), Run(), $"after halfword {i}");
			}
			//And a byte of one.
			cpu.Bus.Write8(code + 6, 1);
			Assert.AreEqual(count * 3u - 2, Run());
		}
	}

	//The board's own programs, both cores and the devices with them, stopped every 20 microseconds.
	[TestMethod]
	public void RunsTheBoardsProgramsTheSame()
	{
		Nucleo[] both = [new(), new()];
		foreach (Nucleo board in both)
			board.Load(Repo.Program("nighthawk/rocket/pyro1.elf", "make -C src/platform/stm32h7"), Repo.Program("nighthawk/rocket/pyro_co1.elf", "make -C src/platform/stm32h7"));
		if (both[1].Machine.Cores[0].Cpu.Translator == null)
			Assert.Inconclusive("nothing is translated on this computer");
		both[0].Machine.Interpret();
		for (int stop = 0; stop < 20_000; stop++)
		{
			foreach (Nucleo board in both)
				board.Machine.RunFor(20 * Time.Microsecond);
			for (int core = 0; core < 2; core++)
			{
				Cpu interpreted = both[0].Machine.Cores[core].Cpu, translated = both[1].Machine.Cores[core].Cpu;
				if (interpreted.Cycles != translated.Cycles || !interpreted.R.SequenceEqual(translated.R) || !interpreted.S.SequenceEqual(translated.S) || interpreted.Apsr != translated.Apsr || interpreted.At != translated.At)
					Assert.AreEqual(State(interpreted), State(translated), $"{interpreted.Name}, at {Time.Format(both[0].Machine.Now)}");
			}
		}
		foreach ((string name, Memory memory) in both[0].Machine.Memories)
			Assert.IsTrue(memory.Data.AsSpan().SequenceEqual(both[1].Machine.Memories[name].Data), name);
		Assert.AreEqual(both[0].Console, both[1].Console);
	}

	private static uint Number(Random random) => random.Next(4) switch
	{
		0 => (uint)random.Next(-4, 40),
		1 => 1u << random.Next(32),
		2 => (uint)random.NextInt64(1L << 32),
		_ => BitConverter.SingleToUInt32Bits((float)(random.NextDouble() * 200 - 100))
	};

	private static uint Value(Random random, uint code, uint ram) => random.Next(3) switch
	{
		0 => ram + (uint)random.Next(RamSize - 0x200) / 4 * 4,
		1 => Number(random),
		_ => random.Next(4) == 0 ? code + (uint)random.Next(CodeSize / 2) * 2 | 1 : ram + 0x400 + (uint)random.Next(0x400)
	};
}
