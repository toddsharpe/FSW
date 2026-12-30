# FSW

Flight software for a small rocket and the pad it launches from.

The software is a set of **nodes**: the flight computer, its guidance, the fin controllers, the igniter and its
interlock, and the pad's clamps. A node knows nothing of the computer it runs on. It sits on a **platform**, Linux or an
STM32, so the same node runs on a laptop with simulated hardware, on the board it was written for, or on an emulator of
that board's chip.

## Architecture

```mermaid
flowchart TB
  subgraph node["Node · src/nighthawk"]
    direction LR
    blocks["blocks"] ~~~ machines["state machines"] ~~~ alarms["alarms"] ~~~ shares["shares"] ~~~ telemetry["telemetry"] ~~~ commands["commands"]
  end

  node --> interface["<b>Platform.h</b><br>clock, sockets, memory<br><b>its board's header</b><br>Read, Write"]
  interface --> linux & stm32

  linux["<b>Linux platform</b><br>src/platform/linux"]
  stm32["<b>STM32 platform</b><br>src/platform/stm32h7"]

  linux --> onlinux["<b>Linux</b><br>the flight computer's boards"]
  linux --> hootl["<b>hootl</b><br>every node, on simulated boards"]
  stm32 --> onstm32["<b>STM32</b><br>a NUCLEO-H755 and its pins"]
  stm32 --> synth["<b>Synth</b><br>the same images, on an emulated chip"]
```

There are two platforms and four ways to run. Everything above the platform is the same source in all four.

### The node

A node is a folder: YAML that says what it is made of, and C++ for the blocks that do the work. This is the node file of
`pyro`, which lights the motor:

```yaml
# src/nighthawk/rocket/nodes/pyro/pyro_node.yaml
name: pyro
imports:
  - pyro_const
cycle:
  period: Period                                          # 10 ms
commands: pyro_commands                                   # what the operator may set
share_rx:                                                 # what it hears from other nodes
  - { node: fc1, share: fc_to_pyro }
  - { node: pyro_co1, share: pyro_co_to_pyro }
dispatch:                                                 # what it runs each cycle, in this order
  - block: BoardIdentity
  - alarms: pyro_alarms
  - machine: seq
  - block: Igniter
    bind:
      Arm: pyro_co1.interlock.arm
      Fire: seq.fire
share_tx:                                                 # what it tells other nodes
  - { node: pyro_co1, share: pyro_to_pyro_co }
  - { node: fc1, share: pyro_to_fc }
telemetry:                                                # what it tells the ground
  - pyro_telemetry
```

