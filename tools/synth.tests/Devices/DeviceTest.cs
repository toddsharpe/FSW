using System;
using System.Collections.Generic;
using System.Linq;

namespace Synth.Tests;

//The devices FSW has no drivers for yet, by the register sequences a driver would use.
[TestClass]
public class DeviceTest
{
	private static Bare Board()
	{
		Bare board = new();
		board.Start(switching: true, overdrive: false, n: 200, waits: 2);
		return board;
	}

	//A chip with 128 registers on an SPI bus: the first byte is the register, and its top bit reads.
	private sealed class SpiRegisters : ISpiDevice
	{
		private int _at;
		private bool _read;

		public byte[] Values { get; } = new byte[128];
		public int Frames { get; private set; }

		public void Select() => _at = -1;

		public byte Exchange(byte sent)
		{
			if (_at < 0)
			{
				_read = (sent & 0x80) != 0;
				_at = sent & 0x7F;
				return 0;
			}
			if (_read)
				return Values[_at++];
			Values[_at++] = sent;
			return 0;
		}

		public void Deselect() => Frames++;
	}

	private const uint Spi1 = 0x40013000;
	private const uint GpioA = 0x58020000;

	private static (Bare, SpiRegisters) SpiBoard()
	{
		Bare board = Board();
		SpiRegisters device = new();
		board.Machine.Device<Spi>("SPI1").Attach(device, board.Board.Port('A'), 4);
		board.Set(Bare.Rcc + 0xE0, 1);
		board.Write(GpioA + 0x18, 1 << 4);
		board.Write(GpioA, board.Read(GpioA) & ~(3u << 8) | 1 << 8);
		board.Set(Bare.Rcc + 0xF0, 1 << 12);
		board.Write(Spi1 + 0x08, 3 << 28 | 7 << 16 | 7);
		board.Write(Spi1 + 0x0C, 1 << 26 | 1 << 22);
		return (board, device);
	}

	private static byte[] Exchange(Bare board, params byte[] sent)
	{
		List<byte> back = [];
		board.Write(GpioA + 0x18, 1 << 20);
		board.Write(Spi1 + 0x04, (uint)sent.Length);
		board.Write(Spi1, 1 << 12 | 1);
		board.Write(Spi1, 1 << 12 | 1 | 1 << 9);
		foreach (byte value in sent)
		{
			board.Until(Spi1 + 0x14, 2, 2);
			board.Machine.Shared.Write8(Spi1 + 0x20, value);
			board.Until(Spi1 + 0x14, 1, 1);
			back.Add(board.Machine.Shared.Read8(Spi1 + 0x30));
		}
		board.Until(Spi1 + 0x14, 1 << 3, 1 << 3);
		board.Write(Spi1 + 0x18, 0x18);
		board.Write(Spi1, 1 << 12);
		board.Write(GpioA + 0x18, 1 << 4);
		return [.. back];
	}

	[TestMethod]
	public void SpiWritesAndReads()
	{
		(Bare board, SpiRegisters device) = SpiBoard();
		Exchange(board, 0x10, 1, 2, 3);
		CollectionAssert.AreEqual(new byte[] { 1, 2, 3 }, device.Values[0x10..0x13]);
		CollectionAssert.AreEqual(new byte[] { 0, 1, 2, 3 }, Exchange(board, 0x90, 0, 0, 0));
		Assert.AreEqual(2, device.Frames);
		//PLL1's Q output over 16.
		Assert.AreEqual(12_500_000L, board.Machine.Device<Spi>("SPI1").Clock);
		board.Clean();
	}

