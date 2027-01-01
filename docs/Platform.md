# Platform and boards

## Overview

The generated code and the blocks are portable. Everything that touches the operating system sits behind one header, `ctrl_rt/Platform.h` of Control's release, and one folder per platform, `src/platform/<platform>`. A platform gives a clock, what happens around each cycle, two socket classes, a triple buffer and a `main`. A board gives a node's blocks access to its hardware. `linux` runs the rocket's `fc1` and `fc_gnc1`, each its own program. `stm32h7` runs a node on each core of a NUCLEO-H755ZI-Q, on the board's Ethernet: the rocket's `pyro1` on the Cortex-M7 and `pyro_co1` on the Cortex-M4 of one, and `motor1` and `motor2` each on the Cortex-M7 of another. `hootl`, hardware out of the loop, is `linux` with every node, each on a simulated board.

## Details

### What a platform provides

| Piece | Used by | For |
|---|---|---|
| `Init`, `Stopping` | `main` | readying the platform, and knowing when to stop |
| `GetNodeId` | senders, command sets and the console | the id of the node it runs |
| `GetTime`, `SleepUntil`, `SpinUntil` | the `Cycle` block | the clock, and waiting for the next cycle |
| `UdpRx` | commands and `share_rx` blocks | reading frames from a service |
| `UdpTx` | telemetry and `share_tx` blocks | sending frames to a service |
| `TripleBuffer<T>` | shares over shared memory | handing the newest frame from one writer to one reader, in one program or two |
| `main` | | starting the node and running its cycles |

The three types are aliases in `Platform`, in the platform's `PlatformTypes.h`, to its own classes. `ctrl_rt/Platform.h` includes that file from the include path and checks each against a concept, and generated code names only the aliases.

The `stm32h7` platform also has a `PreCycle` and a `PostCycle`, in its `Cycle.h`: what its `main` does before and after each of a node's cycles.

### How a node starts and runs

`src/platform/linux/Main.cpp` is the same source for every node. The build compiles it once per node with that node's generated folder on the include path, so its `#include "Program.h"` finds that node's program.

