# Control

A vehicle's nodes described in YAML: the blocks each runs, the state machines that sequence them, the alarms that
watch them, the shares nodes send each other, the telemetry they send whatever listens, the commands they take and
the console that carries what they print.
`ctrlgen`, from [Control](https://github.com/toddsharpe/Control), checks the whole vehicle at once and generates the C++ that holds and moves it, so a misspelt field or two
nodes disagreeing on a type fails the build. Every frame carries its schema, so
[`tools/decode.py`](tools/decode.py) reads any of them from the frame alone.

## Overview

```mermaid
flowchart LR
  manifest["vehicle manifest<br>*_manifest.yaml"] --> ctrlgen(["ctrlgen"])
  node["nodes<br>*_node.yaml"] --> ctrlgen
  rest["blocks, machines, alarms,<br>shares, telemetry, commands"] --> ctrlgen
  ctrlgen -- ".h / .cpp" --> build["build system"]
  code["block code<br>*.cpp"] --> build
  build --> linux["Linux programs<br>fc1, fc_gnc1"] & hootl["Linux programs on simulated boards<br>every node"] & h755["NUCLEO-H755 apps<br>pyro1 with pyro_co1, motor1, motor2, pad1"]
```

```
./bootstrap.sh                          # fetch the release of Control the build uses: ctrlgen, and the runtime's headers
./build.sh                              # build the rocket and the ship: their models, the Linux programs, every node on simulated boards, then the NUCLEO-H755's apps
./build.sh flash                        # the same, then flash pyro1 and pyro_co1 onto the board
tools/publish.sh                        # build Synth, the emulator of the board's chip, to one native executable, build/tools/synth/synth
./test.sh                               # the ground software, then the board's programs and drivers on Synth
./hootl.sh --launch                     # fly the rocket on this computer alone, the ship beside it, every node a program over the loopback
./hootl.sh --board                      # run fc1, fc_gnc1, the motors and the pad here, against pyro1 and pyro_co1 on the board
./synth.sh                              # run the board's programs, from its bootrom on, on Synth, the emulator of its chip
python3 tools/command.py fc1 cmd.launch=true             # command a node as an operator
python3 tools/command.py pad1 cmd.release=true           # let the rocket go from the pad
python3 tools/decode.py --node fc1    # read one node's telemetry off the wire, from the frames alone
python3 tools/files.py                  # write out the files the nodes stream, and print their consoles
```

The build needs GNU make, g++ with C++20 and `arm-none-eabi-g++`, and `./bootstrap.sh` curl, tar and xz. The ground
software and Synth need the .NET 11 SDK, and `tools/publish.sh` clang and zlib's headers; flashing needs STM32CubeProgrammer.
The tools need Python 3.

## The rocket

[src/nighthawk/rocket/](src/nighthawk/rocket), namespace `nighthawk`, is a small rocket of six physical nodes. Each
boots to `IDLE`, each runs an alarms block and a state machine, and each machine prints its transitions to its
console, `trace: true`, so the whole sequence reads in Prism's console or on standard output.

| Node | Physical node | Runs on | What it does |
|---|---|---|---|
| `fc` | `fc1` | Linux | the flight computer: takes the launch command, runs the checks, sequences the flight; its board has the IMU, the barometer and the parachute |
| `fc_gnc` | `fc_gnc1` | Linux, a second program beside `fc1` | navigation and a PD loop per axis; it and `fc1` trade fields through shared memory, two `local: true` services |
| `pyro` | `pyro1` | the NUCLEO-H755's M7 | lights the motor: asks `pyro_co1` to arm, then drives the fire line, PE9, for half a second |
| `pyro_co` | `pyro_co1` | the NUCLEO-H755's M4 | the arming interlock: drives the arm line, PE11, while `pyro1` asks and its link to `pyro1` holds; the M4 has no network, so what it does reaches the ground in `pyro1`'s telemetry |
| `motor` | `motor1`, `motor2` | the M7 of a NUCLEO-H755 each | a fin controller each, its servos on PC6 and PC7, for two fins that face each other: `motor1` the pitch pair, `motor2` the yaw pair, both rolling |

The launch, as the machines run it:

1. The operator sends `fc1` `cmd.launch=true`, and `fc1` goes from `IDLE` to `CHECKS`, asking for `arm` and `test`.
2. `pyro1` asks `pyro_co1` to arm and goes `ARMED` once the arm line is up and the igniter has continuity; each
   motor sweeps its fins, +10°, −10°, 0, and goes `READY` unless a fin fails to follow; `fc_gnc1` aligns and goes `READY`.
3. With all four ready and no link alarm, `fc1` goes to `IGNITION` and asks for `fire` and `control`: `pyro1` fires,
   the motors go `ACTIVE` and steer the fins by `fc_gnc1`'s commands. A link alarm, a fault, or 5 s without all four
   ready aborts instead; so does `cmd.launch=false`, which also takes `fc1` from `ABORT` back to `IDLE`.
4. `fc1` goes through `BOOST`, `COAST`, `DESCENT`, where it opens the parachute and lets go of the fins, and `LANDED`.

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
pyro1 | seq: ARMED -> FIRING on FIRE
motor1 | drive: READY -> ACTIVE on CONTROL
pyro1 | igniter fired
fc1 | motor lit
fc1 | flight: IGNITION -> BOOST on LIFTOFF
fc1 | flight: BOOST -> COAST on BURNOUT
fc1 | flight: COAST -> DESCENT on APOGEE
fc1 | flight: DESCENT -> LANDED on LANDED
```

Run alone, every node runs on this computer and `pyro1` and `pyro_co1` simulate their board. With `--board`, `pyro1`
and `pyro_co1` run on the NUCLEO-H755 and the rest reach it from the bench, 10.248.0.1: the script finds the interface
with that address and gives it to them as `--interfaces`, where they join, and `--dst_if`, where they send. Both are the
loopback otherwise, see [Platform](docs/Platform.md#sockets). Prism, on the ground, joins the same multicast on its
`--interfaces`, `lo` for the nodes on this computer, and sends its commands out every one of them; with none given it goes
by this computer's routes. It shows every node's devices and console at `http://localhost:8060`, a node's light green
while it has been heard from in the last 3 s. Its Hex and ASCII boxes show each value's bytes as the frame has them, or
those bytes as text; an array is one row, its bytes, and opens to its elements. Its Command column sends the node picked a
command, as `cmd.launch` to `fc1`. CmdCli sends one from a shell, out its own `--dst_if`:

```
gsw/Prism/bin/Release/net11.0/Prism --interfaces lo,enxc8a362f41962
gsw/CmdCli/bin/Release/net11.0/CmdCli --dst_if enxc8a362f41962 --service 239.255.60.4:47604 --node 4 --command cmd.launch --type bool --value true
```

`tools/decode.py` and `tools/files.py` listen there with `--interfaces enxc8a362f41962`, and `tools/command.py` sends
there with `--dst_if enxc8a362f41962`.

## The ship

[src/nighthawk/ship/](src/nighthawk/ship) is the rocket's launch pad, a vehicle of its own beside it. It has one node:

| Node | Physical node | Runs on | What it does |
|---|---|---|---|
| `pad` | `pad1` | the M7 of a NUCLEO-H755 | holds the rocket down by its clamps until it is told to let go, its release line on PE13, high to release |

It boots to `HELD`. `cmd.release=true` takes it to `RELEASED`, and `cmd.release=false` back. The line gives nothing back, so
`clamps.closed` is what the clamps were last told. The two vehicles do not hear each other: no share goes between them, so
the operator releases the clamps and launches the rocket by two commands, and neither waits for the other.

What both vehicles use is in [src/nighthawk/](src/nighthawk) itself, see [Vehicle](docs/Vehicle.md#where-a-file-is-found).

To fly with the board's own programs and no board, run them on [Synth](docs/Synth.md) with `./synth.sh`, and the rest beside
them with `./hootl.sh --launch fc1 fc_gnc1 motor1 motor2`. `./synth.sh --node motor1` runs a motor's board the same way, in place
of hootl's `motor1`.

The board has no igniter circuit yet: its pyro board drives PE9 and PE11 and models the igniter's continuity, which
burns open once both lines are up. The motors' simulated boards model each fin as a servo that slews at 150°/s.
An operator can fail a check from the ground: overriding a motor's `fin.a.error` past 3° for 0.3 s trips its
`fin_a_tracking` alarm and faults the motor, and a launch then aborts in `CHECKS`, before anything is armed. Taking
the override off drops the alarm; a reset after that, `alarm.fin_a_tracking_reset` from false to true, clears its
latch and the motor goes back to `IDLE`. A reset sent while the alarm is still up is spent, see [Alarms](docs/Alarms.md).

## Invoking ctrlgen

ctrlgen reads a vehicle's manifest and everything the manifest reaches, each file at the path its kind and name fix.
It is one native executable, `build/control/ctrlgen`, which needs no .NET to run, from a release of
[Control](https://github.com/toddsharpe/Control). [bootstrap.sh](bootstrap.sh) fetches it, and beside it `ctrl_rt/`, the
runtime's headers the generated code includes; `./bootstrap.sh <tag>` fetches another release than the one it names.
The builds stop and say so when it is not there.

```
build/control/ctrlgen src_falcon/falcon9_manifest.yaml -o build/gen -n falcon
```

| Option | Meaning |
|---|---|
| `-o`, `--out` | the directory the generated code goes in, under a folder named for the namespace and in it one named for the model's folder |
| `-n`, `--namespace` | the C++ namespace of the generated code |
| `--service` | the service a share file rides, when the share is rendered alone |

| Writes | What |
|---|---|
| `svc/`, `imports/`, `share/`, `blocks/`, `nodes/<node>/` | a header per model file, at the file's own place in the model: `share/boost_to_merlin_share.yaml` is `share/boost_to_merlin_share.h` |
| `nodes/<node>/<node>_node.h` | a kind of node's own enums, and its machines' |
| `<node>/` | every physical node, a folder each: its state and dispatch in `<node>.h` and `<node>.cpp`, and its machines and tasks |
| `<node>/<machine>.dot`, `budget.txt` | a diagram per state machine, and the link budget of each service that names a `limit` |
| `<node>/node_graph.dot`, `node_state.txt`, `node_blocks.txt` | per node: its data graph, its fields with their types, and each block's inputs, state and outputs |
| `<node>/node_commands.txt` | per node: each command with its type, and the service they arrive on |
| `node_ids.txt` | every member of the `node_id` enum with its id, which the tools name a frame's sender by |
| `telemetry.txt` | every telemetry's schema hash with its name |

The generated code includes the runtime's headers as `#include "ctrl_rt/Share.h"`, so a build puts `build/control` on its
include path. The runtime takes the platform's sockets and triple buffer from the `PlatformTypes.h` it finds there too,
which each platform's folder has, see [Platform](docs/Platform.md).

### One file alone

Given any other file of a model, ctrlgen renders that one file as one header, reading only the files it reaches.
The model's folder is the nearest one above the file that holds a manifest. Without `-o` the header is printed;
with it, it is written where the vehicle's build puts it, and nothing else is touched.

```
build/control/ctrlgen src_falcon/svc/services_svc.yaml -n falcon
build/control/ctrlgen src_falcon/share/boost_to_merlin_share.yaml --service s1_fc_to_m1 -n falcon -o build/gen
```

A share's file does not name the service it rides, since that is named for the two physical nodes, so a share
rendered alone is told one with `--service`. The service says whether the share goes by socket or through shared
memory, and its header names the runtime's sender and receiver for that kind.

The header is the one the vehicle's build writes, byte for byte: a vehicle is each of its files rendered this way,
and the code of each physical node on top, which names the header and gives it what only a node knows.

The header sits under the namespace's folder where its file sits in the model, with the same name:
`src_falcon/nodes/merlin/telem/merlin_telemetry_telem.yaml` renders
`build/gen/falcon/nodes/merlin/telem/merlin_telemetry_telem.h`.

| File | Renders |
|---|---|
| `<name>_svc.yaml` | a namespace of constants, an endpoint for each service with an address and the name of each shared-memory one |
| `<name>_const.yaml` | a namespace of constants, a whole number an `int64_t`, any other number a `double`, a flag a `bool` |
| `<name>_type.yaml`, `<name>_enum.yaml` | its typedefs, or its enum |
| `<name>_telem.yaml` | its frames and how they are packed, and the name of the runtime's block that sends them, which is given its sender's id |
| `<name>_share.yaml` | its frame and how it is packed and unpacked, and the names of the runtime's sender and receiver, which are given the sender's id and the service |
| `<Name>_block.yaml` | the block's views and params, for its hand-written code |
| `<node>_alarms.yaml` | its alarms' block whole, with the limits it compares against |
| `<name>_sm.yaml` | its state and command enums and the machine whole |
| `<name>_commands.yaml` | its block whole, which takes the set's commands off its service |

A telemetry, share, alarms or constants file kept in a node's folder is in that node's namespace. An alarms file names the type each
condition compares, so it renders alone. A state machine and a command set
render alone too; a node and a task render only with the vehicle.

It works in twelve passes. Each reports every error it finds as `file:line: error: message`, and the run stops after
the first pass that found any. A generated file whose content has not changed is left alone, so only what depends on
a change recompiles, and a file ctrlgen generated before and no longer does is removed.

## Model

A node's files sit in `nodes/<node>/<kind>/`, and what several nodes share in `blocks/`, `share/`, `sm/`, `svc/` and
`imports/`. A file imports what declares the names it uses, and sees nothing else: a node keeps its own constants, its
`Period` among them, in `nodes/<node>/imports/`, which only its own files find.

```yaml
# svc/services_svc.yaml
services:
  - { name: telem_general, address: 239.255.47.2, port: 27201, limit: show }   # report its link budget
  - { name: s1_fc_to_m1, address: 239.255.48.7, port: 27307 }   # every share from s1_fc to m1, named for the two
  - { name: cmd_pad, address: 239.255.49.1, port: 27401 }
  - { name: s1_fc_to_s1_gnc, local: true }   # shared memory, between two programs on one computer

# blocks/Pid_block.yaml: a recipe, its ports by its own names, which any node may instance
name: Pid
params:
  - { name: Kp, type: f32 }
  - { name: Ki, type: f32, default: 0 }
  - { name: Kd, type: f32 }
  - { name: Limit, type: f32 }
  - { name: Period, type: i64 }
inputs:
  - { name: Active, type: bool }
  - { name: Setpoint, type: f32 }
  - { name: Measurement, type: f32 }
  - { name: Rate, type: f32 }
outputs:
  - { name: Command, type: f32 }
state:
  - { name: Integral, type: f32 }

# nodes/boost_gnc/boost_gnc_node.yaml: the commands and shares it takes, its dispatch, every block it runs each cycle in order, and what it sends
name: boost_gnc
imports:
  - falcon_const
cycle:
  period: 10_000_000
commands: boost_gnc_commands
share_rx:
  - { node: s1_fc, share: boost_fc_to_gnc }
dispatch:
  - block: GncRead
  - block: BoostGuide
  - block: Pid
    name: GimbalPid
    bind:
      Kp: GimbalKp
      Kd: GimbalKd
      Limit: GimbalLimit
      Period: period
      Active: guide.burn
      Setpoint: guide.pitch
      Measurement: nav.pitch
      Rate: nav.rate
      Command: ctrl.gimbal
  - block: GncWrite
    bind:
      Rcs: ctrl.rcs
share_tx:
  - { node: s1_fc, share: boost_gnc_to_fc }
telemetry:
  - boost_gnc_telemetry

# imports/falcon_const.yaml and imports/units_type.yaml: a value named once, and a type of the model's
constants:
  GimbalKp: 0.7

types:
  meters: f32

# nodes/merlin/telem/merlin_telemetry_telem.yaml: every 100 ms, each field by its name and type
name: merlin_telemetry
imports:
  - services_svc
  - falcon_const
  - merlin_node
period: TelemetryPeriod
service: telem_general
devices:
  - { name: engine.current_state, type: merlin.engine_state }
  - { name: chamber.pressure, type: f32 }

# share/boost_fc_to_gnc_share.yaml: from s1_fc to s1_gnc, on s1_fc_to_s1_gnc, through a triple buffer, every 10 ms
name: boost_fc_to_gnc
period: 10_000_000
devices:
  - { name: flight.enabled.ascent, type: bool }
  - { name: flight.enabled.landing, type: bool }

# share/merlin_to_boost_share.yaml: every 10 ms, from each merlin to s1_fc, on the service named for the two, m1_to_s1_fc
name: merlin_to_boost
imports:
  - merlin_node
period: 10_000_000
devices:
  - { name: engine.current_state, type: merlin.engine_state }
  - { name: chamber.pressure, type: f32 }

# nodes/pad/commands/pad_commands.yaml: what the operator sets on the pad, and the service they arrive on
name: pad_commands
imports:
  - services_svc
service: cmd_pad
commands:
  - { name: cmd.start, type: bool }

# nodes/afts/alarms/afts_alarms.yaml: a bool per alarm, true while its conditions hold, each comparing values of type T
name: afts_alarms
imports:
  - falcon_const
alarms:
  - name: falling
    when_all:
      - { T: f32, value1: nav.climb, op: lt, value2: FallRate, persistence: 20 }

# falcon9_manifest.yaml: the physical nodes, each a node and its own name
vehicle: falcon9
nodes:
  - { node: boost_fc, name: s1_fc }
  - { node: boost_gnc, name: s1_gnc }
  - { node: merlin, name: m4 }

# imports/node_id_enum.yaml: every node the vehicle may have, each one's place here the id its frames carry
name: node_id
members:
  - pad1
  - s1_fc
  - s1_gnc
```

### A block

A block's `Init` and `Run` are the only hand-written code, `blocks/Pid.cpp` beside its file, written once however
many instances run it. ctrlgen gives it references to exactly the ports its file declares, read-only for inputs, and
its params as a template argument, constant where it compiles:

```cpp
// blocks/Pid.cpp
template <falcon::Block::Pid::Params param>
void falcon::Block::Pid::Run(const Inputs& in, const Outputs& out)
{
	if (!in.Active)
	{
		out.Integral = 0.0f;
		out.Command = 0.0f;
		return;
	}

	const float error = in.Setpoint - in.Measurement;
	float command = param.Kp * error - param.Kd * in.Rate;
	if constexpr (param.Ki != 0.0f)
	{
		out.Integral += error * (static_cast<float>(param.Period) / Control::SECOND);
		command += param.Ki * out.Integral;
	}
	out.Command = std::clamp(command, -param.Limit, param.Limit);
}
```

Each instance's ports are wired to the node's fields as the node compiles, in its generated `views`, a constant, and
the dispatch runs it on them with its params:

```cpp
// build/gen/falcon/s1_gnc/s1_gnc.cpp
constinit const falcon::s1_gnc::Views falcon::s1_gnc::Node::views =
{
	...
	.GimbalPid_in{ state.guide.burn, state.guide.pitch, state.nav.pitch, state.nav.rate },
	.GimbalPid_out{ state.ctrl.gimbal_ctrl, state.gimbal_pid.integral },
	...

::falcon::Block::Pid::Run<::falcon::Block::Pid::Params{ 0.7f, 0.0f, 0.45f, 5.0f, 10000000LL }>(views.GimbalPid_in, views.GimbalPid_out);
```

### A node's cycle

A node's generated `Dispatch` runs its `Cycle` block, its commands, the shares it takes, its dispatch list and then
what it sends, one call per block. Every block, generated or hand-written, has the same shape and reaches the node's
fields only through its two views. A `Mux` after a block lets the operator override what it wrote, and a block a
machine's phase names runs only while that phase is on:

```cpp
// build/gen/falcon/m1/m1.cpp
void falcon::m1::Node::Dispatch()
{
	::falcon::Block::Cycle::Run<::falcon::Block::Cycle::Params{ false, 10000000LL }>(views.Cycle_in, views.Cycle_out);
	...
	::Control::Commands::Run<::Control::Commands::Params{ ::falcon::m1::NODE_ID, ::falcon::Service::cmd_merlin, 216 }>(views.Commands_in, views.Commands_out);
	::falcon::Share::boost_to_merlin::Rx::Run<::falcon::Share::boost_to_merlin::Rx::Params{ static_cast<Control::node_id_t>(::falcon::node_id::s1_fc), ::falcon::Service::s1_fc_to_m1 }>(views.Rx_s1_fc_boost_to_merlin_in, views.Rx_s1_fc_boost_to_merlin_out);
	::falcon::m1::engine::Run(views.engine_in, views.engine_out);
	...
	::falcon::Block::EngineRead::Run(views.EngineRead_in, views.EngineRead_out);
	::falcon::Block::Mux<float>::Run(views.chamber_pressure_mux_in, views.chamber_pressure_mux_out);
	...
	::falcon::Block::EngineWrite::Run(views.EngineWrite_in, views.EngineWrite_out);
	::falcon::Share::merlin_to_boost::Tx::Run<::falcon::Share::merlin_to_boost::Tx::Params{ ::falcon::m1::NODE_ID, ::falcon::Service::m1_to_s1_fc }>(views.Tx_s1_fc_merlin_to_boost_in, views.Tx_s1_fc_merlin_to_boost_out);
	::falcon::merlin::Telemetry::merlin_telemetry::Run<::falcon::merlin::Telemetry::merlin_telemetry::Params{ ::falcon::m1::NODE_ID }>(views.Tx_merlin_telemetry_in, views.Tx_merlin_telemetry_out);
}
```

A share and a telemetry are each one block for every node that runs them: the runtime's sender or receiver,
compiled for the frame their file renders once. The node gives each what only it knows, as a block's params: its
own id to what it sends, and to a share the sender's id and the service, which is named for the two physical nodes.

### Two programs on one computer

A stage's flight computer and its guidance are two nodes, so two programs, on the two cores of one computer. Their
shares go on a `local: true` service: a triple buffer in memory both programs map, with no socket. The header of a
share that rides one names the runtime's sender and receiver for the buffer, `Control::Shared`, where another
share's names the ones for a socket, `Control::Share`. Each end opens the buffer by the service's name, and the
receiver takes the newest frame whenever it runs:

```cpp
// build/gen/falcon/svc/services_svc.h
inline constexpr char s1_fc_to_s1_gnc[] = "falcon.s1_fc_to_s1_gnc";

// build/gen/falcon/share/boost_fc_to_gnc_share.h
using boost_fc_to_gnc = Control::Shared<::falcon::Message::boost_fc_to_gnc>;

// ctrl_rt/Share.h
struct Rx
{
	...
	template <Params param>
	static bool Init(const Inputs&, const Outputs&)
	{
		RET_IF_NOT(link<param.Service>.Init(param.Service), false);
		link<param.Service>.Take();
		return true;
	}

	template <Params param>
	static void Run(const Inputs& in, const Outputs& out)
	{
		if (link<param.Service>.Take())
		{
			const uint8_t* const frame = link<param.Service>.Front().bytes;
			M::Unpack(&frame[HEADER_SIZE], out);
			out.rx_stamp = GetStamp(frame);
			out.rx_count++;
			...
};

// build/gen/falcon/s1_gnc/s1_gnc.cpp
::falcon::Share::boost_fc_to_gnc::Rx::Run<::falcon::Share::boost_fc_to_gnc::Rx::Params{ ::falcon::Service::s1_fc_to_s1_gnc }>(views.Rx_s1_fc_boost_fc_to_gnc_in, views.Rx_s1_fc_boost_fc_to_gnc_out);
```

### Boards

A node reaches its hardware through its board, an interface its block calls and each platform it runs on defines. The
`hootl` platform has every node's, simulated: the flight computer's flies the rocket, by what `fc1` hears from the
others:

```cpp
// src/nighthawk/rocket/nodes/fc/blocks/Avionics.cpp
void nighthawk::Avionics::Run(const Inputs& in, const Outputs& out)
{
	nighthawk::FcBoard::Write({ in.Chute });

	nighthawk::FcBoard::Inputs read = { ... };
	nighthawk::FcBoard::Read(read);
	out.imu.accel = read.accel;
	...
	out.baro.altitude = read.altitude;
}

// src/platform/hootl/boards/nighthawk/fc/FcBoard.cpp
bool nighthawk::FcBoard::Read(Inputs& in)
{
	const auto& heard = nighthawk::fc1::Node::state;
	if (!lit && heard.pyro1.igniter.fired)
	...
	in.altitude = altitude;
	return true;
}
```

### Telemetry

A telemetry file renders to one header, the same whichever node sends it. It holds the frame, which is its schema,
MD5 and size:

```cpp
// build/gen/falcon/nodes/merlin/telem/merlin_telemetry_telem.h
struct merlin_telemetry
{
	static constexpr const char* NAME = "merlin_telemetry";
	static constexpr const char* SCHEMA_TEXT = "...;merlin.engine_state:engine.current_state;f32:chamber.pressure;...";
	static constexpr Control::hash_t HASH = { 0xe3, 0x13, 0xb1, 0xd7, ... };
	static constexpr size_t SIZE = 177;
	static constexpr Control::nano_t PERIOD = 100000000;
	...
};
```

It holds how the frame is packed too, from the sender's fields at the offsets ctrlgen worked out, each counted from
the end of the frame's header:

```cpp
struct merlin_telemetry
{
	...
	[[gnu::always_inline]] static void Pack(uint8_t* const payload, const Sent& in)
	{
		Control::Put(&payload[0], in.engine.current_state);
		Control::Put(&payload[4], in.chamber.pressure);
		Control::Put(&payload[8], in.chamber.pressure_ctrl);
		...
	}
};
```

The block that sends it is the runtime's, `Control::Telemetry`, written once for every telemetry and compiled for
this one's frame, with the packing placed in it as if it were written there. The node that runs it gives its id as
the block's param, so nine Merlins share this one:

```cpp
// build/gen/falcon/nodes/merlin/telem/merlin_telemetry_telem.h
using merlin_telemetry = Control::Telemetry<::falcon::merlin::Message::merlin_telemetry>;

// ctrl_rt/Telemetry.h
template <Params param>
static void Run(const Inputs& in, const Outputs&)
{
	if (in.cycle_time % M::PERIOD != M::PHASE)
		return;
	...
	frame_t<M::SIZE> frame;
	WriteHeader(frame.bytes, SPEC<param>, in.cycle_time, in.cycle_time / M::PERIOD);
	M::Pack(&frame.bytes[HEADER_SIZE], in);
	udp<param>.Write(frame.bytes, sizeof(frame.bytes));
}
```

A share is the same frame with a receiver in the model, which unpacks it into its own fields and keeps a receipt:

```cpp
// build/gen/falcon/share/merlin_to_boost_share.h
[[gnu::always_inline]] static void Unpack(const uint8_t* const payload, const Taken& out)
{
	Control::Get(&payload[0], out.engine.current_state);
	Control::Get(&payload[4], out.chamber.pressure);
	Control::Get(&payload[8], out.engine.ready);
	Control::Get(&payload[9], out.chamber.ok);
}

// ctrl_rt/Share.h
M::Unpack(&frame.bytes[HEADER_SIZE], out);
out.rx_stamp = GetStamp(frame.bytes);
```

See [docs/](docs) for a page on each part: the [vehicle](docs/Vehicle.md), a [node](docs/Node.md),
[blocks](docs/Blocks.md), [commanding](docs/Commanding.md), [shares](docs/Share.md),
[telemetry](docs/Telemetry.md), the [console](docs/Console.md), [state machines](docs/StateMachine.md),
[alarms](docs/Alarms.md), the [platform and boards](docs/Platform.md), and [Synth](docs/Synth.md), the board's emulator.

## Frames

Everything a node sends or takes over the network is one of four frames, at most 1400 bytes long. Every integer is
little-endian and every field sits on a multiple of its own size, so each header is a C struct in
`ctrl_rt/` that is read in place, but for the file stream's, which is this repository's. Every frame starts with the same 20 bytes:

```
 0  u8[4]     magic           "NMP1", its last byte the format's version
 4  u16       type            1 devices, 2 command, 3 multi devices, 4 file stream
 6  u16       node            the sender's id in the node_id enum; in a command, the id of the node it is for
 8  i64       timestamp       the sender's time, in nanoseconds
16  u32       serial          the vehicle's serial
```

### Telemetry frame

Type 1, `devices_header_t` in [Frame.h](https://github.com/toddsharpe/Control/blob/v1.5.2/src/ctrl_rt/Frame.h): a 64-byte header, then one sample of every device. A share
is the same frame.

```
20  u16       sequence        the cycle time over the period
22  u8        atomic_idx      this frame's place in its atomic set
23  u8        atomic_count    how many frames the set has, 1 when the message fits one
24  u32       reserved        0
28  u16       fragment_idx    which fragment of the schema this frame carries
30  u16       fragment_count  how many fragments the schema has
32  u8[16]    hash            the MD5 of the schema text
48  u8[16]    fragment        one fragment of the compressed schema
64            payload         every device in the schema's order, bools last, a byte each
```

### Multi telemetry frame

Type 3, `multi_header_t` in [Telemetry.h](https://github.com/toddsharpe/Control/blob/v1.5.2/src/ctrl_rt/Telemetry.h): a 64-byte header, then several samples of every device, for a
telemetry with a `sample_period`. The timestamp is the first sample's, and the schema's fields are where a telemetry
frame has them.

```
20  u16       sequence        counts the telemetry's frames
22  u16       sample_count    how many samples this frame carries
24  u32       sample_period   the time from one sample to the next, in nanoseconds
28  u16       fragment_idx    which fragment of the schema this frame carries
30  u16       fragment_count  how many fragments the schema has
32  u8[16]    hash            the MD5 of the schema text, which describes one sample
48  u8[16]    fragment        one fragment of the compressed schema
64            payload         every device in the schema's order, each one's samples together, oldest first
```

### Command frame

Type 2, `command_frame_t` in [Commanding.h](https://github.com/toddsharpe/Control/blob/v1.5.2/src/ctrl_rt/Commanding.h): 40 bytes, the whole frame.

```
20  u16       sequence        the sender's count of its commands
22  u8        code            the value's type: bool 0, u8 1, u16 2, u32 3, u64 4, i8 5, i16 6, i32 7, i64 8, f32 9, f64 10
23  u8        reserved        0
24  u64       hash            the first eight bytes of the MD5 of the command's name
32  u8[8]     value           the value, padded with zeros; an enum's is its u32 ordinal
```

### File stream frame

Type 4, `file_header_t` in [NetConsole.h](src/platform/NetConsole.h): a 64-byte header, then some of one file's bytes. A node's console
is the file named `console`. There is no sequence number, since the offset says where the bytes go.

```
20  char[28]  name            the file's name, padded with zeros
48  u64       offset          where in the file this frame's bytes start
56  u64       length          the file's length as of this frame
64            bytes           the file's bytes from that offset, to the frame's end
```

[Telemetry](docs/Telemetry.md), [Commanding](docs/Commanding.md) and [Console](docs/Console.md) say when each is sent and
what its receiver does with it.

## Layout

| | |
|---|---|
| [docs/](docs) | a page per part of the model: what it does, in what order, and the YAML and generated C++ |
| [src/nighthawk/](src/nighthawk) | what every nighthawk vehicle shares: the blocks `Cycle`, `Mux`, `Pid` and `BoardIdentity`, `Board.h`, the node ids, the telemetry's period and the `general` service |
| [src/nighthawk/rocket/](src/nighthawk/rocket) | the rocket: its manifest, services, `imports/`, shared `share/`, and a folder per node under `nodes/` with its node file, blocks, commands, alarms, machine, telemetry and board interface |
| [src/nighthawk/ship/](src/nighthawk/ship) | the ship, laid out alike: its manifest, its service and its one node, `pad` |
| [bootstrap.sh](bootstrap.sh) | what fetches ctrlgen and the runtime's headers, `ctrl_rt/`, from Control's release into `build/control` |
| [src/platform/linux/](src/platform/linux) | the Linux platform: its clock and stop, the UDP receiver and sender, its shared-memory triple buffer and `main`; the Makefile that builds the nodes that run on it, `fc1` and `fc_gnc1`, into `build/linux/<namespace>/<vehicle>`; its boards in `boards/<namespace>/`, the rocket's flight computer, with no sensors yet |
| [src/platform/hootl/](src/platform/hootl) | hardware out of the loop, what `hootl.sh` runs: the Linux platform with every node, built into `build/hootl/<namespace>/<vehicle>`, and simulated boards for them all, the rocket's igniter, fin servos and flight and the ship's clamps |
| [src/platform/stm32h7/](src/platform/stm32h7) | the NUCLEO-H755 platform for both cores, its network stack's driver and the Makefile that builds and flashes a node per core; the rocket's pyro and motor boards and the ship's pad board in `boards/nighthawk/` |
| [gsw/](gsw) | the ground software, in C#: Prism and CmdCli, and in `Common/` the frames, schemas, blackboard and app loop they share |
| [tools/synth/](tools/synth) | Synth, the emulator of the board's chip, in C# |
| [tools/synth.tests/](tools/synth.tests) | its tests, and by it the tests of the board's drivers and programs |
| [tools/](tools) | `decode.py`, `command.py`, `files.py`, `tools.slnx`, which builds Synth and its tests, and `publish.sh` |
