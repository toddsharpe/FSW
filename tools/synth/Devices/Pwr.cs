namespace Synth;

//The power controller: the core's supply, which has to be chosen once before anything else, and its voltage, each ready a little after it is asked for.
public sealed class Pwr(Machine machine, uint address, bool smps) : Registers(machine, "PWR", address, starts: new()
{
	[0x00] = 0xF000C000,
	[0x04] = 0x00004000,
	[Cr3] = 0x46,
	[D3cr] = 0x00004000
})
{
	private const uint Csr1 = 0x04;
	private const uint Cr3 = 0x0C;
	private const uint D3cr = 0x18;

	//How long a new supply or voltage takes to settle.
	private const long Settle = 10 * Time.Microsecond;

	private bool _chosen;
	private long _supplied = long.MaxValue;
	private long _scaled;

	//The voltage scale, 1 the highest, and 0 when overdriven.
	public int Scale
	{
		get
		{
			uint vos = Values[D3cr / 4] >> 14 & 3;
			return vos switch
			{
				3 => Overdriven ? 0 : 1,
				2 => 2,
				_ => 3
			};
		}
	}

	public bool Overdriven { get; set; }

	//Whether the core is supplied by the switching supply alone.
	public bool Switching => smps && (Values[Cr3 / 4] & 7) == 4;

	public override void Reset()
	{
		base.Reset();
		_chosen = false;
		_supplied = long.MaxValue;
		_scaled = 0;
		Overdriven = false;
	}

	public override uint Read(uint offset) => offset switch
	{
		Csr1 => (Values[D3cr / 4] & 0xC000) | (Machine.Now >= _supplied && Machine.Now >= _scaled ? 1u << 13 : 0),
		D3cr => Values[D3cr / 4] & ~(1u << 13) | (Machine.Now >= _scaled ? 1u << 13 : 0),
		_ => base.Read(offset)
	};

	public override void Write(uint offset, uint value)
	{
		switch (offset)
		{
			case Csr1:
				return;
			case Cr3:
				if (_chosen)
				{
					if (((value ^ Values[Cr3 / 4]) & 0xFF) != 0)
						Violate("PWR CR3 is written a second time, which the chip ignores until it loses power");
					Values[Cr3 / 4] = value & ~0xFFu | Values[Cr3 / 4] & 0xFF;
					return;
				}
				_chosen = true;
				Values[Cr3 / 4] = value;
				//Bit 2 is SDEN where there is a switching supply, and elsewhere SCUEN, which allows the one write.
				uint supply = smps ? value & 7 : value & 3;
				if (supply is 1 or 2 || smps && supply is 4 or 6)
					_supplied = Machine.Now + Settle;
				else
					Violate($"PWR CR3 chooses no supply the chip has: it is 0x{value:x}");
				return;
			case D3cr:
				if (_supplied == long.MaxValue)
					Violate("PWR D3CR changes the voltage before CR3 has chosen the supply");
				if (((value ^ Values[D3cr / 4]) & 0xC000) != 0)
					_scaled = Machine.Now + Settle;
				Values[D3cr / 4] = value & 0xC000;
				return;
			default:
				base.Write(offset, value);
				return;
		}
	}
}
