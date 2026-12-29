using System;

namespace Synth;

//The hardware semaphores, thirty-two of them, that the cores lock against each other: by a write and a read back, or by one read of the read lock register.
public sealed class Hsem(Machine machine, uint address) : Device(machine, "HSEM", address)
{
	private const int Count = 32;
	private const uint Lock = 1u << 31;

	private readonly uint[] _semaphores = new uint[Count];

	public override void Reset() => Array.Clear(_semaphores);

	private uint Master => Machine.Running?.BusMaster ?? 0;

	//Locks or frees one as another core would, for a test: a master of 0 frees it.
	public void Hold(int semaphore, uint master) => _semaphores[semaphore] = master == 0 ? 0 : Lock | master << 8;

	public bool Held(int semaphore) => _semaphores[semaphore] != 0;

	public override uint Read(uint offset)
	{
		uint index = offset / 4;
		if (index < Count)
			return _semaphores[index];
		if (index < 2 * Count)
		{
			ref uint semaphore = ref _semaphores[index - Count];
			if (semaphore == 0)
				semaphore = Lock | Master << 8;
			return semaphore;
		}
		throw new NotModeled($"reads {NameOf(offset)}, for the semaphores' interrupts");
	}

	public override void Write(uint offset, uint value)
	{
		uint index = offset / 4;
		if (index >= Count)
			throw new NotModeled($"writes {NameOf(offset)}, for the semaphores' interrupts");
		ref uint semaphore = ref _semaphores[index];
		uint owner = value & 0xFFF;
		if (owner >> 8 != Master)
		{
			Violate($"writes semaphore {index} as core {owner >> 8}, and is core {Master}");
			return;
		}
		if ((value & Lock) != 0)
		{
			if (semaphore == 0)
				semaphore = Lock | owner;
		}
		else if (semaphore == (Lock | owner))
			semaphore = 0;
		else
			Violate(semaphore == 0 ? $"frees semaphore {index}, which is not locked" : $"frees semaphore {index}, which core {semaphore >> 8 & 15} holds");
	}
}
