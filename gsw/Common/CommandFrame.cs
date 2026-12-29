using System;
using System.Buffers.Binary;
using System.Globalization;
using System.Security.Cryptography;
using System.Text;

namespace Common;

//A command frame as ctrl_rt/Commanding.h lays it out, 40 bytes, little-endian:
//  0 magic "NMP1" | 4 type u16 (2) | 6 node id u16 | 8 timestamp i64 | 16 serial u32 | 20 sequence u16 | 22 TypeCode u8 | 23 reserved | 24 hash u64 | 32 value[8]
public static class CommandFrame
{
	public const int Size = 40;
	public const int ValueSize = 8;

	//A command's hash: the first eight bytes of the MD5 of its name, as ctrlgen gives each command its own.
	public static ulong Hash(string name)
	{
		foreach (char c in name)
			if (c > 0x7f)
				throw new ArgumentException($"'{name}' is not ASCII, as every command's name is", nameof(name));
		return BinaryPrimitives.ReadUInt64LittleEndian(MD5.HashData(Encoding.ASCII.GetBytes(name)));
	}

	//The value as its type's little-endian bytes, or null and why; numbers read the same whatever the host's culture, a float must be finite, as a node refuses any other.
	public static byte[] Value(TypeCode code, string text, out string refusal)
	{
		CultureInfo invariant = CultureInfo.InvariantCulture;
		string name = TypeCodes.GetTypeName(code);
		string a = name[0] is 'i' or 'f' ? $"an {name}" : $"a {name}";
		int size = TypeCodes.GetTypeSize(code);
		byte[] wide = new byte[ValueSize];
		refusal = $"is not {a}";

		switch (code)
		{
			case TypeCode.bool_:
				bool? flag = text.ToLowerInvariant() switch
				{
					"1" or "true" or "yes" or "on" => true,
					"0" or "false" or "no" or "off" => false,
					_ => null
				};
				if (flag == null)
					return null;
				wide[0] = flag.Value ? (byte)1 : (byte)0;
				break;

			case TypeCode.u8 or TypeCode.u16 or TypeCode.u32 or TypeCode.u64:
				bool hex = text.StartsWith("0x", StringComparison.OrdinalIgnoreCase);
				if (!ulong.TryParse(hex ? text[2..] : text, hex ? NumberStyles.AllowHexSpecifier : NumberStyles.None, invariant, out ulong unsigned))
					return null;
				if (size < 8 && unsigned >> (size * 8) != 0)
				{
					refusal = $"does not fit {a}";
					return null;
				}
				BinaryPrimitives.WriteUInt64LittleEndian(wide, unsigned);
				break;

			case TypeCode.i8 or TypeCode.i16 or TypeCode.i32 or TypeCode.i64:
				if (!long.TryParse(text, NumberStyles.AllowLeadingSign, invariant, out long signed))
					return null;
				if (size < 8 && (signed < -(1L << (size * 8 - 1)) || signed >= 1L << (size * 8 - 1)))
				{
					refusal = $"does not fit {a}";
					return null;
				}
				BinaryPrimitives.WriteInt64LittleEndian(wide, signed);
				break;

			case TypeCode.f32:
				if (!float.TryParse(text, NumberStyles.Float, invariant, out float single))
					return null;
				if (!float.IsFinite(single))
				{
					refusal = $"is not a finite {name}";
					return null;
				}
				BinaryPrimitives.WriteSingleLittleEndian(wide, single);
				break;

			case TypeCode.f64:
				if (!double.TryParse(text, NumberStyles.Float, invariant, out double @double))
					return null;
				if (!double.IsFinite(@double))
				{
					refusal = $"is not a finite {name}";
					return null;
				}
				BinaryPrimitives.WriteDoubleLittleEndian(wide, @double);
				break;

			default:
				return null;
		}

		//Only the type's own bytes: the frame zero-extends them, so a negative value is not sign-extended past its width.
		return wide[..size];
	}

	//A command for a node by its id, the value given as its type's little-endian bytes and zero-extended to eight.
	public static byte[] Encode(ushort node, ulong hash, TypeCode code, ReadOnlySpan<byte> value, long timestamp, uint serial, ushort sequence)
	{
		if (value.Length > ValueSize)
			throw new ArgumentException($"a command's value is at most {ValueSize} bytes, not {value.Length}", nameof(value));

		byte[] frame = new byte[Size];
		Frame.Magic.CopyTo(frame);
		BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(4), (ushort)FrameType.Command);
		BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(6), node);
		BinaryPrimitives.WriteInt64LittleEndian(frame.AsSpan(8), timestamp);
		BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(16), serial);
		BinaryPrimitives.WriteUInt16LittleEndian(frame.AsSpan(20), sequence);
		frame[22] = (byte)code;
		BinaryPrimitives.WriteUInt64LittleEndian(frame.AsSpan(24), hash);
		value.CopyTo(frame.AsSpan(32));
		return frame;
	}
}
