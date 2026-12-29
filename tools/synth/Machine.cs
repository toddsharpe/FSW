using System;
using System.Collections.Generic;

namespace Synth;

//A core and its place in time: how fast it runs now, and when it next has anything to do.
public sealed class Core
{
	private readonly Machine _machine;
	private long _time;
	private long _cycles;
	private Rate _rate = new(1);

	public Cpu Cpu { get; }
	public int Index { get; }
	public uint BusMaster { get; }
	public Image Image { get; private set; }

	//Where it starts: its program's own vector table, which the option bytes point to on a chip with something else first in its flash.
	public uint Vectors { get; internal set; }

	//What a register of a device's costs it on top of the instruction's cycle.
	public int DeviceCycles { get; }

	public long Frequency { get; private set; } = 1;

	//Whether it runs at all: a core without an image does not, nor one the chip holds.
	public bool On { get; internal set; }

	//When a core that waits runs again, or 0 for one that does not wait.
	public long Wake { get; internal set; }

	internal Core(Machine machine, CoreSpec spec, int index)
	{
		_machine = machine;
		Index = index;
		BusMaster = spec.BusMaster;
		Vectors = spec.Vectors;
		DeviceCycles = spec.DeviceCycles;
		Cpu = new Cpu(spec.Name, spec.Kind, new Bus(machine));
	}

	public string Name => Cpu.Name;

	public long Now => _time + _rate.Length(Cpu.Cycles - _cycles);

	internal void Load(Image image)
	{
		Image = image;
		if (image.Find("g_pfnVectors") is { } table)
			Vectors = table.Address;
	}

	//Takes the present as the point its cycles count from.
	private void Rebase(long time)
	{
		_time = time;
		_cycles = Cpu.Cycles;
	}

	internal void SetFrequency(long frequency)
	{
		Rebase(Now);
		Frequency = frequency;
		_rate = new Rate(frequency);
	}

	internal void Start(long time)
	{
		Rebase(time);
		Cpu.Reset(Vectors);
		On = true;
		Wake = 0;
	}

	internal void Skip(long time)
	{
		long slept = time - Now;
		if (slept <= 0)
			return;
		Cpu.Slept += _rate.Ticks(slept);
		Rebase(time);
	}

	internal void Run(long until)
	{
		Rebase(Now);
		Cpu.Run(CyclesAt(until));
	}

	private long CyclesAt(long time) => time <= _time ? Cpu.Cycles : _cycles + _rate.TicksToPass(time - _time);

	//Has the core stop at a time, when that is before it would have.
	internal void StopAt(long time) => Cpu.Limit = Math.Min(Cpu.Limit, CyclesAt(time));

	//Where a core is, for a message: the function its image has there, and the address.
	public string Where => Image?.Describe(Cpu.At) ?? $"0x{Cpu.At:x8}";
}

//Something the firmware did that the chip would not have it do: it carries on as the chip would, and this says what was wrong.
public sealed record Violation(long Time, string Core, string Where, string Text)
{
	public override string ToString() => $"{Core} at {Synth.Time.Format(Time)}, {Where}: {Text}";
}

//A chip that runs: its cores, its memory and its devices, and the one clock they all keep. Nothing here reads the computer's clock or a random number, so a run is the same every time.
public sealed class Machine
{
	//How long the cores run in turn before they see each other's writes.
	private const long Quantum = Time.Microsecond;

	private readonly PriorityQueue<Action, (long, long)> _events = new();
	private readonly Core[] _cores;
	private readonly HashSet<string> _seen = [];
	private long _now;
	private long _order;
	private long _until;
	private Core _running;
	private bool _stopping;
	private bool _powered;
	private bool _resetting;

	public Chip Chip { get; }
	public IReadOnlyList<Core> Cores { get; }
	public IReadOnlyDictionary<string, Memory> Memories { get; }
	public IReadOnlyDictionary<string, Device> Devices { get; }
	public List<Violation> Violations { get; } = [];

	//What the DMAs reach: the shared memory and the devices, and neither core's own memory.
	public Bus Shared { get; }

	public event Action<Violation> Violated;
	public event Action<Core, CpuFault> Faulted;