1. `Multicast::Init` reads `--interfaces` and `--dst_if`, see [Sockets](#sockets). Anything it cannot use ends the program with status 2.
2. `Platform::Init` installs handlers so Ctrl-C asks the run to stop.
3. The node and its tasks are constructed. Their state starts at zero.
4. `Init` runs on the node, then on each task. Any failure ends the program with status 1.
5. Until a stop is asked for: the node's `Dispatch`, the frame of its [console](Console.md) if it printed anything, then each task's `Dispatch`.

`main` also tells the platform which node it is, from `CONTROL_NODE_NAME`, which the Makefile defines and which is how a Linux board knows whose datagrams to send.

`src/platform/linux/Makefile` builds a vehicle: ctrlgen on its manifest, then every source into one library and a program for each of `NODES`, the nodes that run on Linux, the rocket's `fc1` and `fc_gnc1` and none of the ship's unless given, `build/linux/<namespace>/<vehicle>/<node>`. Like the `stm32h7` Makefile it takes `VEHICLE` and `NAMESPACE`, the rocket's unless given. `src/platform/hootl/Makefile` runs it for every node, with the boards of `src/platform/hootl/boards`, into `build/hootl/<namespace>/<vehicle>`. `./build.sh` runs all three, for the rocket and for the ship. `./hootl.sh` runs both vehicles' programs, each line a node prints starting with its name: every node over the loopback, or with `--board` all but `pyro1` and `pyro_co1`, which then run on the NUCLEO, from the bench's 10.248.0.1. `Platform::Init` makes standard output line-buffered, so a node's prints reach a pipe or a file as they are made.

### Who waits

`main` does not pace the loop. The `Cycle` block does: it is the first block of every node, and its `Run` waits until the next multiple of the node's period, then writes that time as `cycle.time`. Every node on a host therefore runs on the same grid. Its `Spin` param chooses a busy wait over a sleep, for a node with a core to itself; a node sets it with `spin: true` under its `cycle` key.

`Cycle` also reports `cycle.skipped`, how many periods were missed, `cycle.latency`, how late the node woke, and `cycle.duration`, how long the last cycle ran. Prism reports the same names, with `cycle.count` for the cycles they have run.

### Sockets

Each networked block owns one socket object and opens it in `Init` with the service's address and port. A share or telemetry block is the runtime's, compiled once for each frame, the commands block is the runtime's too, and each is run by several nodes, so it holds one socket for each node that runs it.

- **`UdpRx`**: `Init(endpoint, frames, size)` binds to the port, joins the group if the address is multicast, and sizes the socket to hold `frames` frames of up to `size` bytes; a frame that arrives past them is dropped. A share's receiver asks for the frames that can wait between two reads, which ctrlgen counts. On Linux the kernel holds a socket to `net.core.rmem_max`, and `Init` says so on stderr when that is less than the frames take. `Read` never blocks and returns 0 when nothing waits.
- **`UdpTx`**: `Init(endpoint)`, then `Write(frame, length)`.

Two flags say which network a program's multicast is on, each by the interface's name:

- **`--interfaces eth0,eth1`**: where it joins its groups. It hears a group from these interfaces and no other.
- **`--dst_if eth0`**: where it sends, with a TTL of 1, so a frame goes no further than that network.

Both are the loopback when left out, so a whole vehicle runs on one host with no setup and nothing leaves it. The host's routes are not asked. A node does both, and takes the two flags together or not at all: with one alone, the other would stay on the loopback, and the program would hear the network and not be heard on it. CmdCli and `tools/command.py` only send, so they take `--dst_if`; `tools/decode.py` and `tools/files.py` only listen, so they take `--interfaces`, and Prism takes `--interfaces`, to join on and to send its page's commands out of every one. Prism alone goes by the host's routes when it is left out, so it needs `--interfaces lo` to see a vehicle on the loopback. A program stops with a message when no interface has the name.

### Shared memory

`TripleBuffer<T>` holds three slots. The writer fills `Back()` and calls `Publish()`; the reader calls `Take()`, which reports whether something new arrived, and reads `Front()`. Neither ever waits for the other.

A service marked `local: true` gets one triple buffer, held in the header of the share it carries, and each end calls its `Init` with the service's name. On Linux `Init` maps a shared memory object of that name, `/dev/shm/control.<namespace>.<service>`, which holds the three slots and which slot each side has. Two programs that map it share one buffer, so a flight computer and its guidance run as two processes on two cores. The first to map it sets it up, under a file lock. The object outlives the programs; a receiver drops whatever an earlier run left in it, and `Init` sets the object up again when it was left by a buffer of another size or with one slot held by two sides, as two writers at once leave it.

### Boards

Hardware is reached from blocks, not from the runtime. Each kind of board declares its interface in a header, blocks call it, and each platform defines it:

- `nodes/motor/FinBoard.h` declares what a fin controller's board reads and drives, its two fins' positions and currents and their targets, and `nighthawk::FinBoard::Init`, `Read` and `Write`.
- The motor's `FinDrive` block calls them. Nothing else in the node knows the board.
- `src/platform/hootl/boards/nighthawk/motor/FinBoard.cpp` defines them, simulated. Each company's boards have a folder of their own under `boards/`, named for its namespace, with a folder in it for each kind of node, and a vehicle's build takes those of its own kinds and the files beside them.

What every kind of board is asked is the company's, `src/nighthawk/Board.h`: its MCU's unique ID, which `boards/nighthawk/Board.cpp` reads on each platform.

The board also says which node it is, by `Platform::GetNodeId`. On the NUCLEO each company's `src/platform/stm32h7/boards/<namespace>/Board.cpp` defines it: on the M7 the id its four id pins say, in the bootloader and the app alike, and `pyro_co1` on the M4. On Linux each program is one node, and its `main` answers with that node's id. The generated code holds no id: every sender and command set takes this one at `Init`.

What happens around a cycle is the platform's, not a board's. On the NUCLEO `main` calls `Platform::PreCycle` before the node's `Dispatch` and `Platform::PostCycle` after it. `PreCycle` runs before the `Cycle` block's wait, since that wait is the first thing `Dispatch` does, so the platform has the rest of the period between its `PreCycle` and the node's first read.

A platform has the boards of the nodes that run on it: `linux` the flight computer's, `stm32h7` the pyro board's two, the motors' and the pad's, and `hootl` every one, simulated inside the node's own program: the fin board two servos that slew at 150°/s and draw current as they move, the pyro board a 12 V supply and an igniter that burns open once its arm and fire lines are both up, the arm board nothing, since `pyro1` hears the arm line from `pyro_co1`'s share, and the pad board clamps that open and close at once. The simulated rocket does not feel the clamps: it is another vehicle's program, and flies whether or not they let go. The flight computer's board flies the rocket, to have something for its IMU and barometer to read: the motor lights when `fc1` hears that `pyro1`'s igniter fired, the fins turn it by the positions the motors report, and the parachute is the board's own. So the rocket flies the same with the pyro board's two nodes here, on Synth or on the NUCLEO. On the NUCLEO the pyro, motor and pad boards drive real pins, see below. The flight computer's board on `linux` reads and drives nothing until it has its sensors.

### The STM32H7 on a NUCLEO-H755ZI-Q

`src/platform/stm32h7` builds a node into an image for each core of an STM32H755 on a NUCLEO-H755ZI-Q, the Cortex-M7 and, when one is named, the Cortex-M4, flashed through the board's own ST-LINK:

```
./build.sh                                             # the rocket and the ship: their Linux programs, every node on simulated boards, then the NUCLEO's apps, pyro1, motor1 and motor2 in build/stm32h7/nighthawk/rocket and pad1 in build/stm32h7/nighthawk/ship
./build.sh flash                                       # gate the M4, write the boot chain and pyro1's app and reset the board
./build.sh flash M7=motor1                             # the same with motor1's app
./build.sh flash VEHICLE=src/nighthawk/ship            # the same with pad1's
make -C src/platform/stm32h7 M4= flash                 # the M7's image alone, the M4 held at reset
```

`VEHICLE` is the vehicle's folder from the repository's root, `src/nighthawk/rocket` unless given, `NAMESPACE` its namespace, `nighthawk` unless given, `M7` the node whose app is made and flashed, and `M4` the node its M4 runs, `pyro_co1` for `pyro1` and none for the rest unless given; `M4=` names none. Without `M7` it makes the app of every one of the vehicle's nodes that runs here, `pyro1`, `motor1` and `motor2` or `pad1`, and flashes the first. `./build.sh` builds both vehicles for every platform, then runs this Makefile with whatever it is given. The build runs ctrlgen on the folder's manifest first, then compiles each core's image with `arm-none-eabi-g++`, `-DCONTROL_STM32H7` and `-DCONTROL_CORE_M7` or `-DCONTROL_CORE_M4`; `CONTROL_STM32H7` is how `ctrl_rt/Platform.h` picks this platform's classes. Flashing takes STM32CubeProgrammer's `STM32_Programmer_CLI`, from the path or `/opt/STM32Cube/STM32CubeProgrammer/bin`, or as `STM32_PROGRAMMER_CLI` names it.

What the image does from reset:

1. ST's start-up for the H755 (`startup_stm32h755xx.s`, from `cmsis-device-h7`) calls `ExitRun0Mode`, which selects the board's supply before RAM is used: the Nucleo runs the core from the SMPS directly, so it clears LDOEN and keeps SDEN. A wrong supply here can leave the part unreachable until it is power cycled with BOOT0 high.
2. `SystemInit` puts the clock tree back to its reset state and clocks the D2 SRAMs.
3. `main` calls `Platform::Init`, which points VTOR at the image, sets up the MPU and turns on the caches, raises the core to voltage scale 1 and runs the M7 at 400 MHz from PLL1 on the ST-LINK's 8 MHz clock, with the buses at 200 and 100 MHz. Scale 0, and so 480 MHz, needs the LDO, and the Nucleo's SMPS cannot give it; `Rcc` refuses that pairing when it compiles.
4. The node and its tasks start and run as on Linux, forever: `Stopping` never says to stop.

The M7 boots and the M4 waits for it. `flash.sh` sets the option bytes BCM4 to 0 and BCM7 to 1 when they are not already, so the M4 is held at reset until the M7 sets `BOOT_C2` in `RCC_GCR`. An M7 image built with `M4` given does that at the end of its `Platform::Init`, once the clocks and pins are up; one built without leaves the M4 held.

The board starts through a boot chain, laid out in `boot/Layout.h`. Everything after the bootrom runs from RAM, so flash can be erased under it.

| Sectors | Address | Holds |
|---|---|---|
| 0 | 0x08000000 | the bootrom, and in its last 1 KB, 0x0801FC00, the trust log |
| 1 | 0x08020000 | reserved for a board's config, which nothing reads yet |
| 2-7 | 0x08040000, 0x08080000, 0x080C0000 | three boot slots of 256 KB, each the same bootloader |
| 8-15 | 0x08100000 | the app, the M7's and the M4's programs in one image |

1. **Bootrom**, written only over SWD. It checks the slots in turn, from slot 0, and copies the first valid bootloader to the AXI SRAM, 0x24000000. When the watchdog stopped a bootloader, it goes back a slot instead: from slot 0 to slot 2. An image is valid when its header holds an RSA-4096 signature by a key the board takes, over a SHA-256 of all that follows it.
2. **Bootloader**, the same node as the app, by the board's `GetNodeId`. It fetches `Bootloader_NucleoH755.img.md5` by TFTP from 10.248.0.1 and holds the three slots against it. When any differs it writes the next slot and resets into it, and that one does the same, until all three agree. Then it does the same for the app, the image named for its own node, `pyro1.img` for `pyro1`, and resets. Its console goes out as any node's does. It checks no signature.
3. **Bootrom** again. It checks the app, copies the M7's program to 0x24000000 and the M4's to SRAM1, and starts the M7. An app it refuses never runs, and the bootloader starts again.

With no answer from the ground in 3 s, no image there for its node, or an id that is no node's, the bootloader starts the app the board has. The app has one copy: a board that loses power while it is written stays in the bootloader until the ground sends it again.

`make` leaves the images in `build/stm32h7/<namespace>/<vehicle>`, signed with the test key. The bootrom and the bootloader are the same in every vehicle's folder, since the node ids are the company's, so one board can be any vehicle's node by its id pins. `make flash` writes the whole chain over the ST-LINK, and `make flash-app` the app alone. To update a board over the network, copy the `.img` files and their `.md5` to `/srv/tftp` and reset it.

**Keys.** `keys/test.pem` is committed, so anyone with the repository can sign with it. The prod key was made in a YubiKey's OpenPGP signature slot and cannot leave it; `keys/prod.pub.pem` is its public half. A new board takes both. `scripts/SignImage.py <img> --yubikey` signs an image again with the prod key, which takes the PIN and a touch; the YubiKey needs `sudo`. A bootloader signed with `--next-self` has the board take only its signer from then on, written in the trust log. Writing the bootrom erases the log, and the board takes both again.

The M4 runs from the first half of SRAM1, through its alias at 0x10000000, with its data, heap and stack in the other half. The M7 writes that address to `SYSCFG_UR3` before it releases the M4, so the option bytes are left as they are. It starts with the clocks, pins and timers already up: its `SystemInit` turns its FPU on and points VTOR at its image, and touches nothing else. It reads the same 64-bit clock the M7 set up, so the two cores' cycles share one time. LD2, yellow, blinks twice a second while it runs. Its prints go to a ring in the shared region, and the M7 prints them among its own, a line at a time. It has no network: its `UdpRx` and `UdpTx` say so at boot and carry nothing, so a node on the M4 takes no commands and sends no telemetry of its own; what it does reaches the ground through a local share to the M7's node.

The two cores share a region at the start of SRAM4, 0x38000000, 64 KB, an `.ipc` section both linker scripts place there and check. The M7 zeroes it before it releases the M4, and its MPU leaves it uncached. It holds the M4's console ring and the local services' triple buffers, each found by its service's name in a directory the first core to ask sets up. The directory and each buffer's trade of the middle slot are guarded by the part's hardware semaphores, HSEM 0 and 1, since the cores' exclusive loads and stores do not order each other. `src/nighthawk/rocket` uses it for its pyro board's two channels: `pyro1` on the M7 drives the fire line, PE9, and `pyro_co1` on the M4 the arm line, PE11, an interlock that arms only while `pyro1` asks and its share from `pyro1` keeps arriving. The two trade their machines' states over two `local: true` services, and `pyro1`'s telemetry carries `pyro_co1`'s state and alarms, since the M4 has no network. The M7 sets up both pins in its board's `Init`, so the M4 only ever writes the arm line's BSRR, which takes a write whole, and the cores never share a read-modify-write of a GPIO or RCC register.

- **Clock**: TIM3, TIM4 and TIM5 chained into one 64-bit count at 200 MHz, read as nanoseconds since reset.
- **Node id**: PC8 to PC11 on CN8, pins 2, 4, 6 and 8, bit 0 first. A pin wired to 3V3, pin 7 beside them, is a 1, and an open one a 0, so a board with none wired is node 0, `pyro1`. The M7 reads them once after each reset. The id names the board's frames, which commands it takes, and the app the bootloader fetches.
- **Unique ID**: the MCU's own 96 bits, which ST writes in each part. The `BoardIdentity` block reads them once, at the start, by `nighthawk::Board::ReadUid`, into `board.uid`, a `u8[12]` in `pyro1`'s, the motors' and `pad1`'s telemetry that tells one board from another. A simulated board's is all zeros.
- **Servos**: a motor's fin a is on PC6 and its fin b on PC7, CN7 pins 1 and 11, TIM8's channels 1 and 2. A pulse is 1.5 ms every 20 ms at 0°, and 1 or 2 ms at 45° either way; a fin that is not powered gets none. A servo reports nothing back, so a fin's position is what it was last told and its current 0, and the motor's tracking and current alarms cannot trip on this board but by an override.
- **Clamps**: the pad's release line is PE13, low until `pad1` is told to let go, and low again when its board restarts. Nothing comes back from the clamps, so `clamps.closed` is what they were last told.
- **Waits**: `SleepUntil` and `SpinUntil` both poll the clock, and while they wait they print what the M4 has and take in what the Ethernet received, so a frame that lands during the wait is in its socket before the node reads.
- **Console**: what is printed goes to RTT and out over the network, see [Console](Console.md). Nothing goes out of the ST-LINK's COM port.
- **RTT**: a 1 KB ring in SRAM2 that a debug probe reads while the core runs, in SEGGER's layout, `Rtt.h`. The bootrom, the bootloader and the app keep it at one address, 0x30020820, and each goes on after the last, so a probe reads a boot as one log. Any reset but a program's own or the watchdog's starts it empty. A print it has no room for is dropped whole, so with no probe reading it holds the first 1 KB. To read it over the ST-LINK: `RttView --address 0x30020820`.
- **LEDs**: LD1, green, blinks once a second while the node runs. LD3, red, lights when the node fails to start or the core faults. A fault prints its exception, PC, LR and fault registers first. The M7 then goes on with its network and its console alone, until the watchdog restarts the board.
- **Watchdog**: the M7's independent watchdog, IWDG1. The bootrom starts it just before it starts an image, and the M7's `PostCycle` pets it once a cycle, in the bootloader too. The M4 has none, so one that stops stays stopped until the board restarts. 10 s without one resets both cores, and the board comes back through the boot chain, so a node that hangs, faults or fails its start is tried again. The bootrom then prints `reset 4`, and RTT still holds what came before. It counts on the chip's own 32 kHz clock, so the 10 s may be 9.5 to 10.8. It waits while a debugger halts its core. The bootrom has none, and halts for good when no slot is valid.
- **Network**: the board's Ethernet, through the LAN8742 PHY, at a fixed address, `NucleoH755::ADDRESS` (10.248.0.2, on the bench switch behind the host's 10.248.0.1), with no DHCP. The link is 100 Mb/s full duplex, the one thing the PHY offers. The start waits up to 3 s for it, in the bootloader and again in the app, and goes on without it after that. Nothing looks at the link again, and frames pass whenever it is there, so a cable can be pulled and put back. The stack is its own, from Ethernet to UDP and ICMP only: Ethernet, ARP, IPv4, UDP sockets and ICMP, in `src/net`. It has no routes, gateway or forwarding: a socket sends on the interface it was made with, to its destination's own MAC, found by ARP, and what arrives for another address is dropped. The stack holds no interface of its own. The board does, `NucleoH755::eth` beside its MAC, and passes it in, and the layers pass it on as they call each other. The interface holds its driver as a `Net::NetDriver`, a pointer to the MAC and a table of its functions, which `NetDriver::Bind(mac)` makes, and the stack reaches the MAC through that. ICMP answers pings, and a destination unreachable for a datagram the board sent is counted on the socket that sent it. A receiver binds its service's port and joins its group; a sender sends from a port of its own. `PreCycle` takes in what arrived, and `PostCycle` sends what a socket still holds. A socket holds 32 received frames and 8 waiting to leave, a node at most 16 sockets and 16 groups; a receiver asking for more frames than 32 says so at boot. The MAC sends nothing until the PHY reports a link, so a board with no cable runs and sends nothing.
- **Timestamps**: the MAC stamps every frame that comes in, and `Socket::Recv` hands the stamp over with the datagram, or zero when there is none. A datagram sent with `SendTo`'s `stamp` set has the time it left posted to its socket, where `TakeTxStamp` takes it, oldest first. A socket keeps the last 8. A send does not wait for its stamp: the next `PreCycle`, or the wait between cycles, posts it once the frame has gone. Stamps are by the MAC's own clock, to 10 ns. It starts at the board's time, `Platform::GetTime`, under a microsecond behind it, and runs off the same PLL, so the two stay together until something adjusts it. The driver's `GetTime` reads it, and `AdjustTime` steps it and sets its rate, in parts per billion, which the MAC's fine method does by the addend its accumulator gains each tick.
- **PTP**: `Net::PtpClient`, in `src/net`, holds the MAC's clock on a PTP master's UTC (IEEE 1588-2019, over UDP and IPv4 in domain 0, end to end, one- or two-step). `Init` opens its sockets on ports 319 and 320, and `Dispatch`, called each cycle, moves it a step: wait for a master's Announce, wait for a Sync, send a Delay_Req, wait for its answer, work out the offset and adjust the clock. It does that once a Sync. The board's own time, `Platform::GetTime`, is not touched, nor is anything that runs on it: the master's time is what the interface's driver gives, `eth.driver.GetTime()`. `Offset` is how far that clock was from the master at the last exchange, and `PathDelay` the time one way. `Measured` says whether they hold, which ends when the master sends no Sync for 5 s or leaves six Delay_Reqs unanswered. It follows the first master it hears. It is a template on its socket calls, `socket_layer_t` by default, so the tests run it on sockets of their own. No node runs it yet.
- **PTP servo**: `Net::PtpServo` turns each offset into the clock's rate with a PID loop, whose gains are for a Sync every 4 s or faster. For the first second it only measures how fast the clock runs against the master, which the integral starts from, since the NUCLEO's clock is its ST-LINK's and may be most of a percent off. It sets that rate, and steps the clock by the next offset. After that the clock is only sped up and slowed down, by 1.6% at most, unless it is found more than 1 ms off, as when the master's own time jumps, and then it begins again. With no master the clock keeps the rate it learned, until the next one is heard.
- **MPU**: the M7's has three regions, which `CoreStart.h` sets before it turns on the caches, and the default memory map under them. SRAM2, which the MAC's DMA reads and writes, and the cores' share in SRAM4 are uncached. System memory, 512 KB from 0x1FF00000, is strongly ordered, read-only and never run: as normal memory, which it is by default, the M7 may read it ahead of the program, and the flash then raises RDSERR or RDPERR for its secure part. The board's unique ID is there, and reads as before. The MPU stays on in a fault, so the console sent after one still reaches the MAC. The bootrom leaves the MPU off, and the M4 has no data cache and needs none of this.
- **Network buffers**: the MAC's descriptor rings, the 32 KB receive pool and the 32 KB send pool sit in SRAM2, which the MPU leaves uncached for the MAC's DMA, in a `.sram2` section added to ST's linker script. `SystemInit` zeroes it before any constructor runs.
- **DMA**: `mcu/DmaStream.h` runs one stream of DMA1 or DMA2, `mcu/DmaMux.h` routes a peripheral's request to it, and `AsyncUart` in `mcu/Uart.h` sends and receives on a pair of them: `WriteAsync` and `TxBusy`, `ReadToIdle` for a message that ends when the line goes quiet, and `ReceiveRing` and `RingPosition` for a line that never stops. No interrupt is enabled; the loop calls `OnInterrupt`, which takes the flags and ends a transfer. `NucleoH755::async_uart_t` is USART3 on DMA1's streams 0 and 1. Only the drivers' tests use it. The streams are one set between the two cores, and each core knows only its own claims, so a board gives each stream to one core. On the M7 a buffer goes in SRAM2 with `STM32_DMA_MEMORY`, since the DMA cannot reach the DTCM, where its variables are by default; on the M4 any static buffer will do.
- **Shared memory**: a triple buffer in the shared region, found by its service's name, so its two ends may run on one core or on the two.