	[TestMethod]
	public void SpiMovesByDma()
	{
		(Bare board, SpiRegisters device) = SpiBoard();
		const uint dma = 0x40020400, mux = 0x40020800, buffer = 0x30020000;
		for (int i = 0; i < 100; i++)
			device.Values[0x10 + i] = (byte)(i * 3);
		board.Set(Bare.Rcc + 0xD8, 2);
		board.Machine.Shared.Write8(buffer, 0x90);
		//DMA2's stream 2 receives, by request 37, and its stream 3 sends, by 38.
		board.Write(mux + 10 * 4, 37);
		board.Write(mux + 11 * 4, 38);
		foreach ((uint stream, uint register, uint memory, uint way) in ((uint, uint, uint, uint)[])[(2, 0x30, buffer + 0x200, 0), (3, 0x20, buffer, 1 << 6)])
		{
			uint at = dma + 0x10 + 0x18 * stream;
			board.Write(at + 0x04, 101);
			board.Write(at + 0x08, Spi1 + register);
			board.Write(at + 0x0C, memory);
			if (way == 0)
				board.Set(Spi1 + 0x08, 1 << 14);
			board.Write(at, 1 << 10 | way);
			board.Write(at, 1 << 10 | way | 1);
		}
		board.Set(Spi1 + 0x08, 1 << 15);
		board.Write(GpioA + 0x18, 1 << 20);
		board.Write(Spi1 + 0x04, 101);
		board.Write(Spi1, 1 << 12 | 1);
		board.Write(Spi1, 1 << 12 | 1 | 1 << 9);
		board.Until(Spi1 + 0x14, 1 << 3, 1 << 3);
		//Both streams are done, and have turned themselves off.
		Assert.AreEqual(0u, board.Read(dma + 0x40) & 1 | board.Read(dma + 0x58) & 1);
		Assert.AreEqual(1u << 21 | 1u << 27, board.Read(dma) & (1u << 21 | 1u << 27));
		for (int i = 0; i < 100; i++)
			Assert.AreEqual((byte)(i * 3), board.Machine.Shared.Read8(buffer + 0x201 + (uint)i));
		board.Clean();
	}

	private sealed class I2cRegisters : II2cDevice
	{
		private int _at;
		private bool _first;

		public byte[] Values { get; } = new byte[256];
		public byte Address => 0x68;

		public bool Start(bool read)
		{
			_first = !read;
			return true;
		}

		public bool Write(byte value)
		{
			if (_first)
				_at = value;
			else
				Values[_at++] = value;
			_first = false;
			return true;
		}

		public byte Read() => Values[_at++];

		public void Stop()
		{
		}
	}

	private const uint I2c1 = 0x40005400;

	private static Bare I2cBoard(II2cDevice device)
	{
		Bare board = Board();
		board.Machine.Device<I2c>("I2C1").Attach(device);
		board.Set(Bare.Rcc + 0xE8, 1 << 21);
		board.Write(I2c1 + 0x10, 0x00B03FDB);
		board.Write(I2c1, 1);
		return board;
	}

	[TestMethod]
	public void I2cWritesThenReadsWithoutLettingGo()
	{
		I2cRegisters device = new();
		device.Values[0x20] = 7;
		device.Values[0x21] = 8;
		Bare board = I2cBoard(device);
		//The register's number, without a stop.
		board.Write(I2c1 + 0x04, 0x68 << 1 | 1 << 16 | 1 << 13);
		board.Until(I2c1 + 0x18, 2, 2);
		board.Write(I2c1 + 0x28, 0x20);
		board.Until(I2c1 + 0x18, 1 << 6, 1 << 6);
		//Then a start again, to read two and stop.
		board.Write(I2c1 + 0x04, 0x68 << 1 | 2 << 16 | 1 << 13 | 1 << 10 | 1 << 25);
		foreach (uint wanted in (uint[])[7, 8])
		{
			board.Until(I2c1 + 0x18, 4, 4);
			Assert.AreEqual(wanted, board.Read(I2c1 + 0x24));
		}
		board.Until(I2c1 + 0x18, 1 << 5 | 1 << 15, 1 << 5);
		board.Clean();
	}

	[TestMethod]
	public void I2cHearsNobody()
	{
		Bare board = I2cBoard(new I2cRegisters());
		board.Write(I2c1 + 0x04, 0x23 << 1 | 1 << 16 | 1 << 13 | 1 << 25);
		board.Until(I2c1 + 0x18, 1 << 5, 1 << 5);
		Assert.AreEqual(1u << 4, board.Read(I2c1 + 0x18) & (1 << 4 | 1 << 15 | 2));
		board.Write(I2c1 + 0x1C, 1 << 4 | 1 << 5);
		Assert.AreEqual(1u, board.Read(I2c1 + 0x18));
		board.Clean();
	}

