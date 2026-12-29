# Synth

## Overview

Synth runs the board's programs without the board: an emulator of the STM32H755, H743 and H753, in C#, in `tools/synth`. It takes the ELFs the board's Makefile links, as `pyro1` for the M7 and `pyro_co1` for the M4, and runs them instruction by instruction on models of the chip's devices. What the programs print is on this terminal, and the Ethernet is this computer's network, so the board's nodes fly with the rest of the rocket.

It is also how the board's code is tested. `tools/synth.tests` runs each driver in `src/platform/stm32h7/mcu` on both cores, and the pyro, motor and pad boards' programs, against an outside world the test acts out: bytes at the wrong baud rate, a cable pulled, the other core holding a semaphore.

```
tools/publish.sh                             # builds build/tools/synth/synth
build/tools/synth/synth build/stm32h7/nighthawk/rocket/pyro1.elf build/stm32h7/nighthawk/rocket/pyro_co1.elf
build/tools/synth/synth --boot build/stm32h7/nighthawk/rocket     # the same through the boot chain
./synth.sh                                   # the same, in short
./hootl.sh --launch fc1 fc_gnc1 motor1 motor2     # beside it, the rest of the rocket, which launches with it
./synth.sh --node motor1                     # another board beside it, in place of that motor1
./synth.sh --node pad1                       # the ship's
```

## Details

### Running

| Option | |
|---|---|
| `--boot` | run the boot chain from this folder, where make leaves it: the bootrom, the bootloader in its three slots, and the app of `--node`, or `pyro1`'s when there is none for it |
| `--tftp` | the folder to serve the bootloader images from, as 10.248.0.1; `--boot`'s when left out |
| `--chip` | `stm32h755`, `stm32h743` or `stm32h753`; the last two have an M7 alone |
| `--node` | the node the M7 is, set on the board's id pins: a name or 0 to 15, `pyro1` when left out |
| `--time` | stop after this many seconds of the chip's time |
| `--fast` | run as fast as this computer can, and not at the chip's pace |
| `--no-net` | leave the cable out |
| `--interfaces`, `--dst_if` | where to join the vehicle's groups and where to send, the loopback when left out, as the nodes and the ground software take them |
| `--gen` | ctrlgen's folder for the vehicle, or one of several, whose services say which groups those are; every nighthawk vehicle's when left out |
| `--skip_waits` | skip through the programs' waits, and not run every turn of them |
| `--interpret` | interpret the programs, and not translate them: the same, and slower |

A program starts at its own vector table, so one linked to sit behind a bootloader runs by itself. With `--boot` nothing is loaded but flash: the bootrom checks and copies the rest as on the board. To see an update, give `--tftp` a folder with newer images. Flash is not kept from one run to the next.

`tools/publish.sh` builds it ahead of time to one executable, `build/tools/synth/synth`, which starts at once and is what `./synth.sh` runs; run it again when Synth's sources change. To work on it, build it and its tests with `dotnet build tools/tools.slnx`, and run `build/dotnet/bin/synth/Debug/net11.0/synth`, which is about as fast. Each runs from any folder.

### What it is made of

- **Processor**: ARMv7E-M, with single and double precision on the M7 and single on the M4. `tools/synth.tests/Cpu/vectors.bin` holds it to QEMU's, 1,924 instructions with random operands; `vectors.py` beside it makes more.
- **Time**: an instruction is a cycle, and a device's register 9 more on the M7 and 16 on the M4, which were set so that the async UART's `WriteAsync` takes what it was measured to on the NUCLEO. The cores take turns of a microsecond. Nothing reads this computer's clock or a random number, so a run is the same every time.
- **Translation**: on Linux on x64, `Native/Translator.cs` writes this computer's instructions for the program's, a block at a time as the program comes to each, and runs those. They do what the interpreter does, cycle for cycle: a block that would run past the end of a core's turn is interpreted, and so is an instruction there is no x64 for, or one that reaches a device or faults. Code that changes is translated again. The pyro programs go at about 1.5 times the board's pace on an i7-13700, and at half of it interpreted, as they are on any other computer.
- **Waits**: every turn of a wait is run, as on the chip. A live run that this computer cannot keep up with falls behind the board's pace, and says so once. With `--skip_waits`, in `SleepUntil` and `SpinUntil` a core sleeps until its time comes, anything happens on the chip, or 50 us pass, in place of turning in the loop.
- **Devices**: RCC, PWR, flash, SYSCFG, GPIO, TIM1 to TIM5 and TIM8, USART and UART 1 to 8, DMA1 and DMA2 with DMAMUX1, Ethernet with a LAN8742 PHY, HSEM, SPI1 to SPI6, I2C1 to I2C4, ADC1 to ADC3, QUADSPI, the watchdogs and the cores' cycle counters. They have what FSW's drivers use, or would need, for those it has no driver for yet.
- **Not there**: interrupts, `wfi`, the caches, and a device's modes no driver here uses. A program that reaches one of those stops, saying what it did and where. It does not carry on wrongly.

### Rules

The chip lets a program do things its reference manual forbids, and then quietly does something else. Synth does what the chip does, and says so:

```
synth: m7 at 0.001340 s, Stm32::DmaStreamBase::init+0x1a (0x08006906): reads DMA1 S1CR while its clock is off
```

A driver's test fails when one is broken, even if its result is right. Among them are a device used with its clock off, a DMA stream configured while it runs or started with old flags, a buffer where the DMA does not reach, a UART's stream without TRBUFF, a USART's baud rate changed while it is on, flash read with too few wait states, flash programmed twice without an erase, a clock too fast for its voltage, and a semaphore freed by the core that does not hold it.

### Testing a driver

The firmware's side is a function in `src/platform/stm32h7/tests`, built into one image for each core by `make -C src/platform/stm32h7 tests`:

```cpp
DRIVER_TEST(uart, read_to_idle_ends_when_full)
{
	start();
	CHECK(uart::ReadToIdle(in, 16));
	DriverTest::Signal(1);
	finish_read();
	CHECK(uart::RxCount() == 16);
}
```

One that needs nothing from outside is run as it is, on both cores. One that does has a method in `tools/synth.tests/Devices/DriverTest.cs` that acts it out, and its name in the list there:

```csharp
DriverBoard board = new(core, "uart.read_to_idle_ends_when_full");
board.WaitFor(1);
board.Board.Usart3.Receive("0123456789abcdefghij"u8);
board.Finish();
```

Each test boots a new board. The two sides meet in a mailbox in the core's own memory, `driver_test_mailbox`, so no device under test is what reports on it. A test that does not end says where the core is and which register it last touched.

A chip on a bus is an `ISpiDevice`, an `II2cDevice` or an `IQuadDevice`, attached to its bus.

### Another chip

A chip is an entry in `Chips/Stm32H7.cs` and a list of its registers' names, which `Chips/regs.py` takes from the chip's SVD. The parts so far share their memory map and their devices; one whose devices differ is a class of its own beside it.

### What it cannot tell you

- The models are a reading of the reference manual. A driver that misreads it the same way passes here and fails on the board.
- The caches are not modeled, so memory a DMA shares with the M7's cache and nobody cleans looks right here.
- Its timing is near the board's and not the same, so a cycle that just fits here may not there.
