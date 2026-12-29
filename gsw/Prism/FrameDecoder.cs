using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;
using Common;
using TypeCode = Common.TypeCode;

namespace Prism;

public sealed class FrameDecoder
{
	private const int HeaderSize = Frame.HeaderSize;
	private const int FragmentSize = Frame.FragmentSize;
	private const int MaxFragments = 4096;

	private readonly NodeTable _table;
	private readonly Dictionary<string, Schema> _schemas = [];
	private readonly Dictionary<(string Node, string Hash), Message> _messages = [];
	private readonly Dictionary<string, ConsoleText> _consoles = [];

	public FrameDecoder(NodeTable table)
	{
		_table = table;
	}

	public void Take(int service, DateTime arrival, byte[] data)
	{
		string name = service < Services.All.Count ? Services.All[service].Name : service.ToString(CultureInfo.InvariantCulture);
		if (data.AsSpan().StartsWith(Frame.Magic))
			TakeNmp(name, arrival, data);
	}

	private void TakeNmp(string service, DateTime arrival, byte[] data)
	{
		if (data.Length < HeaderSize)
			return;

		FrameType type = (FrameType)BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(4));
		ushort id = BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(6));
		//One the enum does not have shows as its number.
		string node = ((NodeIds)id).ToString();

		if (type != FrameType.FileStream && type != FrameType.Devices && type != FrameType.MultiDevices)
			return;

		_table.Heard(node);
		if (type == FrameType.FileStream)
		{
			TakeFile(node, arrival, data);
			return;
		}

		ushort index = BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(28));
		ushort count = BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(30));
		TelemetrySchema schema = Learn(node, data.AsSpan(32, 16), index, count, data.AsSpan(48, FragmentSize), out string hash);
		if (schema == null)
			return;

		ReadOnlySpan<byte> body = data.AsSpan(HeaderSize);
		if (type == FrameType.Devices)
		{
			ushort sequence = BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(20));
			byte[] payload = Assemble(node, hash, sequence, data[22], data[23], body);
			if (payload != null && payload.Length == schema.PayloadSize)
				Publish(node, service, schema, payload, arrival);
		}
		else
		{
			ushort samples = BinaryPrimitives.ReadUInt16LittleEndian(data.AsSpan(22));
			if (samples > 0 && body.Length == samples * schema.PayloadSize)
				Publish(node, service, schema, Newest(schema, body, samples), arrival);
		}
	}

	private void TakeFile(string node, DateTime arrival, byte[] data)
	{
		if (Encoding.ASCII.GetString(data, 20, 28).TrimEnd('\0') != "console")
			return;

		if (!_consoles.TryGetValue(node, out ConsoleText console))
		{
			console = new ConsoleText();
			_consoles[node] = console;
		}
		string text = console.Read(BinaryPrimitives.ReadUInt64LittleEndian(data.AsSpan(48)), data.AsSpan(HeaderSize));
		if (text.Length > 0)
			_table.AddConsole(node, text, arrival);
	}

	private TelemetrySchema Learn(string node, ReadOnlySpan<byte> hash, int index, int count, ReadOnlySpan<byte> fragment, out string key)
	{
		key = Convert.ToHexString(hash);
		if (count == 0 || count > MaxFragments || index >= count)
			return null;

		if (!_schemas.TryGetValue(key, out Schema schema))
		{
			schema = new Schema(count);
			_schemas[key] = schema;
		}
		if (schema.Solved != null || schema.Failed || schema.Fragments.Length != count)
			return schema.Solved;

		if (schema.Fragments[index] == null)
		{
			schema.Fragments[index] = fragment.ToArray();
			schema.Have++;
		}
		if (schema.Have == count)
			Solve(node, key, hash, schema);
		return schema.Solved;
	}

	private static void Solve(string node, string key, ReadOnlySpan<byte> hash, Schema schema)
	{
		byte[] stream = [.. schema.Fragments.SelectMany(f => f)];
		string text = TelemetrySchema.Inflate(stream);
		if (text == null || !TelemetrySchema.CalculateMd5(text).AsSpan().SequenceEqual(hash))
		{
			schema.Fragments = new byte[schema.Fragments.Length][];
			schema.Have = 0;
			return;
		}

		try
		{
			schema.Solved = new TelemetrySchema(text);
		}
		catch (Exception ex)
		{
			schema.Failed = true;
			Console.WriteLine($"Prism: {node}'s schema {key[..8]} does not parse: {ex.Message}");
		}
	}

	private byte[] Assemble(string node, string hash, ushort sequence, int index, int count, ReadOnlySpan<byte> part)
	{
		if (count == 0 || index >= count)
			return null;
		if (count == 1)
			return part.ToArray();

		if (!_messages.TryGetValue((node, hash), out Message message) || message.Sequence != sequence || message.Parts.Length != count)
		{
			message = new Message(sequence, count);
			_messages[(node, hash)] = message;
		}
		message.Parts[index] = part.ToArray();
		if (message.Parts.Any(p => p == null))
			return null;

		_messages.Remove((node, hash));
		return [.. message.Parts.SelectMany(p => p)];
	}

	private static byte[] Newest(TelemetrySchema schema, ReadOnlySpan<byte> body, int samples)
	{
		byte[] sample = new byte[schema.PayloadSize];
		int offset = 0;
		foreach (int width in schema.Widths)
		{
			body.Slice(samples * offset + (samples - 1) * width, width).CopyTo(sample.AsSpan(offset));
			offset += width;
		}
		return sample;
	}

	private void Publish(string node, string service, TelemetrySchema schema, ReadOnlySpan<byte> payload, DateTime seen)
	{
		foreach (TelemetrySchema.Entry entry in schema.Entries)
		{
			string hex = Hex(entry, payload);
			_table.SetDevice(node, service, entry.Name, entry.Type, entry.Composite, entry.Composite ? hex : Value(entry, payload), hex);
		}
	}

	//A packed bool has only a bit of its byte, so it is shown as the byte it would have alone.
	private static string Hex(TelemetrySchema.Entry entry, ReadOnlySpan<byte> payload)
	{
		if (entry.Bit >= 0)
			return ((payload[entry.Offset] >> entry.Bit) & 1) != 0 ? "01" : "00";
		return Convert.ToHexStringLower(payload.Slice(entry.Offset, entry.Length));
	}

	private static string Value(TelemetrySchema.Entry entry, ReadOnlySpan<byte> payload)
	{
		ReadOnlySpan<byte> at = payload[entry.Offset..];
		if (entry.Bit >= 0)
			return ((at[0] >> entry.Bit) & 1) != 0 ? "true" : "false";
		if (entry.EnumValues != null)
		{
			uint ordinal = BinaryPrimitives.ReadUInt32LittleEndian(at);
			return ordinal < entry.EnumValues.Length ? entry.EnumValues[ordinal] : ordinal.ToString(CultureInfo.InvariantCulture);
		}
		return entry.Code switch
		{
			TypeCode.bool_ => at[0] != 0 ? "true" : "false",
			TypeCode.u8 => at[0].ToString(CultureInfo.InvariantCulture),
			TypeCode.u16 => BinaryPrimitives.ReadUInt16LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.u32 => BinaryPrimitives.ReadUInt32LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.u64 => BinaryPrimitives.ReadUInt64LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.i8 => ((sbyte)at[0]).ToString(CultureInfo.InvariantCulture),
			TypeCode.i16 => BinaryPrimitives.ReadInt16LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.i32 => BinaryPrimitives.ReadInt32LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.i64 => BinaryPrimitives.ReadInt64LittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.f32 => BinaryPrimitives.ReadSingleLittleEndian(at).ToString(CultureInfo.InvariantCulture),
			TypeCode.f64 => BinaryPrimitives.ReadDoubleLittleEndian(at).ToString(CultureInfo.InvariantCulture),
			_ => ""
		};
	}

	private sealed class Schema(int count)
	{
		public byte[][] Fragments { get; set; } = new byte[count][];
		public int Have { get; set; }
		public TelemetrySchema Solved { get; set; }
		public bool Failed { get; set; }
	}

	private sealed class Message(ushort sequence, int count)
	{
		public ushort Sequence { get; } = sequence;
		public byte[][] Parts { get; } = new byte[count][];
	}

	//A node's console as text, a frame at a time: a character that a frame ends inside is whole in the next.
	private sealed class ConsoleText
	{
		private readonly Decoder _utf8 = Encoding.UTF8.GetDecoder();
		private ulong _next;

		//The text of a frame whose bytes start at offset; one that does not follow the last frame starts afresh.
		public string Read(ulong offset, ReadOnlySpan<byte> bytes)
		{
			if (offset != _next)
				_utf8.Reset();
			_next = offset + (ulong)bytes.Length;
			char[] text = new char[_utf8.GetCharCount(bytes, false)];
			_utf8.GetChars(bytes, text, false);
			return new string(text);
		}
	}
}
