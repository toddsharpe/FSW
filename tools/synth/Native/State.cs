using System;
using System.Runtime.InteropServices;

namespace Synth;

//What a core's program sees and changes, at an address that stays put, so the code a Translator writes reaches it as the interpreter does.
[StructLayout(LayoutKind.Explicit, Size = 256)]
internal unsafe struct State
{
	[FieldOffset(0)] public fixed uint R[16];
	[FieldOffset(64)] public bool N;
	[FieldOffset(65)] public bool Z;
	[FieldOffset(66)] public bool C;
	[FieldOffset(67)] public bool V;
	[FieldOffset(68)] public bool Q;
	[FieldOffset(69)] public byte It;

	//Whether an FPU instruction may go ahead: the FPU is on, and CONTROL says it is in use.
	[FieldOffset(70)] public bool Floats;

	[FieldOffset(72)] public uint At;
	[FieldOffset(76)] public uint Fpscr;
	[FieldOffset(80)] public long Cycles;
	[FieldOffset(88)] public long Limit;

	//The bus's Reach for each 64 KB of the core's addresses.
	[FieldOffset(96)] public Reach* Reaches;

	[FieldOffset(128)] public fixed uint S[32];
}

//How the code a Translator writes reaches 64 KB of a core's addresses: an address less Base is an offset into Data, for words up to Reads and Writes. What is past them, a device among it, goes the slow way. Entries is where the translated code of each halfword starts, or null where none is.
[StructLayout(LayoutKind.Sequential)]
internal unsafe struct Reach
{
	public byte* Data;
	public nint* Entries;
	public uint Base;
	public uint Reads;
	public uint Writes;
	public uint Unused;
}

//Memory outside the garbage collector's, freed with the object that holds it.
internal sealed unsafe class Fixed(nuint size) : SafeHandle(0, true)
{
	public byte* Address { get; private set; }

	public override bool IsInvalid => Address == null;

	public static Fixed Zeroed(nuint size)
	{
		Fixed made = new(size);
		made.Address = (byte*)NativeMemory.AlignedAlloc(size, 64);
		NativeMemory.Clear(made.Address, size);
		return made;
	}

	//Memory that may be written and run, taken from the computer as it is touched; null where it gives none.
	public static Fixed Runnable(nuint size)
	{
		const int readWriteRun = 7, privateAnonymousNoReserve = 0x4022;
		nint address = Map(0, size, readWriteRun, privateAnonymousNoReserve, -1, 0);
		if (address == -1)
			return null;
		return new Fixed(size) { Address = (byte*)address, _mapped = true };
	}

	private bool _mapped;

	protected override bool ReleaseHandle()
	{
		if (_mapped)
			Unmap((nint)Address, size);
		else
			NativeMemory.AlignedFree(Address);
		Address = null;
		return true;
	}

	[DllImport("libc", EntryPoint = "mmap")]
	private static extern nint Map(nint address, nuint size, int protection, int flags, int file, nint offset);

	[DllImport("libc", EntryPoint = "munmap")]
	private static extern int Unmap(nint address, nuint size);
}