Every cycle it waits for its period to come round, takes its commands and shares, runs its dispatch, and sends its shares
and telemetry. The build turns the YAML into the C++ that does this with `ctrlgen`, a code generator that
[bootstrap.sh](bootstrap.sh) fetches from [Control](https://github.com/toddsharpe/Control). It checks the whole vehicle at
once, so a misspelt field, or two nodes that disagree on a type, fails the build.

### The platform

A platform gives a node what an operating system would, behind one header, `Platform.h`:

| | Linux | STM32H755 |
|---|---|---|
| Runs | each node as a program | a node on each core, the Cortex-M7 and the Cortex-M4 |
| Clock | the system's monotonic clock | three timers chained into one 64-bit count |
| Network | the system's UDP sockets | the chip's Ethernet and a UDP stack of its own, [src/net](src/net), on the M7 |
| Shared memory | between two programs | between the two cores |
| Console | standard output, and the network | RTT for a debug probe, and the network |
| Starts | when run | through a bootrom and a bootloader that updates the board over the network |

The STM32 platform has no operating system and no vendor HAL. Its drivers are in
[src/platform/stm32h7/mcu](src/platform/stm32h7/mcu).

### The board

What differs from one node's hardware to the next is its board. The node declares it as a header and a block calls it:

```cpp
// src/nighthawk/rocket/nodes/pyro/blocks/Igniter.cpp
nighthawk::PyroBoard::Write({ in.Arm, in.Fire });
```

Each platform defines it. On the STM32 it drives a pin, and under hootl it burns a simulated igniter:

```cpp
// src/platform/stm32h7/boards/nighthawk/pyro/PyroBoard.cpp
bool nighthawk::PyroBoard::Write(const Outputs& out)
{
	PyroPins::fire_t::Set(out.fire);
	if (out.arm && out.fire)
		burnt = true;
	return true;
}

// src/platform/hootl/boards/nighthawk/pyro/PyroBoard.cpp
bool nighthawk::PyroBoard::Write(const Outputs& out)
{
	if (out.arm && out.fire)
		burnt = true;
	return true;
}
```

The STM32's keeps `burnt` too because the pyro board has no igniter circuit yet, so nothing tells it that the igniter
burned. [Platform](docs/Platform.md) has the rest: the platform's interface, the boot chain, the pins, and how to add a
platform.

## Running it

| | Platform | Hardware | Nodes | Start it with |
|---|---|---|---|---|
| [hootl](#hootl) | Linux | simulated | all seven | `./hootl.sh` |
| [Linux](#linux) | Linux | the flight computer's | `fc1`, `fc_gnc1` | `build/linux/nighthawk/rocket/fc1` |
| [STM32](#stm32) | STM32 | a NUCLEO-H755ZI-Q | `pyro1` with `pyro_co1`, `motor1`, `motor2`, `pad1` | `./build.sh flash` |
| [Synth](#synth) | STM32 | an emulated STM32H755 | the STM32's | `./synth.sh` |

Fetch the code generator, then build everything:

```
./bootstrap.sh
./build.sh
```

This needs GNU make, g++ with C++20, `arm-none-eabi-g++` with its newlib and libstdc++, curl, tar and xz.

Nodes find each other by multicast, on the loopback unless told otherwise. So nodes running in different ways fly
together, as long as each node runs once.

### hootl

Hardware out of the loop: every node is a Linux program with its board simulated inside it. It needs no hardware, and it
is the quickest way to see the rocket fly:

```
./hootl.sh --launch                     # every node, and the launch command once they are up
./hootl.sh fc1 fc_gnc1                  # only these
```

The simulated flight computer flies the rocket: the motor lights when the igniter fires, the fins steer it, and the IMU
and barometer read what follows.

### Linux

The same platform with the flight computer's real boards, for the computer that will fly. `fc1` and `fc_gnc1` are two
programs that trade fields through shared memory. Give them the network the other nodes are on:

```
build/linux/nighthawk/rocket/fc1 --interfaces eth0 --dst_if eth0
build/linux/nighthawk/rocket/fc_gnc1 --interfaces eth0 --dst_if eth0
```

Both run and take commands today, but the flight computer has no drivers yet for its IMU, barometer or parachute, so it
cannot fly the rocket this way.

### STM32

The boards' nodes run on a NUCLEO-H755ZI-Q. `./build.sh flash` writes the whole boot chain and an app through the board's
own ST-LINK, with STM32CubeProgrammer:

```
./build.sh flash                                    # pyro1 on the M7 and pyro_co1 on the M4
./build.sh flash M7=motor1                          # a fin controller
./build.sh flash VEHICLE=src/nighthawk/ship         # the pad
./hootl.sh --board --launch                         # fly the other nodes here, against the pyro board's two
```

After that a board updates itself. At each start its bootloader compares its flash with the images on the TFTP server at
10.248.0.1, and fetches those that differ. Four pins tell the board which node it is, and so which app to fetch. Only an
image signed by a key the board trusts is started. `--board` expects this computer to be 10.248.0.1 too, unless it is
given another address.

### Synth

[Synth](docs/Synth.md) is an emulator of the STM32H755, both cores and the devices the drivers use, written for this
repository. It runs the images that are flashed to the board, from the bootrom on, with its Ethernet on this computer's
network:

```
tools/publish.sh                                    # build Synth, once
./synth.sh                                          # pyro1 and pyro_co1
./synth.sh --node motor1                            # or another board
```

To fly the rocket with the pyro board on Synth, start `./synth.sh`, then the rest of the rocket beside it:

```
./hootl.sh --launch fc1 fc_gnc1 motor1 motor2
```

It also checks what the chip lets pass. A program that uses a device with its clock off, or gives the DMA a buffer it
cannot reach, is reported with the function that did it. The drivers and the boards' programs are tested this way, so
they are tested without a board.

Synth needs the .NET 11 SDK, and `tools/publish.sh` clang and zlib's headers.

## The rocket and its pad

[The rocket](src/nighthawk/rocket) has six nodes and [the ship](src/nighthawk/ship), its launch pad, has one:

| Node | Runs on | What it does |
|---|---|---|
| `fc1` | Linux | the flight computer: takes the launch command, runs the checks and sequences the flight |
| `fc_gnc1` | Linux, beside `fc1` | navigation, and the control loops that steer |
| `motor1`, `motor2` | the M7 of a NUCLEO each | two fins each: `motor1` the pitch pair, `motor2` the yaw pair |
| `pyro1` | a NUCLEO's M7 | lights the motor, once `pyro_co1` has armed |
| `pyro_co1` | the same NUCLEO's M4 | the arming interlock: arms only while `pyro1` asks and can be heard |
| `pad1` | a NUCLEO's M7 | holds the rocket down until it is told to let go |

A launch, by the state machines that run it:

1. The operator sends `cmd.launch=true`, and `fc1` goes to `CHECKS`.
2. `pyro1` arms through `pyro_co1`, the motors sweep their fins, and `fc_gnc1` aligns.
3. Once all four are ready, `fc1` goes to `IGNITION`. `pyro1` fires, and the motors follow `fc_gnc1`'s commands. A lost
   link, a fault, or 5 s without all four ready aborts instead.
4. `fc1` goes through `BOOST`, `COAST` and `DESCENT`, where it opens the parachute, to `LANDED`.

```
$ ./hootl.sh --launch
fc1 | flight: IDLE -> CHECKS on LAUNCH
pyro1 | seq: IDLE -> ARMING on ARM
motor1 | drive: IDLE -> TEST on TEST
pyro_co1 | interlock: IDLE -> ARMED on ARM
pyro1 | seq: ARMING -> ARMED on ARMED
fc_gnc1 | gnc: ALIGN -> READY on ALIGNED
motor1 | drive: TEST -> READY on PASS
fc1 | flight: CHECKS -> IGNITION on GO
motor1 | drive: READY -> ACTIVE on CONTROL
pyro1 | seq: ARMED -> FIRING on FIRE
pyro1 | igniter fired
fc1 | motor lit
fc1 | flight: IGNITION -> BOOST on LIFTOFF
fc1 | flight: BOOST -> COAST on BURNOUT
fc1 | flight: COAST -> DESCENT on APOGEE
fc1 | flight: DESCENT -> LANDED on LANDED
```

Those are some of its lines. The pad is a vehicle of its own and the two do not hear each other, so the operator releases
it with a command of its own, `cmd.release=true` to `pad1`.

## The ground

Prism shows every live node's telemetry and console in a browser, and sends commands:

```
dotnet build gsw/gsw.slnx -c Release                          # needs the .NET 11 SDK
gsw/Prism/bin/Release/net11.0/Prism --interfaces lo           # then open http://localhost:8060
```

`--interfaces` names the networks the nodes are on: `lo` for this computer's, and the boards' beside it, as
`lo,eth0`. Prism has no login, so whoever can open its page can command the vehicle.

The same from a shell, with Python 3:

```
python3 tools/command.py fc1 cmd.launch=true                  # command a node
python3 tools/decode.py --node fc1                            # read its telemetry
python3 tools/files.py                                        # print every node's console, and keep them as files
```

Every telemetry frame carries a piece of its own schema, so a receiver needs nothing but the frames to read them.

## Tests

```
./test.sh
```

It builds the ground software, both vehicles for every platform, and Synth, then runs the blocks' unit tests on this
computer, and the STM32's drivers and programs on Synth. [CI](.github/workflows/ci.yml) does the same on each push to
`master`.

A block sees only its inputs and outputs, so its test is a small program that sets them, calls `Run` and checks what
changed, as [PidTest.cpp](src/nighthawk/tests/PidTest.cpp) does. Every file in that folder is built and run by:

```
make -C src/platform/linux tests
```

## Layout

| | |
|---|---|
| [src/nighthawk/](src/nighthawk) | the nodes: `rocket/` and `ship/`, and beside them the blocks and settings both use, and the blocks' tests |
| [src/platform/linux/](src/platform/linux) | the Linux platform, and the flight computer's boards |
| [src/platform/hootl/](src/platform/hootl) | the simulated boards |
| [src/platform/stm32h7/](src/platform/stm32h7) | the STM32 platform: its drivers, boot chain and boards |
| [src/core/](src/core), [src/net/](src/net) | containers, registers and hashes, and the network stack |
| [tools/synth/](tools/synth), [tools/synth.tests/](tools/synth.tests) | Synth, and the tests that run on it |
| [tools/](tools) | the Python tools |
| [gsw/](gsw) | the ground software, in C#: Prism, and CmdCli, which sends one command |
| [docs/](docs) | a page per part, below |

## More

- **What runs under a node:** [Platform and boards](docs/Platform.md), [Synth](docs/Synth.md)
- **What a node is made of:** [Vehicle](docs/Vehicle.md), [Node](docs/Node.md), [Blocks](docs/Blocks.md),
  [State machines](docs/StateMachine.md), [Alarms](docs/Alarms.md)
- **What a node sends and takes:** [Shares](docs/Share.md), [Telemetry](docs/Telemetry.md),
  [Commanding](docs/Commanding.md), [Console](docs/Console.md)
