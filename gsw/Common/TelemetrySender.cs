using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace Common;

//A device a ground app's telemetry carries: a blackboard entry by its name and type.
public sealed record TelemetryDevice(string Name, TypeCode Type);

//A ground app's own telemetry, framed as the runtime frames a node's (docs/Telemetry.md): a frame of devices each cycle, the payload little-endian with its bools last, a byte each, and each frame carrying the next fragment of its schema.
public sealed class TelemetrySender
{
	private readonly ushort _node;
	private readonly long _period;
	private readonly TelemetryDevice[] _devices;
	private readonly Action<byte[]> _send;
	private readonly byte[] _hash;
	private readonly byte[] _stream;
	private readonly ushort _fragments;
	private readonly int _size;

	private Token[] _tokens;
	private BlackboardView _view;

	//node is the sender's id in the vehicle's node_id enum, period its cycle, and send where each frame goes.
	public TelemetrySender(ushort node, long period, IEnumerable<TelemetryDevice> devices, Action<byte[]> send)
	{
		_node = node;
		_period = period;
		_devices = [.. devices.Where(i => i.Type != TypeCode.bool_), .. devices.Where(i => i.Type == TypeCode.bool_)];
		_send = send;

		string text = Text(_devices);
		_hash = MD5.HashData(Encoding.ASCII.GetBytes(text));
		_stream = Compress(text);
		_fragments = (ushort)(_stream.Length / Frame.FragmentSize);
		_size = Frame.HeaderSize + _devices.Sum(i => TypeCodes.GetTypeSize(i.Type));
		if (_size > Frame.MaxFrame)
			throw new ArgumentException($"a ground app's telemetry goes in one frame, at most {Frame.MaxFrame} bytes, not {_size}");
	}

	public void Init(BlackboardBuilder blackboard)
	{
		_tokens = [.. _devices.Select(i => blackboard.Get(i.Name, i.Type))];
		_view = blackboard.View();
	}

	//One frame, stamped with the cycle; its sequence number is the cycle time over the period, as a node's is, and picks the fragment it carries.
	public void Dispatch(long cycleTime)
	{
		long sequence = cycleTime / _period;
		int fragment = (int)(sequence % _fragments);
		byte[] frame = new byte[_size];
		Span<byte> header = frame;
		Frame.Magic.CopyTo(header);
		BinaryPrimitives.WriteUInt16LittleEndian(header[4..], (ushort)FrameType.Devices);
		BinaryPrimitives.WriteUInt16LittleEndian(header[6..], _node);
		BinaryPrimitives.WriteInt64LittleEndian(header[8..], cycleTime);
		BinaryPrimitives.WriteUInt32LittleEndian(header[16..], Frame.Serial);
		BinaryPrimitives.WriteUInt16LittleEndian(header[20..], (ushort)sequence);
		header[22] = 0;
		header[23] = 1;
		BinaryPrimitives.WriteUInt16LittleEndian(header[28..], (ushort)fragment);
		BinaryPrimitives.WriteUInt16LittleEndian(header[30..], _fragments);
		_hash.CopyTo(header[32..]);
		_stream.AsSpan(fragment * Frame.FragmentSize, Frame.FragmentSize).CopyTo(header[48..]);

		int offset = Frame.HeaderSize;
		foreach (Token token in _tokens)
		{
			object value = _view.Get(token);
			Span<byte> at = frame.AsSpan(offset);
			switch (token.Code)
			{
				case TypeCode.bool_: at[0] = (bool)value ? (byte)1 : (byte)0; break;
				case TypeCode.u8: at[0] = (byte)value; break;
				case TypeCode.u16: BinaryPrimitives.WriteUInt16LittleEndian(at, (ushort)value); break;
				case TypeCode.u32: BinaryPrimitives.WriteUInt32LittleEndian(at, (uint)value); break;
				case TypeCode.u64: BinaryPrimitives.WriteUInt64LittleEndian(at, (ulong)value); break;
				case TypeCode.i8: at[0] = (byte)(sbyte)value; break;
				case TypeCode.i16: BinaryPrimitives.WriteInt16LittleEndian(at, (short)value); break;
				case TypeCode.i32: BinaryPrimitives.WriteInt32LittleEndian(at, (int)value); break;
				case TypeCode.i64: BinaryPrimitives.WriteInt64LittleEndian(at, (long)value); break;
				case TypeCode.f32: BinaryPrimitives.WriteSingleLittleEndian(at, (float)value); break;
				case TypeCode.f64: BinaryPrimitives.WriteDoubleLittleEndian(at, (double)value); break;
				default: throw new NotImplementedException($"TypeCode {token.Code} not implemented");
			}
			offset += TypeCodes.GetTypeSize(token.Code);
		}

		_send(frame);
	}

	//The schema text as ctrlgen writes a telemetry's: each device as type:name, in the frame's order; primitives declare nothing.
	private static string Text(IEnumerable<TelemetryDevice> devices) =>
		string.Join(";", devices.Select(i => $"{TypeCodes.GetTypeName(i.Type)}:{i.Name}"));

	//Raw DEFLATE at its smallest, as ctrlgen compresses a schema, zero-padded to whole fragments.
	private static byte[] Compress(string text)
	{
		using MemoryStream memory = new();
		using (DeflateStream deflate = new(memory, CompressionLevel.SmallestSize, true))
			deflate.Write(Encoding.ASCII.GetBytes(text));
		int length = (int)memory.Length;
		byte[] stream = new byte[(length + Frame.FragmentSize - 1) / Frame.FragmentSize * Frame.FragmentSize];
		memory.ToArray().CopyTo(stream, 0);
		return stream;
	}
}
