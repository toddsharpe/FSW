using System;
using System.IO;
using System.Text;
using Common;

namespace Synth;

//A NUCLEO-144 of the H7's around its chip, as the NUCLEO-H755ZI-Q or the H743ZI2 and H753ZI, which are wired alike: the ST-LINK's 8 MHz clock, its serial port on USART3 and its probe, which reads RTT, the LAN8742 PHY, and the LEDs and the button.
public sealed class Nucleo
{
	private readonly StringBuilder _console = new();

	public Machine Machine { get; }
	public Usart Usart3 { get; }
	public Rtt Rtt { get; }
	public Ethernet Ethernet { get; }
	public Lan8742 Phy { get; }

	//What the programs printed, to RTT or out of the serial port.
	public string Console => _console.ToString();
	public event Action<string> Printed;

	public Nucleo(Chip chip = null)
	{
		Machine = new Machine(chip ?? Stm32H7.H755);
		Machine.Device<Rcc>("RCC").Hse = 8_000_000;
		Usart3 = Machine.Device<Usart>("USART3");
		Usart3.Transmitted += data => Print(((char)data).ToString());
		Rtt = new Rtt(Machine);
		Rtt.Printed += Print;
		Ethernet = Machine.Device<Ethernet>("ETH");
		Phy = new Lan8742(Machine);
		Ethernet.Phy = Phy;
		//The button pulls its pin up while it is pressed.
		Port('C').Drive(13, false);
	}

	private void Print(string text)
	{
		_console.Append(text);
		Printed?.Invoke(text);
	}

	//The board's id, on PC8 to PC11: a wire to 3V3 for a 1, and nothing for a 0.
	public ushort Node
	{
		get;
		set
		{
			field = value;
			for (int bit = 0; bit < 4; bit++)
				Port('C').Drive(8 + bit, (value >> bit & 1) != 0 ? true : null);
		}
	}

	public Gpio Port(char port) => Machine.Device<Gpio>($"GPIO{port}");

	//LD1, LD2 and LD3.
	public bool Green => Port('B').Level(0);
	public bool Yellow => Port('E').Level(1);
	public bool Red => Port('B').Level(14);

	//Loads a program for each core, either of which may be null. Every turn of their waits is run, unless they are to be skipped.
	public void Load(Image m7, Image m4, bool skipWaits = false)
	{
		if (m7 != null)
		{
			Machine.Load("m7", m7);
			Rtt.Attach(m7);
		}
		if (m4 != null)
			Machine.Load("m4", m4);
		if (skipWaits)
			foreach (Core core in Machine.Cores)
				Waits.Skip(Machine, core);
	}

	//Puts the boot chain in the board's flash, from the folder make leaves it in: the bootrom, the bootloader in its three slots, and the app, its node's, or pyro1's when the folder has none for its node. The addresses are boot/Layout.h's.
	public void Boot(string folder)
	{
		string bootloader = Path.Combine(folder, "Bootloader_NucleoH755.img");
		string app = Path.Combine(folder, $"{(NodeIds)Node}.img");
		if (!File.Exists(app))
			app = Path.Combine(folder, $"{NodeIds.pyro1}.img");
		Load(new Image(Path.Combine(folder, "bootrom.elf")), null);
		foreach (int slot in (int[])[0x40000, 0x80000, 0xC0000])
			Flash(slot, File.ReadAllBytes(bootloader));
		Flash(0x100000, File.ReadAllBytes(app));
	}

	//Writes a file into flash as a probe does, at an offset from its start.
	public void Flash(int at, byte[] data) => data.CopyTo(Machine.Memories["flash"].Data, at);

	//Runs until the console has a text, and says whether it came to in time.
	public bool Expect(string text, long limit) => Machine.RunUntil(() => _console.ToString().Contains(text, StringComparison.Ordinal), limit);
}