	//What the last read or write of a device's register was, for a core that seems stuck on one.
	public (Device Device, uint Offset) LastTouched => (_touched, _touchedAt);

	private Device _touched;
	private uint _touchedAt;

	private void Touch(Device device, uint offset)
	{
		if (_touched != device)
			_touched = device;
		_touchedAt = offset;
	}

	public Machine(Chip chip)
	{
		Chip = chip;
		Core[] cores = _cores = new Core[chip.Cores.Count];
		for (int i = 0; i < cores.Length; i++)
		{
			Core core = cores[i] = new Core(this, chip.Cores[i], i);
			core.Cpu.Faulted += (_, fault) => Faulted?.Invoke(core, fault);
			core.Cpu.ResetAsked += _ => Reset($"the {core.Name}'s software");
		}
		Cores = cores;
		Shared = new Bus(this);

		Dictionary<string, Memory> memories = [];
		foreach (MemorySpec spec in chip.Memories)
		{
			Memory memory = memories[spec.Name] = new Memory(spec.Name, spec.Size, spec.Flash);
			foreach (Core core in cores)
				if (spec.Core == null || spec.Core == core.Name)
					foreach (uint address in spec.Addresses)
						core.Cpu.Bus.Map(memory, address);
			if (spec.Core == null)
				foreach (uint address in spec.Addresses)
					Shared.Map(memory, address);
		}
		Memories = memories;

		Dictionary<string, Device> devices = [];
		Devices = devices;
		foreach (Device device in chip.Devices(this))
		{
			devices.Add(device.Name, device);
			foreach (Core core in cores)
				core.Cpu.Bus.Map(device);
			Shared.Map(device);
		}
		foreach (Device device in devices.Values)
			device.Reset();
	}

	public T Device<T>(string name) where T : Device => (T)Devices[name];

	public Core Core(string name)
	{
		foreach (Core core in Cores)
			if (core.Name == name)
				return core;
		throw new ArgumentException($"{Chip.Name} has no core {name}");
	}

	//The time, as whatever runs now sees it.
	public long Now => _running?.Now ?? _now;

	//The core whose access a device is answering, or null for a DMA or an event.
	public Core Running => _running;

	//Puts a program where it was linked to go, and has its core run it. The chip decides when a core other than the first begins.
	public void Load(string core, Image image)
	{
		Core to = Core(core);
		foreach (Segment segment in image.Segments)
		{
			Memory memory = to.Cpu.Bus.Find(segment.Address, out uint offset);
			if (memory == null || offset + segment.Data.Length > memory.Data.Length)
				throw new ArgumentException($"{image.Name} has {segment.Data.Length} bytes for 0x{segment.Address:x8}, where {Chip.Name}'s {core} has no memory");
			segment.Data.CopyTo(memory.Data, offset);
		}
		to.Load(image);
	}

	//Has the cores' programs interpreted, and not translated: they do the same, and slower.
	public void Interpret()
	{
		foreach (Core core in Cores)
			core.Cpu.Interpret();
	}

	//Starts a core at its reset vector, or at the one the chip gives it, once there is a program there: one loaded for it, or one another program put there.
	public void Start(Core core, uint? vectors = null)
	{
		core.Vectors = vectors ?? core.Vectors;
		if (core.Image == null && core.Cpu.Bus.Read32(core.Vectors) is 0 or uint.MaxValue)
			return;
		core.Start(Now);
		_until = Math.Min(_until, Now);
		_running?.StopAt(Now);
	}

	//Has something happen at a time, or now for one that is past. Things at the same time happen in the order they were asked for.
	public void Schedule(long time, Action action)
	{
		time = Math.Max(time, Now);
		_events.Enqueue(action, (time, _order++));
		if (time >= _until)
			return;
		_until = time;
		_running?.StopAt(time);
	}

	//Has the running core do nothing until a time, or until anything happens.
	public void Sleep(long until)
	{
		_running.Wake = until;
		_running.StopAt(0);
	}

	public void Stop() => _stopping = true;

	//Resets the chip as its watchdog or its software does: every device and both cores, and what is in memory stays. It happens once the running core's turn ends.
	public void Reset(string cause)
	{
		if (_resetting)
			return;
		_resetting = true;
		Schedule(Now, () =>
		{
			_resetting = false;
			foreach (Core core in Cores)
				core.On = false;
			foreach (Device device in Devices.Values)
				device.Reset();
			Chip.Resets(this, cause);
			Chip.Power(this);
			ChipReset?.Invoke(cause);
		});
		_running?.StopAt(0);
	}

