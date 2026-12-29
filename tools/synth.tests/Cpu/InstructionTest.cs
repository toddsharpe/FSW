using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;

namespace Synth.Tests;

//Every instruction against what QEMU's processor makes of it, by the cases vectors.py wrote.
[TestClass]
public class InstructionTest
{
	private const uint Code = 0x08010000;
	private const uint Ram = 0x20008000;
	private const int RamSize = 0x400;

	//As the interpreter runs them, and as x64 written for each by itself.
	[TestMethod]
	[DataRow(false)]
	[DataRow(true)]
	public void MatchesQemu(bool translated)
	{
		using Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("vectors.bin");
		using MemoryStream copy = new();
		stream.CopyTo(copy);
		byte[] all = copy.ToArray();

		Machine machine = new(Stm32H7.H755);
		Cpu cpu = machine.Core("m7").Cpu;
		if (!translated)
			cpu.Interpret();
		else if (cpu.Translator == null)
			Assert.Inconclusive("nothing is translated on this computer");
		else
			cpu.Translator.Longest = cpu.Translator.Enough = 1;
		byte[] flash = machine.Memories["flash"].Data, ram = machine.Memories["DTCM"].Data;
		Fill(flash.AsSpan(0x10040, 0x2000), 12345);
		bool faulted = false;
		cpu.Faulted += (_, _) =>
		{
			faulted = true;
			throw new OperationCanceledException();
		};

		uint Word(ref int at)
		{
			at += 4;
			return BinaryPrimitives.ReadUInt32LittleEndian(all.AsSpan(at - 4));
		}

		List<string> wrong = [];
		int cases = 0;
		for (int at = 0; at < all.Length; cases++)
		{
			int length = all[at], count = all[at + 1], changes = all[at + 3];
			bool floats = (all[at + 2] & 2) != 0;
			at += 4;
			byte[] code = all[at..(at + length)];
			at += length;

			Span<byte> place = flash.AsSpan(0x10000, 0x40);
			place.Clear();
			for (int i = 0; i < 16; i += 2)
				place[length + i + 1] = 0xBF;
			code.CopyTo(place);
			cpu.Bus.DropAll();

			uint[] want = new uint[49];
			for (int i = 0; i < 15 + (floats ? 32 : 0); i++)
				want[i < 15 ? i : i + 1] = Word(ref at);
			cpu.System.Reset(0x08000000);
			cpu.System.Write(0xE000ED88, 0x00F00000, 4);
			for (int i = 0; i < 13; i++)
				cpu.R[i] = want[i];
			cpu.R[13] = 0x20010000;
			cpu.R[14] = want[13];
			cpu.R[15] = Code;
			cpu.Apsr = want[14];
			cpu.Fpscr = 0;
			cpu.It = 0;
			cpu.Exception = 0;
			cpu.Control = 0;
			cpu.FpuOn();
			for (int i = 0; i < 32; i++)
				cpu.S[i] = want[16 + i];
			Fill(ram.AsSpan((int)(Ram - 0x20000000), RamSize), Word(ref at));
			uint memory = Word(ref at);
			for (int i = 0; i < changes; i++)
			{
				int what = all[at++];
				want[what] = Word(ref at);
			}

			faulted = false;
			try
			{
				for (int i = 0; i < count;)
				{
					bool whole = translated && cpu.It == 0 && Written(cpu);
					i += whole ? cpu.Translator.Instructions : 1;
					cpu.Run(cpu.Cycles + (whole ? cpu.Translator.Cycles : 1));
				}
			}
			catch (OperationCanceledException)
			{
			}
			string made = Difference(cpu, want, count == 1, Crc(ram.AsSpan((int)(Ram - 0x20000000), RamSize)) == memory, faulted);
			if (made != null)
				wrong.Add($"{string.Join(" ", Enumerable.Range(0, length / 2).Select(i => $"{BitConverter.ToUInt16(code, i * 2):x4}"))}: {made}");
		}
		Assert.IsTrue(cases > 1900);
		//What there is no x64 for, and what x64 leaves to the interpreter, is the rarer part.
		if (translated)
			Assert.IsTrue(cpu.Translator.Handed < cases / 3, $"the interpreter ran {cpu.Translator.Handed} of {cases}");
		Assert.AreEqual(0, wrong.Count, $"{wrong.Count} of {cases}:\n{string.Join("\n", wrong.Take(20))}");
	}

	private static unsafe bool Written(Cpu cpu) => cpu.Translator.Find(cpu.R[15]) != null;

	private static string Difference(Cpu cpu, uint[] want, bool alone, bool memory, bool faulted)
	{
		if (faulted)
			return "it faulted";
		for (int i = 0; i < 14; i++)
		{
			int register = i == 13 ? 14 : i;
			if (cpu.R[register] != want[i])
				return $"R{register} is {cpu.R[register]:x8}, not {want[i]:x8}";
		}
		if ((cpu.Apsr & 0xF80F0000) != want[14])
			return $"the flags are {cpu.Apsr:x8}, not {want[14]:x8}";
		if ((cpu.Fpscr & 0xF0000007) != want[15])
			return $"FPSCR is {cpu.Fpscr:x8}, not {want[15]:x8}";
		for (int i = 0; i < 32; i++)
			if (cpu.S[i] != want[16 + i])
				return $"S{i} is {cpu.S[i]:x8}, not {want[16 + i]:x8}";
		if (alone && cpu.R[15] != want[48])
			return $"the PC is {cpu.R[15]:x8}, not {want[48]:x8}";
		return memory ? null : "it stored something else";
	}

	private static void Fill(Span<byte> to, uint seed)
	{
		for (int i = 0; i < to.Length; i += 4)
		{
			seed = seed * 1664525 + 1013904223;
			BinaryPrimitives.WriteUInt32LittleEndian(to[i..], seed);
		}
	}

	private static uint Crc(ReadOnlySpan<byte> data)
	{
		uint crc = uint.MaxValue;
		foreach (byte value in data)
		{
			crc ^= value;
			for (int i = 0; i < 8; i++)
				crc = crc >> 1 ^ ((crc & 1) != 0 ? 0xEDB88320 : 0);
		}
		return ~crc;
	}
}
