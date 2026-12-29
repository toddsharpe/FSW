using System.Collections.Generic;

namespace Synth;

//The STM32H7 parts of the H743's line, which share their memory map and their devices. What differs between them is whether there is a Cortex-M4 beside the M7, and with it a switching supply. The H753 is the H743 with a cipher and a hash, which Synth does not have.
public sealed class Stm32H7 : Chip
{
	public static readonly Stm32H7 H755 = new("STM32H755", dual: true, smps: true);
	public static readonly Stm32H7 H743 = new("STM32H743", dual: false, smps: false);
	public static readonly Stm32H7 H753 = new("STM32H753", dual: false, smps: false);

	public static readonly IReadOnlyList<Stm32H7> All = [H755, H743, H753];

	private const uint Ahb3 = 0xD4;
	private const uint Ahb1 = 0xD8;
	private const uint Ahb4 = 0xE0;
	private const uint Apb1 = 0xE8;
	private const uint Apb2 = 0xF0;
	private const uint Apb4 = 0xF4;

	private readonly bool _dual;
	private readonly bool _smps;

	public override IReadOnlyList<CoreSpec> Cores { get; }
	public override IReadOnlyList<MemorySpec> Memories { get; }

	private Stm32H7(string name, bool dual, bool smps) : base(name)
	{
		_dual = dual;
		_smps = smps;
		CoreSpec m7 = new("m7", CoreKind.CortexM7, 0x08000000, 3, 9);
		Cores = dual ? [m7, new CoreSpec("m4", CoreKind.CortexM4, 0x08100000, 1, 16)] : [m7];
		Memories =
		[
			new MemorySpec("ITCM", 64 << 10, [0x00000000], "m7"),
			new MemorySpec("DTCM", 128 << 10, [0x20000000], "m7"),
			new MemorySpec("flash", 2 << 20, [0x08000000], Flash: true),
			new MemorySpec("AXI SRAM", 512 << 10, [0x24000000]),
			new MemorySpec("SRAM1", 128 << 10, [0x30000000, 0x10000000]),
			new MemorySpec("SRAM2", 128 << 10, [0x30020000, 0x10020000]),
			new MemorySpec("SRAM3", 32 << 10, [0x30040000, 0x10040000]),
			new MemorySpec("SRAM4", 64 << 10, [0x38000000]),
			new MemorySpec("backup SRAM", 4 << 10, [0x38800000])
		];
	}