The Nucleo's own pieces are `NucleoH755.h`: the clock tree, the pins, the UART, the Ethernet MAC and its address, the MAC's own taken from the part's unique ID. The register headers under `svd/` are generated from ST's STM32H755 SVD. The drivers are under `mcu/`, the bit fields and containers under `src/core`, and the network stack, for one Ethernet interface, under `src/net`. The linker scripts are ST's, from `cmsis-device-h7`, changed to link for RAM: `stm32h755xx_CM7.ld` puts the M7's image in the AXI SRAM, or the bootrom's in flash, and its data, heap and stack in its 128 KB DTCM; `stm32h755xx_CM4.ld` puts the M4's in SRAM1. `src/external/BearSSL` is the part of BearSSL that checks a signature. The files the two cores share sit in `src/platform/stm32h7` itself, the M4's own in `m4/`.

### Porting

A new platform needs its own `Platform.cpp` (the five functions), a `GetNodeId` from its boards or its `main`, a receiver and a sender class with the same `Init`, `Read` and `Write`, a triple buffer with an `Init` that takes a name, a `PlatformTypes.h` that names those three, a `main`, and a source per board. Each platform has a Makefile of its own that takes the vehicle's folder and namespace: `linux`'s builds every node's program, `stm32h7`'s one node's image for each core. Its folder goes on the include path, which is how `ctrl_rt/Platform.h` finds its `PlatformTypes.h`.

