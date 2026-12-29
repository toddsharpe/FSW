using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Text;

namespace Synth;

public sealed record Segment(uint Address, byte[] Data);

public sealed record Symbol(string Name, uint Address, uint Size, bool Function);

//A program as the linker left it: an ELF's segments, by the addresses they are flashed to, and its symbols.
public sealed class Image
{
	private readonly Dictionary<string, Symbol> _symbols = [];
	private readonly List<Symbol> _functions = [];

	public string Name { get; }
	public IReadOnlyList<Segment> Segments { get; }

	public Image(string path) : this(Path.GetFileNameWithoutExtension(path), File.ReadAllBytes(path))
	{
	}

	public Image(string name, byte[] elf)
	{
		Name = name;
		if (elf.Length < 52 || Word(elf, 0) != 0x464C457F || elf[4] != 1 || elf[5] != 1 || Half(elf, 18) != 40)
			throw new InvalidDataException($"{name} is not an ELF for 32-bit ARM");

		List<Segment> segments = [];
		uint headers = Word(elf, 28);
		for (int i = 0; i < Half(elf, 44); i++)
		{
			int at = (int)headers + i * Half(elf, 42);
			uint size = Word(elf, at + 16);
			if (Word(elf, at) == 1 && size > 0)
				segments.Add(new Segment(Word(elf, at + 12), elf[(int)Word(elf, at + 4)..(int)(Word(elf, at + 4) + size)]));
		}
		Segments = segments;

		uint sections = Word(elf, 32);
		for (int i = 0; i < Half(elf, 48); i++)
		{
			int at = (int)sections + i * Half(elf, 46);
			if (Word(elf, at + 4) != 2)
				continue;
			int strings = (int)Word(elf, (int)sections + (int)Word(elf, at + 24) * Half(elf, 46) + 16);
			int table = (int)Word(elf, at + 16);
			for (int entry = table; entry < table + (int)Word(elf, at + 20); entry += 16)
			{
				int kind = elf[entry + 12] & 15;
				if (Half(elf, entry + 14) == 0 || kind > 2)
					continue;
				string symbol = Text(elf, strings + (int)Word(elf, entry));
				if (symbol.Length == 0 || symbol[0] == '$')
					continue;
				Symbol made = new(symbol, kind == 2 ? Word(elf, entry + 4) & ~1u : Word(elf, entry + 4), Word(elf, entry + 8), kind == 2);
				_symbols.TryAdd(symbol, made);
				if (made.Function)
					_functions.Add(made);
			}
		}
		_functions.Sort((a, b) => a.Address.CompareTo(b.Address));
	}

	public Symbol Find(string name) => _symbols.GetValueOrDefault(name);

	//The function at an address and how far into it that is, or the address alone.
	public string Describe(uint address)
	{
		int low = 0, high = _functions.Count;
		while (low < high)
		{
			int middle = (low + high) / 2;
			if (_functions[middle].Address <= address)
				low = middle + 1;
			else
				high = middle;
		}
		if (low == 0)
			return $"0x{address:x8}";
		Symbol function = _functions[low - 1];
		uint into = address - function.Address;
		return into < Math.Max(function.Size, 2) ? $"{Demangle(function.Name)}+0x{into:x} (0x{address:x8})" : $"0x{address:x8}";
	}

	//The names in a C++ symbol, without what its parameters are: _ZN3Net11PreDispatchEx is Net::PreDispatch.
	private static string Demangle(string name)
	{
		if (!name.StartsWith("_Z"))
			return name;
		List<string> parts = [];
		int at = 2;
		if (at < name.Length && name[at] == 'N')
			at++;
		while (at < name.Length && name[at] is 'K' or 'V' or 'L')
			at++;
		while (at < name.Length)
		{
			if (name[at] == 'S' && at + 1 < name.Length && name[at + 1] == 't')
			{
				parts.Add("std");
				at += 2;
				continue;
			}
			int length = 0;
			while (at < name.Length && char.IsAsciiDigit(name[at]))
				length = length * 10 + name[at++] - '0';
			if (length == 0 || at + length > name.Length)
				break;
			parts.Add(name.Substring(at, length).StartsWith("_GLOBAL__N_") ? "(anonymous)" : name.Substring(at, length));
			at += length;
			//A template's arguments: skipped, to its end.
			if (at < name.Length && name[at] == 'I')
			{
				int depth = 0;
				do
				{
					if (char.IsAsciiDigit(name[at]))
					{
						int skip = 0;
						while (char.IsAsciiDigit(name[at]))
							skip = skip * 10 + name[at++] - '0';
						if (name[at - 1] != 'E' && at + skip <= name.Length && !(name[at] == 'E'))
							at += skip;
						continue;
					}
					if (name[at] is 'I' or 'N' or 'L' or 'X' or 'J')
						depth++;
					if (name[at] == 'E')
						depth--;
					at++;
				}
				while (depth > 0 && at < name.Length);
			}
		}
		return parts.Count == 0 ? name : string.Join("::", parts);
	}

	private static uint Word(byte[] elf, int at) => BinaryPrimitives.ReadUInt32LittleEndian(elf.AsSpan(at));

	private static ushort Half(byte[] elf, int at) => BinaryPrimitives.ReadUInt16LittleEndian(elf.AsSpan(at));

	private static string Text(byte[] elf, int at)
	{
		int end = Array.IndexOf(elf, (byte)0, at);
		return Encoding.ASCII.GetString(elf, at, end - at);
	}
}