	//The chip reset itself, and why.
	public event Action<string> ChipReset;

	//Has the running core do nothing at all until a time, as while its own flash is busy.
	internal void Stall(long until)
	{
		if (_running == null)
			return;
		_running.Skip(until);
		_running.StopAt(0);
	}

	internal void Forget(Memory memory, uint offset, uint size) => Bus.Changed(memory, offset, size);

	public void RunFor(long time) => Run(_now + time);

	//Runs until a time, or until something calls Stop.
	public void Run(long until)
	{
		_stopping = false;
		if (!_powered)
		{
			_powered = true;
			Chip.Power(this);
		}
		while (_now < until && !_stopping)
		{
			long next = _events.TryPeek(out _, out (long Time, long) first) ? Math.Min(until, first.Time) : until;
			bool busy = false;
			foreach (Core core in _cores)
			{
				if (!core.On)
					continue;
				if (core.Wake > _now)
					next = Math.Min(next, core.Wake);
				else
					busy = true;
			}
			_until = busy ? Math.Min(next, _now + Quantum) : next;

			foreach (Core core in _cores)
			{
				if (!core.On || core.Wake > _now)
					continue;
				core.Skip(core.Wake);
				core.Wake = 0;
				if (core.Now >= _until)
					continue;
				_running = core;
				try
				{
					core.Run(_until);
				}
				finally
				{
					_running = null;
				}
			}
			_now = Math.Max(_now, _until);

			while (_events.TryPeek(out Action action, out first) && first.Time <= _now)
			{
				_events.Dequeue();
				action();
				foreach (Core core in _cores)
					if (core.Wake > _now)
						core.Wake = _now;
			}
		}
	}

	//Runs until something is true, looking after each step, and says whether it came to be in time.
	public bool RunUntil(Func<bool> done, long limit)
	{
		long end = _now + limit;
		while (!done())
		{
			if (_now >= end)
				return false;
			Run(Math.Min(end, _now + 10 * Time.Microsecond));
		}
		return true;
	}

	internal uint ReadDevice(Cpu cpu, Device device, uint address, uint size)
	{
		if (device == null)
		{
			Violate($"reads 0x{address:x8}, {Chip.NameOf(address)}, which Synth does not model");
			return 0;
		}
		Spend(cpu);
		uint offset = address - device.Address & ~3u;
		if (cpu != null)
			Touch(device, offset);
		if (device.Clocked)
			return size == 4 ? device.Read(offset) : device.ReadPart(offset, (int)(address & 3), (int)size);
		Violate($"reads {Chip.NameOf(address)} while its clock is off");
		return 0;
	}

	internal void WriteDevice(Cpu cpu, Device device, uint address, uint value, uint size)
	{
		if (device == null)
		{
			Violate($"writes 0x{value:x} to 0x{address:x8}, {Chip.NameOf(address)}, which Synth does not model");
			return;
		}
		Spend(cpu);
		uint offset = address - device.Address & ~3u;
		if (cpu != null)
			Touch(device, offset);
		if (!device.Clocked)
		{
			Violate($"writes 0x{value:x} to {Chip.NameOf(address)} while its clock is off");
			return;
		}
		if (size == 4)
			device.Write(offset, value);
		else
			device.WritePart(offset, value, (int)(address & 3), (int)size);
	}

	private void Spend(Cpu cpu)
	{
		if (_running != null && _running.Cpu == cpu)
			cpu.Cycles += _running.DeviceCycles;
	}

	//Notes a violation, once for each place in the code and each text.
	public void Violate(string text)
	{
		string where = _running?.Where ?? "";
		if (!_seen.Add(where + text))
			return;
		Violation violation = new(Now, _running?.Name ?? Chip.Name, where, text);
		Violations.Add(violation);
		Violated?.Invoke(violation);
	}

	internal void Slow(Memory memory)
	{
		foreach (Core core in _cores)
			core.Cpu.Bus.Slow(memory);
		Shared.Slow(memory);
	}
}