What is not finished:

- `stm32h7`'s address is one constant for every image, so two boards on one link need it changed by hand.
- `stm32h7`'s pyro board drives the fire and arm lines but has no sense circuit, so it models the igniter's continuity and its supply, always 12 V, as the simulated board does.

## Implementation

The interface, `ctrl_rt/Platform.h`, with its comments left out:

```cpp
#include "PlatformTypes.h"

namespace Platform
{
	void Init();
	Control::nano_t GetTime();
	void SleepUntil(const Control::nano_t desired);
	void SpinUntil(const Control::nano_t desired);
	bool Stopping();
}
```

And what Linux gives it, `src/platform/linux/PlatformTypes.h`:

```cpp
#include "platform/linux/TripleBuffer.h"
#include "platform/linux/UdpReceiver.h"
#include "platform/linux/UdpSender.h"

namespace Platform
{
	using UdpRx = Control::Linux::UdpReceiver;

	using UdpTx = Control::Linux::UdpSender;

	template <typename T>
	using TripleBuffer = Control::Linux::TripleBuffer<T>;
}
```

The Linux `main`, `src/platform/linux/Main.cpp`:

```cpp
#include "Program.h"
#include "platform/NetConsole.h"
#include "platform/linux/Multicast.h"
#include "platform/linux/Node.h"
#include "ctrl_rt/Platform.h"
#include <tuple>

const char* Control::Linux::NodeName()
{
	return CONTROL_NODE_NAME;
}

int main(const int argc, char** const argv)
{
	if (!Control::Linux::Multicast::Init(argc, argv))
		return 2;
	Platform::Init();

	if (!Platform::NetConsole::Init(CONTROL_CONSOLE))
		return 1;
	if (!CONTROL_NODE::Node::Init())
		return 1;
	if (!std::apply([](auto... task) { return (task.Init() && ...); }, CONTROL_NODE::tasks_t()))
		return 1;

	while (!Platform::Stopping())
	{
		CONTROL_NODE::Node::Dispatch();
		Platform::NetConsole::Send(Platform::GetNodeId(), CONTROL_NODE::Node::state.cycle.time);
		std::apply([](auto... task) { (task.Dispatch(), ...); }, CONTROL_NODE::tasks_t());
	}
	return 0;
}
```