	[TestMethod]
	public void TimerMakesPwm()
	{
		const uint tim8 = 0x40010400;
		Bare board = Board();
		Timer timer = board.Machine.Device<Timer>("TIM8");
		board.Set(Bare.Rcc + 0xF0, 1 << 1);
		//A microsecond a count, 20 ms a period, and a new width from the next one on.
		board.Write(tim8 + 0x28, 199);
		board.Write(tim8 + 0x2C, 19_999);
		board.Write(tim8 + 0x18, 0x6868);
		board.Write(tim8 + 0x20, 0x11);
		board.Write(tim8 + 0x34, 1500);
		board.Write(tim8 + 0x14, 1);
		board.Write(tim8, 0x81);
		Assert.AreEqual((0L, 0L), timer.Pulse(0), "the outputs are off until MOE");
		board.Write(tim8 + 0x44, 1 << 15);
		Assert.AreEqual((20 * Time.Millisecond, 1500 * Time.Microsecond), timer.Pulse(0));
		board.Machine.RunFor(5 * Time.Millisecond);
		board.Write(tim8 + 0x34, 1000);
		Assert.AreEqual(1500 * Time.Microsecond, timer.Pulse(0).High);
		board.Machine.RunFor(16 * Time.Millisecond);
		Assert.AreEqual(1000 * Time.Microsecond, timer.Pulse(0).High);
		Assert.AreEqual((0L, 0L), timer.Pulse(2));
		board.Clean();
	}

	[TestMethod]
	public void WatchdogResetsTheChip()
	{
		const uint iwdg = 0x58004800;
		Bare board = Board();
		List<string> causes = [];
		board.Machine.ChipReset += causes.Add;
		board.Write(iwdg, 0xCCCC);
		board.Write(iwdg, 0x5555);
		board.Write(iwdg + 0x04, 0);
		board.Write(iwdg + 0x08, 159);
		board.Until(iwdg + 0x0C, 3, 0);
		for (int i = 0; i < 5; i++)
		{
			board.Write(iwdg, 0xAAAA);
			board.Machine.RunFor(15 * Time.Millisecond);
		}
		Assert.AreEqual(0, causes.Count);
		//160 counts of 8 kHz are 20 ms.
		board.Machine.RunFor(6 * Time.Millisecond);
		CollectionAssert.AreEqual(new[] { "IWDG1" }, causes);
		Assert.AreEqual(1u << 26, board.Read(Bare.Rcc + 0xD0) & 0xFD000000);
		Assert.AreEqual(64_000_000L, board.Machine.Device<Rcc>("RCC").System);
		board.Clean();
	}

	private const uint FlashBank2 = 0x52002100;

	private static void Program(Bare board, uint address, byte value)
	{
		board.Write(FlashBank2 + 0x0C, 3 << 4 | 1 << 1);
		for (uint i = 0; i < 32; i += 4)
			board.Write(address + i, value * 0x01010101u);
		board.Until(FlashBank2 + 0x10, 5, 0);
		board.Write(FlashBank2 + 0x0C, 3 << 4);
	}

	[TestMethod]
	public void FlashIsErasedAndProgrammed()
	{
		const uint sector = 0x08100000 + 3 * 0x20000;
		Bare board = Board();
		board.Write(FlashBank2 + 0x04, 0x45670123);
		board.Write(FlashBank2 + 0x04, 0xCDEF89AB);
		Assert.AreEqual(0u, board.Read(FlashBank2 + 0x0C) & 1);
		Program(board, sector + 64, 0x5A);
		Assert.AreEqual(0x5A5A5A5Au, board.Read(sector + 64));
		Assert.AreEqual(uint.MaxValue, board.Read(sector + 96));

		board.Write(FlashBank2 + 0x0C, 3 << 4 | 1 << 2 | 3 << 8);
		board.Write(FlashBank2 + 0x0C, 3 << 4 | 1 << 2 | 3 << 8 | 1 << 7);
		Assert.AreEqual(1u, board.Read(FlashBank2 + 0x10) & 1);
		board.Until(FlashBank2 + 0x10, 5, 0, 2 * Time.Second);
		Assert.AreEqual(uint.MaxValue, board.Read(sector + 64));
		board.Clean();
	}

