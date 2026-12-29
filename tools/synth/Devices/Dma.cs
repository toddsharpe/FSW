using System;
using System.Collections.Generic;

namespace Synth;

//A device that asks a DMA for transfers: whether it wants one now, by the number the DMAMUX gives its request.
public interface IRequester
{
	bool Requests(int request);
}

//The DMAMUX: which request each DMA stream answers.
public sealed class DmaMux(Machine machine, string name, uint address, int channels) : Device(machine, name, address)
{
	private readonly uint[] _requests = new uint[channels];
	private readonly Dictionary<int, IRequester> _requesters = [];
	private readonly List<Dma> _dmas = [];

	public override void Reset() => Array.Clear(_requests);

	public int Request(int channel) => (int)(_requests[channel] & 0x7F);

	public void Connect(int request, IRequester requester) => _requesters[request] = requester;

	internal void Connect(Dma dma) => _dmas.Add(dma);

	//What makes a request, or null for a device Synth does not have.
	public IRequester Requester(int request) => _requesters.GetValueOrDefault(request);

	//A device's requests may have changed: the DMAs look again.
	public void Requested()
	{
		foreach (Dma dma in _dmas)
			dma.Serve();
	}

	public override uint Read(uint offset) => offset / 4 < channels ? _requests[offset / 4] : 0;

	public override void Write(uint offset, uint value)
	{
		if (offset / 4 >= channels || (value & 0xFFFFFF80) != 0)
			throw new NotModeled($"writes 0x{value:x} to {NameOf(offset)}, for synchronized or generated requests");
		_requests[offset / 4] = value;
		Requested();
	}
}

//A DMA of eight streams, between a device and memory. It moves an item as soon as the device asks for it, in no time; what paces it is the device. It reaches the shared memory alone: a buffer in a core's own memory is a transfer error, as on the chip.
public sealed class Dma(Machine machine, string name, uint address, DmaMux mux, int first) : Device(machine, name, address)
{
	private const int Streams = 8;
	private const uint Cr = 0x00;
	private const uint Ndtr = 0x04;
	private const uint Par = 0x08;
	private const uint M0ar = 0x0C;
	private const uint M1ar = 0x10;
	private const uint Fcr = 0x14;

	private const uint TransferError = 1 << 3;
	private const uint Half = 1 << 4;
	private const uint Complete = 1 << 5;
	private const uint All = 0x3D;

	private struct Stream
	{
		public uint Cr, Ndtr, Par, M0ar, M1ar, Fcr;
		public uint Flags;
		public uint Reload;
		public uint Peripheral, Memory;
		public ulong Held;
		public int HeldBytes;
	}

	private readonly Stream[] _streams = new Stream[Streams];
	private bool _serving;

	public override void Reset()
	{
		Array.Clear(_streams);
		for (int i = 0; i < Streams; i++)
			_streams[i].Fcr = 0x21;
	}

	//The number of flag bits below a stream's in its status register.
	private static int Place(int stream) => (stream & 3) switch
	{
		0 => 0,
		1 => 6,
		2 => 16,
		_ => 22
	};

	public bool Enabled(int stream) => (_streams[stream].Cr & 1) != 0;

	//Has a stream fail, as a bus error would make it.
	public void Fail(int stream)
	{
		_streams[stream].Cr &= ~1u;
		_streams[stream].Flags |= TransferError;
	}

	public override uint Read(uint offset)
	{
		if (offset < 0x10)
		{
			uint value = 0;
			if (offset < 8)
				for (int i = 0; i < 4; i++)
					value |= _streams[offset / 4 * 4 + i].Flags << Place(i);
			return value;
		}
		int index = (int)(offset - 0x10) / 0x18;
		if (index >= Streams)
			return 0;
		ref Stream stream = ref _streams[index];
		return ((offset - 0x10) % 0x18) switch
		{
			Cr => stream.Cr,
			Ndtr => stream.Ndtr,
			Par => stream.Par,
			M0ar => stream.M0ar,
			M1ar => stream.M1ar,
			_ => stream.Fcr
		};
	}

	public override void Write(uint offset, uint value)
	{
		if (offset < 0x10)
		{
			if (offset >= 8)
				for (int i = 0; i < 4; i++)
					_streams[(offset - 8) / 4 * 4 + i].Flags &= ~(value >> Place(i) & All);
			return;
		}
		int index = (int)(offset - 0x10) / 0x18;
		if (index >= Streams)
			return;
		ref Stream stream = ref _streams[index];
		uint register = (offset - 0x10) % 0x18;
		if (register == Cr)
		{
			Control(index, ref stream, value);
			return;
		}
		if ((stream.Cr & 1) != 0)
		{
			Violate($"{NameOf(offset)} is written while the stream runs");
			if (register != M0ar && register != M1ar)
				return;
		}
		switch (register)
		{
			case Ndtr:
				stream.Ndtr = value & 0xFFFF;
				break;
			case Par:
				stream.Par = value;
				break;
			case M0ar:
				stream.M0ar = value;
				break;
			case M1ar:
				stream.M1ar = value;
				break;
			default:
				stream.Fcr = value & 0x87 | 0x20;
				break;
		}
	}