The wait, in `src/nighthawk/blocks/Cycle.cpp`, with its comments left out:

```cpp
template <nighthawk::Cycle::Params param>
void nighthawk::Cycle::Run(const Inputs&, const Outputs& out)
{
	const Control::nano_t end = Platform::GetTime();
	const Control::nano_t next = out.LastCycleTime + param.Period;

	while (Platform::GetTime() < next)
	{
		if constexpr (param.Spin)
			Platform::SpinUntil(next);
		else
			Platform::SleepUntil(next);
	}

	const Control::nano_t wakeup = Platform::GetTime();
	const Control::nano_t cycleTime = wakeup / param.Period * param.Period;
	out.cycle.time = cycleTime;
	// ...
}
```

The triple buffer's `Init`, and what maps the memory behind it:

```cpp
// src/platform/linux/TripleBuffer.h
bool Init(const char* const name)
{
	if (shared == nullptr)
		shared = reinterpret_cast<Shared*>(MapTriple(name, sizeof(Shared)));
	return shared != nullptr;
}

// src/platform/linux/TripleBuffer.cpp
const int file = shm_open(path, O_CREAT | O_RDWR, 0600);
// ...
if (flock(file, LOCK_EX) == 0)
{
	if (ftruncate(file, static_cast<off_t>(size)) == 0)
		mapped = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);
	// ...
	flock(file, LOCK_UN);
}
```