	[TestMethod]
	public void ProgrammingAFlashWordTwiceBreaksIt()
	{
		const uint word = 0x08180000;
		Bare board = Board();
		board.Write(FlashBank2 + 0x04, 0x45670123);
		board.Write(FlashBank2 + 0x04, 0xCDEF89AB);
		Program(board, word, 0xF0);
		Program(board, word, 0x0F);
		StringAssert.Contains(board.Machine.Violations.Single().Text, "programmed twice");
		Assert.ThrowsException<CpuFault>(() => board.Read(word));
		Assert.AreEqual(1u << 26, board.Read(FlashBank2 + 0x10) & 1 << 26);
		Assert.AreEqual(uint.MaxValue, board.Read(word + 32));
	}

	[TestMethod]
	public void FlashWithoutItsKeyDoesNothing()
	{
		Bare board = Board();
		board.Write(0x08180000, 1);
		Assert.AreEqual(uint.MaxValue, board.Read(0x08180000));
		StringAssert.Contains(board.Machine.Violations.Single().Text, "locked");
	}

	[TestMethod]
	public void AdcConvertsItsSensorsAndPins()
	{
		const uint adc = 0x58026000;
		Bare board = Board();
		Adc converter = board.Machine.Device<Adc>("ADC3");
		converter.Volts = (_, channel) => channel == 2 ? 1.65 : 0;
		converter.Temperature = 60;
		board.Set(Bare.Rcc + 0xE0, 1 << 24);
		board.Write(Bare.Rcc + 0x58, 2 << 16);
		//The oscillator over 4, the sensors on; then the regulator, calibration, and on.
		board.Write(adc + 0x308, 2 << 18 | 7 << 22);
		board.Write(adc + 0x08, 2 << 8);
		board.Write(adc + 0x08, 2 << 8 | 1 << 28);
		board.Machine.RunFor(20 * Time.Microsecond);
		board.Write(adc + 0x08, 2 << 8 | 1 << 28 | 1 << 16);
		board.Write(adc + 0x08, 2 << 8 | 1 << 28 | 1 << 16 | 1u << 31);
		board.Until(adc + 0x08, 1u << 31, 0);
		board.Write(adc + 0x08, 2 << 8 | 1 << 28 | 1);
		board.Until(adc, 1, 1);
		board.Write(adc + 0x0C, 1u << 31);
		board.Write(adc + 0x1C, 1 << 2 | 7 << 17);
		board.Write(adc + 0x14, 6 << 6);
		board.Write(adc + 0x18, 6 << 21 | 6 << 24 | 6 << 27);
		board.Write(adc + 0x4C, 3 | 17 << 9 | 18 << 15 | 19 << 21 | 2u << 27);
		board.Write(adc + 0x08, 2 << 8 | 1 << 28 | 1 << 3);
		board.Until(adc, 1 << 6, 1 << 6);
		uint[] results = [.. Enumerable.Range(0, 4).Select(i => board.Read(adc + 0x80 + (uint)i * 4))];
		Assert.AreEqual(0.75, results[0] * 3.3 / 65535, 0.001);
		//By the readings ST puts in the chip at 30 and 110 degrees.
		double low = board.Read(0x1FF1E820), high = board.Read(0x1FF1E840);
		Assert.AreEqual(60, 30 + 80 * (results[1] - low) / (high - low), 0.1);
		Assert.AreEqual((double)board.Read(0x1FF1E860), results[2], 2);
		Assert.AreEqual(32768.0, results[3], 1);
		board.Clean();
	}

	//A serial flash that keeps what is written to it.
	private sealed class SerialFlash : IQuadDevice
	{
		private readonly Dictionary<uint, byte> _bytes = [];
		private QuadCommand _command;
		private uint _at;

		public List<QuadCommand> Commands { get; } = [];

		public void Begin(QuadCommand command)
		{
			Commands.Add(_command = command);
			_at = command.Address;
		}

		public byte Read() => _command.Instruction == 0x9F ? (byte)(0xE0 + _at++) : _bytes.GetValueOrDefault(_at++, (byte)0xFF);