	private void Control(int index, ref Stream stream, uint value)
	{
		uint was = stream.Cr;
		//The bits a running stream may still have changed are its interrupts and EN.
		if ((was & 1) != 0 && ((was ^ value) & ~0x1Fu) != 0)
			Violate($"{Name} stream {index} is configured while it runs");
		stream.Cr = value;
		if ((was & ~value & 1) != 0)
		{
			//Turned off with items left, it finishes the one it is on and says it is done.
			stream.Flags |= Complete;
			return;
		}
		if ((value & ~was & 1) == 0)
			return;
		string stated = $"{Name} stream {index}";
		if ((value & 1 << 18) != 0 || (value & 1 << 5) != 0 || (value >> 6 & 3) == 2)
			throw new NotModeled($"{stated} has two buffers, a device that counts, or both ends in memory: CR is 0x{value:x}");
		if (stream.Flags != 0)
			Violate($"{stated} starts with flags of its last transfer still set: 0x{stream.Flags:x}");
		if (stream.Ndtr == 0)
			Violate($"{stated} starts with nothing to move");
		int request = mux.Request(first + index);
		if (request == 0)
			Violate($"{stated} starts with no request chosen for it in the DMAMUX");
		if (mux.Requester(request) is Usart && (value & 1 << 20) == 0)
			Violate($"{stated} serves a USART without TRBUFF, which the reference manual asks for: the stream can lock up");
		stream.Reload = stream.Ndtr;
		stream.Peripheral = stream.Par;
		stream.Memory = stream.M0ar;
		stream.HeldBytes = 0;
		Serve();
	}

	//Moves every item that is asked for and can be.
	internal void Serve()
	{
		if (_serving)
			return;
		_serving = true;
		try
		{
			bool moved = true;
			while (moved)
			{
				moved = false;
				for (int i = 0; i < Streams; i++)
				{
					ref Stream stream = ref _streams[i];
					if ((stream.Cr & 1) == 0 || stream.Ndtr == 0)
						continue;
					int request = mux.Request(first + i);
					if (request == 0 || mux.Requester(request)?.Requests(request) != true)
						continue;
					Move(i, ref stream);
					moved = true;
				}
			}
		}
		finally
		{
			_serving = false;
		}
	}

	private void Move(int index, ref Stream stream)
	{
		int peripheral = 1 << (int)(stream.Cr >> 11 & 3), memory = 1 << (int)(stream.Cr >> 13 & 3);
		if ((stream.Fcr & 4) == 0)
			memory = peripheral;
		bool counts = (stream.Cr & 1 << 10) != 0;
		try
		{
			if ((stream.Cr >> 6 & 3) == 1)
			{
				while (stream.HeldBytes < peripheral)
				{
					stream.Held |= (ulong)Load(stream.Memory, memory) << 8 * stream.HeldBytes;
					stream.HeldBytes += memory;
					if (counts)
						stream.Memory += (uint)memory;
				}
				Store(stream.Peripheral, (uint)stream.Held, peripheral);
				stream.Held >>= 8 * peripheral;
				stream.HeldBytes -= peripheral;
			}
			else
			{
				uint item = Load(stream.Peripheral, peripheral);
				stream.Held |= (ulong)item << 8 * stream.HeldBytes;
				stream.HeldBytes += peripheral;
				while (stream.HeldBytes >= memory)
				{
					Store(stream.Memory, (uint)stream.Held, memory);
					stream.Held >>= 8 * memory;
					stream.HeldBytes -= memory;
					if (counts)
						stream.Memory += (uint)memory;
				}
			}
		}
		catch (CpuFault fault)
		{
			Violate($"{Name} stream {index} cannot reach 0x{fault.Address:x8}: {Machine.Chip.NameOf(fault.Address)}");
			Fail(index);
			return;
		}
		stream.Ndtr--;
		if (stream.Ndtr == stream.Reload / 2)
			stream.Flags |= Half;
		if (stream.Ndtr != 0)
			return;
		stream.Flags |= Complete;
		if ((stream.Cr & 1 << 8) != 0)
		{
			stream.Ndtr = stream.Reload;
			stream.Memory = stream.M0ar;
		}
		else
			stream.Cr &= ~1u;
	}

	private uint Load(uint from, int size)
	{
		Bus bus = Machine.Shared;
		return size switch
		{
			1 => bus.Read8(from),
			2 => bus.Read16(from),
			_ => bus.Read32(from)
		};
	}

	private void Store(uint to, uint value, int size)
	{
		Bus bus = Machine.Shared;
		switch (size)
		{
			case 1:
				bus.Write8(to, (byte)value);
				break;
			case 2:
				bus.Write16(to, (ushort)value);
				break;
			default:
				bus.Write32(to, value);
				break;
		}
	}
}