A fin controller's board: its interface, the block that calls it, and the Linux definition:

```cpp
// src/nighthawk/rocket/nodes/motor/FinBoard.h
namespace nighthawk::FinBoard
{
	struct Inputs
	{
		float position[2];
		float current[2];
	};

	struct Outputs
	{
		bool powered;
		float target[2];
	};

	bool Init();

	bool Read(Inputs& in);

	bool Write(const Outputs& out);
}

// src/nighthawk/rocket/nodes/motor/blocks/FinDrive.cpp
nighthawk::FinBoard::Write({ powered, { a, b } });

nighthawk::FinBoard::Inputs read = { { out.fin.a.position, out.fin.b.position }, { out.fin.a.current, out.fin.b.current } };
nighthawk::FinBoard::Read(read);
out.fin.a.position = read.position[0];
// ...

// src/platform/hootl/boards/nighthawk/motor/FinBoard.cpp
bool nighthawk::FinBoard::Read(Inputs& in)
{
	const Control::nano_t now = Platform::GetTime();
	const float dt = std::clamp(static_cast<float>(now - last) / Control::SECOND, 0.0f, LONGEST);
	last = now;

	for (int i = 0; i < 2; i++)
	{
		const float step = driven.powered ? std::clamp(driven.target[i] - position[i], -SLEW * dt, SLEW * dt) : 0.0f;
		// ...
	}
	return true;
}
```

