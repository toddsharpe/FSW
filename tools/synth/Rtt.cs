using System;
using System.Buffers.Binary;
using System.Text;

namespace Synth;

//A debug probe on the board, reading what its programs print to SEGGER's RTT, as RttView does over the ST-LINK: it reads and writes memory behind the cores' backs, and costs them nothing.
public sealed class Rtt
{
	private const long Poll = Time.Millisecond;

	//The control block: the ID, two counts, and the first up ring, its name, buffer, size, write and read indices.
	private const int Buffer = 28;
	private const int Size = 32;
	private const int Write = 36;
	private const int Read = 40;
	private const int Length = 48;

	private readonly Machine _machine;
	private uint _address;

	public event Action<string> Printed;

	public Rtt(Machine machine) => _machine = machine;

	//Reads from now on, from where a program has its control block. One without it has nothing to read.
	public void Attach(Image image)
	{
		if (image.Find("_SEGGER_RTT") is not { } block)
			return;
		if (_address == 0)
			_machine.Schedule(_machine.Now + Poll, Turn);
		_address = block.Address;
	}

	private void Turn()
	{
		Drain();
		_machine.Schedule(_machine.Now + Poll, Turn);
	}

	private void Drain()
	{
		Span<byte> block = At(_address, Length);
		if (block.IsEmpty || !block[..16].SequenceEqual("SEGGER RTT\0\0\0\0\0\0"u8))
			return;
		uint size = Word(block, Size), write = Word(block, Write), read = Word(block, Read);
		Span<byte> ring = size <= int.MaxValue ? At(Word(block, Buffer), (int)size) : [];
		if (ring.IsEmpty || write >= size || read >= size || write == read)
			return;
		string text = write > read
			? Encoding.ASCII.GetString(ring[(int)read..(int)write])
			: Encoding.ASCII.GetString(ring[(int)read..]) + Encoding.ASCII.GetString(ring[..(int)write]);
		BinaryPrimitives.WriteUInt32LittleEndian(block[Read..], write);
		Printed?.Invoke(text);
	}

	private static uint Word(ReadOnlySpan<byte> block, int at) => BinaryPrimitives.ReadUInt32LittleEndian(block[at..]);

	private Span<byte> At(uint address, int length)
	{
		Memory memory = _machine.Cores[0].Cpu.Bus.Find(address, out uint offset);
		return memory == null || offset + (long)length > memory.Data.Length ? [] : memory.Data.AsSpan((int)offset, length);
	}
}