	public override IEnumerable<Device> Devices(Machine machine)
	{
		Rcc rcc = new(machine, 0x58024400, _dual);
		yield return rcc;
		yield return new Pwr(machine, 0x58024800, _smps);
		yield return new Flash(machine, 0x52002000);
		yield return Gate(rcc, new SysCfg(machine, 0x58000400), Apb4, 1);
		yield return new Registers(machine, "DBGMCU", 0x5C001000, starts: new() { [0x00] = 0x20036450 }, fixes: [0x00]);
		yield return Gate(rcc, new Registers(machine, "FMC", 0x52004000), Ahb3, 12);
		//The bootloader's memory, for what ST wrote in it: the ID, the temperature sensor's and the reference's readings at 3.3 V, and the flash size.
		yield return new Registers(machine, "UID", 0x1FF1E800, starts: new() { [0x00] = 0x00430041, [0x04] = 0x34385107, [0x08] = 0x37323135, [0x20] = 12313, [0x40] = 15490, [0x60] = 24149, [0x80] = 2048 }, fixes: [0x00, 0x04, 0x08, 0x20, 0x40, 0x60, 0x80]);
		yield return new Watchdog(machine, "IWDG1", 0x58004800);
		if (_dual)
			yield return new Watchdog(machine, "IWDG2", 0x58004C00);

		for (int i = 0; i < 11; i++)
			yield return Gate(rcc, new Gpio(machine, $"GPIO{(char)('A' + i)}", 0x58020000 + (uint)i * 0x400, (char)('A' + i)), Ahb4, i);

		//The triggers are RM0399's table 361.
		yield return Gate(rcc, new Timer(machine, "TIM2", 0x40000000, new TimerWiring(["TIM1", "TIM8", "TIM3", "TIM4"], true, false)), Apb1, 0);
		yield return Gate(rcc, new Timer(machine, "TIM3", 0x40000400, new TimerWiring(["TIM1", "TIM2", "TIM15", "TIM4"], false, false)), Apb1, 1);
		yield return Gate(rcc, new Timer(machine, "TIM4", 0x40000800, new TimerWiring(["TIM1", "TIM2", "TIM3", "TIM8"], false, false)), Apb1, 2);
		yield return Gate(rcc, new Timer(machine, "TIM5", 0x40000C00, new TimerWiring(["TIM1", "TIM8", "TIM3", "TIM4"], true, false)), Apb1, 3);

		yield return Gate(rcc, new Timer(machine, "TIM1", 0x40010000, new TimerWiring(["TIM15", "TIM2", "TIM3", "TIM4"], false, true, true)), Apb2, 0);
		yield return Gate(rcc, new Timer(machine, "TIM8", 0x40010400, new TimerWiring(["TIM1", "TIM2", "TIM4", "TIM5"], false, true, true)), Apb2, 1);

		DmaMux mux = new(machine, "DMAMUX1", 0x40020800, 16);
		yield return Gate(rcc, mux, Ahb1, 0, 1);
		for (int i = 0; i < 2; i++)
		{
			Dma dma = new(machine, $"DMA{i + 1}", 0x40020000 + (uint)i * 0x400, mux, i * 8);
			mux.Connect(dma);
			yield return Gate(rcc, dma, Ahb1, i);
		}

		//Each USART, by its address, its enable, and the first of its two DMA requests, to receive and then to send.
		foreach ((string name, uint address, uint enable, int bit, int request) in ((string, uint, uint, int, int)[])
		[
			("USART1", 0x40011000, Apb2, 4, 41), ("USART2", 0x40004400, Apb1, 17, 43), ("USART3", 0x40004800, Apb1, 18, 45), ("UART4", 0x40004C00, Apb1, 19, 63),
			("UART5", 0x40005000, Apb1, 20, 65), ("USART6", 0x40011400, Apb2, 5, 71), ("UART7", 0x40007800, Apb1, 30, 79), ("UART8", 0x40007C00, Apb1, 31, 81)
		])
		{
			Usart usart = new(machine, name, address, enable == Apb2, mux, request);
			mux.Connect(request, usart);
			mux.Connect(request + 1, usart);
			yield return Gate(rcc, usart, enable, bit);
		}

		foreach ((string name, uint address, uint enable, int bit, SpiWiring wiring) in ((string, uint, uint, int, SpiWiring)[])
		[
			("SPI1", 0x40013000, Apb2, 12, new SpiWiring(SpiClocks.Spi123, 16, 37)), ("SPI2", 0x40003800, Apb1, 14, new SpiWiring(SpiClocks.Spi123, 16, 39)), ("SPI3", 0x40003C00, Apb1, 15, new SpiWiring(SpiClocks.Spi123, 16, 61)),
			("SPI4", 0x40013400, Apb2, 13, new SpiWiring(SpiClocks.Spi45, 8, 83)), ("SPI5", 0x40015000, Apb2, 20, new SpiWiring(SpiClocks.Spi45, 8, 85)), ("SPI6", 0x58001400, Apb4, 5, new SpiWiring(SpiClocks.Spi6, 8, 0))
		])
		{
			//SPI6 is in D3, and has its DMA there, which Synth does not have.
			Spi spi = new(machine, name, address, wiring, wiring.Request != 0 ? mux : null);
			if (wiring.Request != 0)
			{
				mux.Connect(wiring.Request, spi);
				mux.Connect(wiring.Request + 1, spi);
			}
			yield return Gate(rcc, spi, enable, bit);
		}

		yield return Gate(rcc, new I2c(machine, "I2C1", 0x40005400, false), Apb1, 21);
		yield return Gate(rcc, new I2c(machine, "I2C2", 0x40005800, false), Apb1, 22);
		yield return Gate(rcc, new I2c(machine, "I2C3", 0x40005C00, false), Apb1, 23);
		yield return Gate(rcc, new I2c(machine, "I2C4", 0x58001C00, true), Apb4, 7);

		yield return Gate(rcc, new Adc(machine, "ADC12", 0x40022000, 2, false), Ahb1, 5);
		yield return Gate(rcc, new Adc(machine, "ADC3", 0x58026000, 1, true), Ahb4, 24);
		yield return Gate(rcc, new Quadspi(machine, 0x52005000), Ahb3, 14);

		yield return Gate(rcc, new Hsem(machine, 0x58026400), Ahb4, 25);
		yield return Gate(rcc, new Ethernet(machine, 0x40028000), Ahb1, 15);
	}

	private static Device Gate(Rcc rcc, Device device, uint register, params int[] bits)
	{
		rcc.Gated(device, register, bits);
		return device;
	}

	//The M7 boots, and the M4 waits for it to set BOOT_C2, as the option bytes of FSW's boards have it.
	public override void Power(Machine machine) => machine.Start(machine.Cores[0]);

	public override void Release(Machine machine)
	{
		if (_dual)
			machine.Start(machine.Cores[1], machine.Device<SysCfg>("SYSCFG").M4Boot);
	}

	//The flags of RCC_RSR, by what the reset came from.
	public override void Resets(Machine machine, string cause) => machine.Device<Rcc>("RCC").Caused(cause switch
	{
		"IWDG1" => 1u << 26,
		"IWDG2" => 1u << 27,
		"the m7's software" => 1u << 24,
		_ => 1u << 25
	});

	public override void WriteFlash(Machine machine, Memory memory, uint offset, uint value, uint size) => machine.Device<Flash>("Flash").Program(offset, value, size);

	public override void Broken(Machine machine, Memory memory, uint offset) => machine.Device<Flash>("Flash").Broken(offset);
}
