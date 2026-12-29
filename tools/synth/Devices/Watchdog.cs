namespace Synth;

//An independent watchdog: once it is started, the chip is reset unless it is reloaded before it has counted down.
public sealed class Watchdog(Machine machine, string name, uint address) : Device(machine, name, address)
{
	private const uint Kr = 0x00;
	private const uint Pr = 0x04;
	private const uint Rlr = 0x08;
	private const uint Sr = 0x0C;
	private const uint Winr = 0x10;

	private const long Lsi = 32_000;

	//How long a new prescaler or reload takes to reach the counter, on the other clock.
	private const long Settle = 6 * 4 * Time.Second / Lsi;

	private uint _prescaler, _reload;
	private bool _unlocked, _started;
	private long _settled;
	private int _count;

	//How long it now gives between reloads.
	public long Timeout => (_reload + 1) * (4L << (int)_prescaler) * Time.Second / Lsi;

	public bool Started => _started;

	public override void Reset()
	{
		_prescaler = 0;
		_reload = 0xFFF;
		_unlocked = _started = false;
		_settled = 0;
		_count++;
	}

	public override uint Read(uint offset) => offset switch
	{
		Pr => _prescaler,
		Rlr => _reload,
		Sr => Machine.Now < _settled ? 3u : 0,
		Winr => 0xFFF,
		_ => 0
	};

	public override void Write(uint offset, uint value)
	{
		switch (offset)
		{
			case Kr:
				_unlocked = value == 0x5555;
				if (value == 0xCCCC)
					_started = true;
				if (value is 0xAAAA or 0xCCCC && _started)
					Reload();
				return;
			case Pr or Rlr:
				if (!_unlocked)
				{
					Violate($"{NameOf(offset)} is written without its key");
					return;
				}
				if (Machine.Now < _settled && offset == Pr)
					Violate($"{NameOf(offset)} is written while the last one is on its way");
				if (offset == Pr)
					_prescaler = value & 7;
				else
					_reload = value & 0xFFF;
				_settled = Machine.Now + Settle;
				if (_started)
					Reload();
				return;
			case Winr:
				throw new NotModeled($"writes {NameOf(offset)}, for a window");
		}
	}

	private void Reload()
	{
		int count = ++_count;
		Machine.Schedule(Machine.Now + Timeout, () =>
		{
			if (count == _count)
				Machine.Reset(Name);
		});
	}
}