The pyro board on the NUCLEO, which drives the two lines the cores share:

```cpp
// src/platform/stm32h7/boards/nighthawk/PyroPins.h
namespace nighthawk::PyroPins
{
	using fire_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 9>;

	using arm_t = Stm32::OutputPin<Stm32::gpio_port_t::E, 11>;
}

// src/platform/stm32h7/boards/nighthawk/pyro/PyroBoard.cpp, on the M7
bool nighthawk::PyroBoard::Init()
{
	PyroPins::fire_t::Init(false);
	PyroPins::arm_t::Init(false);
	return true;
}

// src/platform/stm32h7/boards/nighthawk/pyro_co/ArmBoard.cpp, on the M4
bool nighthawk::ArmBoard::Write(const bool arm)
{
	PyroPins::arm_t::Set(arm);
	return true;
}
```

The build's part, in `src/platform/linux/Makefile`:

```make
COMPILE = $(CXX) -I$(FOLDER) -I$(ROOT)/src -I$(GEN) -MMD -MP -O2 -g -Wall -Wextra -std=c++20 -fno-exceptions -fno-rtti

SOURCES := $(shell find $(FOLDER)/blocks $(FOLDER)/nodes/*/blocks -name '*.cpp' 2>/dev/null)
PLATFORM := $(filter-out Main.cpp,$(wildcard *.cpp))
BOARD := $(shell find ../$(BOARDS)/boards/$(NAMESPACE) -name '*.cpp' 2>/dev/null)

$(OBJ)/main/%.o: Main.cpp
	$(COMPILE) -I$(GEN)/$(NAMESPACE)/$* -c $< -o $@
```
