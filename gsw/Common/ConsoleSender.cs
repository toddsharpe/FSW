using System;
using System.Buffers.Binary;
using System.IO;
using System.Text;
using System.Threading;

namespace Common;

//A ground app's console, framed as a node's console block frames it (docs/Console.md): Console.Out goes to the terminal and to a buffer, and each cycle the oldest text the buffer holds, up to a frame's worth, goes as one file stream frame of the file "console".
public sealed class ConsoleSender
{
	private const string File = "console";
	private const int NameSize = 28;
	private const int Capacity = 4096;
	private const int Chunk = Frame.MaxFrame - Frame.HeaderSize;

	private readonly ushort _node;
	private readonly Action<byte[]> _send;

	//Written by whatever thread printed and taken by the cycle, so every touch of it is under the lock.
	private readonly Lock _lock = new();
	private readonly byte[] _pending = new byte[Capacity];
	private int _count;
	private ulong _written;
	private uint _dropped;

	//Only the cycle touches this: the bytes sent before, which is where the next frame's start.
	private ulong _sent;

	private Token<ulong> _writtenToken;
	private Token<uint> _droppedToken;
	private BlackboardView _view;

	//node is the sender's id in the vehicle's node_id enum, and send where each frame goes. From here on what the app prints is its console too; the terminal still gets all of it.
	public ConsoleSender(ushort node, Action<byte[]> send)
	{
		_node = node;
		_send = send;
		Console.SetOut(new Tee(Console.Out, this));
	}

	//The console block's two fields, which the app's telemetry may carry.
	public void Init(BlackboardBuilder blackboard)
	{
		_writtenToken = blackboard.Add<ulong>("console.written");
		_droppedToken = blackboard.Add<uint>("console.dropped");
		_view = blackboard.View();
	}

	//One frame of what waits, stamped with the cycle; a cycle with nothing printed sends none.
	public void Dispatch(long cycleTime)
	{
		byte[] text;
		ulong written;
		uint dropped;
		lock (_lock)
		{
			int take = Math.Min(_count, Chunk);
			text = _pending.AsSpan(0, take).ToArray();
			_pending.AsSpan(take, _count - take).CopyTo(_pending);
			_count -= take;
			written = _written;
			dropped = _dropped;
		}

		_view.Set(_writtenToken, written);
		_view.Set(_droppedToken, dropped);
		if (text.Length == 0)
			return;

		byte[] frame = new byte[Frame.HeaderSize + text.Length];
		Span<byte> header = frame;
		Frame.Magic.CopyTo(header);
		BinaryPrimitives.WriteUInt16LittleEndian(header[4..], (ushort)FrameType.FileStream);
		BinaryPrimitives.WriteUInt16LittleEndian(header[6..], _node);
		BinaryPrimitives.WriteInt64LittleEndian(header[8..], cycleTime);
		BinaryPrimitives.WriteUInt32LittleEndian(header[16..], Frame.Serial);
		Encoding.ASCII.GetBytes(File).CopyTo(header[20..(20 + NameSize)]);
		BinaryPrimitives.WriteUInt64LittleEndian(header[48..], _sent);
		BinaryPrimitives.WriteUInt64LittleEndian(header[56..], written);
		text.CopyTo(frame, Frame.HeaderSize);

		_sent += (ulong)text.Length;
		_send(frame);
	}

	//What the buffer has room for, and the count of what it had none for, as the board's console drops what will not fit.
	private void Take(ReadOnlySpan<byte> bytes)
	{
		lock (_lock)
		{
			int fits = Math.Min(bytes.Length, Capacity - _count);
			bytes[..fits].CopyTo(_pending.AsSpan(_count));
			_count += fits;
			_written += (ulong)fits;
			_dropped += (uint)(bytes.Length - fits);
		}
	}

	//Every write to the terminal and, as UTF-8, to the console.
	private sealed class Tee(TextWriter terminal, ConsoleSender console) : TextWriter
	{
		public override Encoding Encoding => terminal.Encoding;

		public override void Write(char value)
		{
			terminal.Write(value);
			Span<byte> bytes = stackalloc byte[4];
			console.Take(bytes[..Encoding.UTF8.GetBytes([value], bytes)]);
		}

		public override void Write(string value)
		{
			if (string.IsNullOrEmpty(value))
				return;
			terminal.Write(value);
			console.Take(Encoding.UTF8.GetBytes(value));
		}

		public override void Write(char[] buffer, int index, int count)
		{
			terminal.Write(buffer, index, count);
			console.Take(Encoding.UTF8.GetBytes(buffer, index, count));
		}

		public override void WriteLine(string value)
		{
			Write((value ?? "") + new string(CoreNewLine));
		}

		public override void Flush() => terminal.Flush();
	}
}
