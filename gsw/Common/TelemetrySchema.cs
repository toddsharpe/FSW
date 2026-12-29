using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace Common;

//The schema text a frame carries, parsed to packed slots: the text ctrlgen writes, deflated into the fragments every frame carries one of, and named by its MD5.
//  e:[Init|Idle]:State;s:[i32:a,u8:b]:Sample;t:i64:time;State:app_state;Sample:reading;u32[4]:counts
public sealed class TelemetrySchema
{
	public sealed record Slot(string Name, TypeCode Code, string[] EnumValues);

	//One node of the device tree in pre-order: a composite is a struct or array and spans its children's bytes end to end.
	public sealed record Entry(string Name, int Offset, int Length, bool Composite, TypeCode Code, string[] EnumValues, string Type = null, int Bit = -1);

	public List<Slot> Slots { get; } = [];
	public List<Entry> Entries { get; } = [];
	public List<int> Widths { get; } = [];
	public int PayloadSize { get; private set; }

	private readonly Dictionary<string, string[]> _enums = [];
	private readonly Dictionary<string, List<(string Type, string Field)>> _structs = [];
	private readonly Dictionary<string, string> _aliases = [];


	public static byte[] CalculateMd5(string text)
	{
		return MD5.HashData(Encoding.ASCII.GetBytes(text));
	}

	//Fragments back to text, or null where they were not a schema after all.
	public static string Inflate(byte[] stream)
	{
		try
		{
			using DeflateStream inflater = new(new MemoryStream(stream), CompressionMode.Decompress);
			using MemoryStream inflated = new();
			inflater.CopyTo(inflated);
			return Encoding.ASCII.GetString(inflated.ToArray());
		}
		catch (InvalidDataException)
		{
			return null;
		}
	}

	public TelemetrySchema(string text)
	{
		List<string> packed = [];
		foreach (string entry in text.Split(';'))
		{
			if (entry.Length == 0)
				continue;

			if (entry.StartsWith("e:[", StringComparison.Ordinal))
			{
				int close = entry.IndexOf("]:", StringComparison.Ordinal);
				_enums[entry[(close + 2)..]] = entry[3..close].Split('|');
			}
			else if (entry.StartsWith("s:[", StringComparison.Ordinal))
			{
				int close = entry.LastIndexOf("]:", StringComparison.Ordinal);
				List<(string, string)> fields = [];
				foreach (string field in Fields(entry[3..close]))
				{
					int colon = field.LastIndexOf(':');
					fields.Add((field[..colon], field[(colon + 1)..]));
				}
				_structs[entry[(close + 2)..]] = fields;
			}
			else if (entry.StartsWith("t:", StringComparison.Ordinal))
			{
				string[] parts = entry.Split(':', 3);
				_aliases[parts[2]] = parts[1];
			}
			else if (entry.StartsWith("b:", StringComparison.Ordinal))
			{
				packed.Add(entry[2..]);
			}
			else
			{
				int colon = entry.LastIndexOf(':');
				int start = _offset;
				Flatten(entry[(colon + 1)..], entry[..colon]);
				Widths.Add(_offset - start);
			}
		}

		for (int i = 0; i < packed.Count; i++)
			Entries.Add(new Entry(packed[i], _offset + i / 8, 1, false, TypeCode.bool_, null, "bool", i % 8));
		int packedBytes = (packed.Count + 7) / 8;
		for (int i = 0; i < packedBytes; i++)
			Widths.Add(1);

		foreach (Slot slot in Slots)
			PayloadSize += slot.EnumValues != null ? sizeof(uint) : TypeCodes.GetTypeSize(slot.Code);
		PayloadSize += packedBytes;
	}

	//A struct body splits on commas, except the ones inside a rectangular field's own brackets: `i32:id,u16[2,2]:grid`.
	private static IEnumerable<string> Fields(string body)
	{
		int start = 0, depth = 0;
		for (int i = 0; i < body.Length; i++)
		{
			if (body[i] == '[') depth++;
			else if (body[i] == ']') depth--;
			else if (body[i] == ',' && depth == 0)
			{
				yield return body[start..i];
				start = i + 1;
			}
		}
		yield return body[start..];
	}

	private int _offset;

	//A composite's entry goes in ahead of its children, at the offset the first child starts on.
	private void Composite(string path, string declared, Action children)
	{
		int at = Entries.Count;
		int start = _offset;
		children();
		Entries.Insert(at, new Entry(path, start, _offset - start, true, default, null, declared));
	}

	private void Leaf(string path, TypeCode code, string[] members, string declared)
	{
		Slots.Add(new Slot(path, code, members));
		int length = members != null ? sizeof(uint) : TypeCodes.GetTypeSize(code);
		Entries.Add(new Entry(path, _offset, length, false, code, members, declared));
		_offset += length;
	}

	private void Flatten(string path, string type)
	{
		string declared = type;
		while (_aliases.TryGetValue(type, out string based))
			type = based;

		int bracket = type.IndexOf('[');
		if (bracket >= 0)
		{
			//`T[R,C]` is its elements end to end, row-major.
			string element = type[..bracket];
			string[] extents = type[(bracket + 1)..^1].Split(',');

			List<string> indices = [""];
			foreach (string extent in extents)
			{
				List<string> wider = [];
				foreach (string prefix in indices)
				{
					for (int i = 0; i < int.Parse(extent); i++)
						wider.Add(prefix.Length > 0 ? prefix + "," + i : i.ToString());
				}
				indices = wider;
			}

			Composite(path, declared, () =>
			{
				foreach (string index in indices)
					Flatten($"{path}[{index}]", element);
			});
			return;
		}

		if (_structs.TryGetValue(type, out List<(string Type, string Field)> fields))
		{
			Composite(path, declared, () =>
			{
				foreach ((string fieldType, string field) in fields)
					Flatten($"{path}.{field}", fieldType);
			});
			return;
		}

		if (_enums.TryGetValue(type, out string[] members))
		{
			//An enum travels as its u32 ordinal.
			Leaf(path, TypeCode.u32, members, declared);
			return;
		}

		//A primitive: the schema spells `bool` where the enum member is `bool_`.
		TypeCode code = type == "bool" ? TypeCode.bool_ : Enum.Parse<TypeCode>(type);
		Leaf(path, code, null, declared);
	}
}