		public void Write(byte value) => _bytes[_at++] = value;

		public void End()
		{
		}
	}

	[TestMethod]
	public void QuadspiReadsAndWritesAMemory()
	{
		const uint qspi = 0x52005000;
		Bare board = Board();
		SerialFlash memory = new();
		board.Machine.Device<Quadspi>("QUADSPI").Banks[0] = memory;
		board.Set(Bare.Rcc + 0xD4, 1 << 14);
		board.Write(qspi + 0x04, 23 << 16 | 1 << 8);
		board.Write(qspi, 3 << 24 | 1 << 4);
		board.Write(qspi, 3 << 24 | 1 << 4 | 1);

		//Write 50 bytes at 0x1234, the data by four lines.
		board.Write(qspi + 0x10, 49);
		board.Write(qspi + 0x14, 0x32 | 1 << 8 | 1 << 10 | 2 << 12 | 3 << 24);
		board.Write(qspi + 0x18, 0x1234);
		for (int i = 0; i < 50; i++)
		{
			board.Until(qspi + 0x08, 1 << 2, 1 << 2);
			board.Machine.Shared.Write8(qspi + 0x20, (byte)(i + 1));
		}
		board.Until(qspi + 0x08, 1 << 1 | 1 << 5, 1 << 1);
		board.Write(qspi + 0x0C, 0x1B);

		//And read them back, the address by four lines too, with a mode byte and four idle cycles.
		board.Write(qspi + 0x1C, 0xFF);
		board.Write(qspi + 0x14, 0xEB | 1 << 8 | 3 << 10 | 2 << 12 | 3 << 14 | 4 << 18 | 3 << 24 | 1 << 26);
		board.Write(qspi + 0x18, 0x1234);
		for (int i = 0; i < 50; i++)
		{
			board.Until(qspi + 0x08, 1 << 2, 1 << 2);
			Assert.AreEqual((byte)(i + 1), board.Machine.Shared.Read8(qspi + 0x20));
		}
		board.Until(qspi + 0x08, 1 << 1 | 1 << 5, 1 << 1);
		Assert.AreEqual(new QuadCommand(0xEB, 1, 0x1234, 4, 3, 0xFF, 4, 4, 4, true, 50), memory.Commands[^1]);
		Assert.AreEqual(50_000_000L, board.Machine.Device<Quadspi>("QUADSPI").Clock);
		board.Clean();
	}

	//TIM4 counts TIM3's updates, as the board's clock has them. What it read stays right when TIM3 is set again.
	[TestMethod]
	public void ATimerFollowsAnotherThatIsSetAgain()
	{
		const uint tim3 = 0x40000400, tim4 = 0x40000800, cr1 = 0x00, cr2 = 0x04, smcr = 0x08, cnt = 0x24, arr = 0x2C;
		Bare board = Board();
		board.Set(Bare.Rcc + 0xE8, 3 << 1);
		board.Write(tim3 + cr2, 2 << 4);
		board.Write(tim4 + smcr, 2 << 4 | 7);
		board.Write(tim4 + cr1, 1);
		board.Write(tim3 + cr1, 1);
		Assert.AreEqual(0u, board.Read(tim4 + cnt));

		//Its next update was a third of a millisecond away, and is a fifth of a microsecond now.
		board.Write(tim3 + cnt, 65536 - 40);
		Assert.AreEqual(0u, board.Read(tim4 + cnt));
		board.Machine.RunFor(Time.Microsecond);
		Assert.AreEqual(1u, board.Read(tim4 + cnt));

		//200 counts to an update, at 200 MHz.
		board.Write(tim3 + arr, 199);
		board.Write(tim3 + cnt, 0);
		board.Machine.RunFor(10 * Time.Microsecond + 5 * Time.Nanosecond);
		Assert.AreEqual(11u, board.Read(tim4 + cnt));

		//Held in reset, it counts nothing for the other.
		board.Set(Bare.Rcc + 0x90, 1 << 1);
		board.Machine.RunFor(10 * Time.Microsecond);
		Assert.AreEqual(11u, board.Read(tim4 + cnt));
		board.Clean();
	}
}
