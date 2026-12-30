# Vehicle

## Overview

A vehicle is the whole model: every physical node, the services their frames travel on, and the constants and types they share. One file, the manifest, lists the physical nodes, and everything else is found from it. `ctrlgen` reads the manifest, checks the whole vehicle at once, and writes the C++ for every node. The build then makes one executable per node.

## Details

### Files

Each kind of file has a fixed name and a fixed place, so a file is found by its kind and name alone.

| Kind | File | Folder |
|---|---|---|
| manifest | `<vehicle>_manifest.yaml` | the vehicle's own folder |
| node | `<node>_node.yaml` | `nodes/<node>/` |
| task | `<name>_task.yaml` | `task/` |
| block | `<Name>_block.yaml` | `blocks/`, in any subfolder |
| state machine | `<name>_sm.yaml` | `sm/` |
| telemetry | `<name>_telem.yaml` | `telem/` |
| share | `<name>_share.yaml` | `share/` |
| device list | `<name>_devices.yaml` | `devices/` |
| commands | `<node>_commands.yaml` | `commands/` |
| alarms | `<node>_alarms.yaml` | `alarms/` |
| services | `<name>_svc.yaml` | `svc/` |
| constants, types, enum | `<name>_const.yaml`, `<name>_type.yaml`, `<name>_enum.yaml` | `imports/` |

`imports/` holds only what a file can import: constants, types, enums and services.

### Where a file is found

Each folder exists at three levels, by who shares what is in it:

| Level | Folder | Whose |
|---|---|---|
| company | `src/nighthawk/<folder>/` | every vehicle's in the company |
| vehicle | `src/nighthawk/rocket/<folder>/` | every node's of that vehicle |
| node | `src/nighthawk/rocket/nodes/<node>/<folder>/` | that kind of node's alone |

A file sees its own level and those above it, and never one below, or another node's or vehicle's. So a company's file means the same in every vehicle, and can use only the company's. No file hides another: a name found twice among the levels a file sees is an error that names both, which is why the `general` service, the company's, is in `general_svc` and not in a second `services_svc`.

A block's hand-written code sits beside its definition, and a build compiles, of the company's, only the blocks the vehicle runs.

### Schemas

Control's [tools/schemas](https://github.com/toddsharpe/Control/tree/v1.5.3/tools/schemas) holds a JSON Schema for each kind of file, named for the kind as the file is: `telem.schema.json` is for `<name>_telem.yaml`. An editor that takes schemas for YAML flags a key the kind does not take, and says what each key means, as the file is written. VS Code's YAML extension takes them from the workspace's settings:

```json
"yaml.schemas": {
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/manifest.schema.json": "**/*_manifest.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/node.schema.json": "**/*_node.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/task.schema.json": "**/*_task.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/block.schema.json": "**/*_block.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/sm.schema.json": "**/*_sm.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/telem.schema.json": "**/*_telem.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/share.schema.json": "**/*_share.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/devices.schema.json": "**/*_devices.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/commands.schema.json": "**/*_commands.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/alarms.schema.json": "**/*_alarms.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/svc.schema.json": "**/*_svc.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/const.schema.json": "**/*_const.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/type.schema.json": "**/*_type.yaml",
  "https://raw.githubusercontent.com/toddsharpe/Control/v1.5.3/tools/schemas/enum.schema.json": "**/*_enum.yaml"
}
```

A schema checks a file's shape, not its names: only `ctrlgen` knows whether a field, a type or a service exists.

### Physical nodes

A node file describes a kind of node. The manifest lists each physical node of that kind by its own name. Nine engines are nine entries of the node `merlin`.

A frame carries its sender's id, not its name. The ids are the `node_id` enum, `src/nighthawk/imports/node_id_enum.yaml`, which every manifest reaches without importing it, so no two nodes of the company's vehicles have one id on the network they share: a node's id is the place of its name among the members, the first being 0. Every name the manifest lists must be a member, and the enum may declare nodes the manifest does not list, as the other vehicle's. Prism is one too, `prism1`, and the ground keeps its own copy of the enum, `gsw/Common/NodeIds.cs`, to be changed with it, which names the nodes Prism shows and gives Prism's own telemetry its id. `relay1` is a ground app that is gone, and holds its place so that no other node's id moves. A task's frames carry its node's id.

Each physical node gets code of its own for its state, its dispatch and its machines, so `m1` and `m2` each get theirs. Its commands are a table in that code, which one block of the runtime reads. A share, a telemetry or an alarms file is generated once, from its file, and each node that runs it gives it what is its own: its id. An `overrides:` entry changes what one physical node binds to a block's ports and params; here the centre engine and the two beside it each take a different run command, and stage 2's flight termination system a different altitude. A `share_rx:`, `dispatch:`, `share_tx:` or `telemetry:` key adds entries that are one physical node's own, written as in a node file, each run after its node's entries of the same key.

### Services

A service is where frames travel: an address and port, or shared memory.

- A share goes on the service named for its two ends, `<sender>_to_<receiver>`, with `_<link>` added when the share names a link.
- Telemetry and commands name their service in their own file.
- `local: true` is memory that two programs on one computer both map, with no address.
- `max` is the most bytes a frame on it may have. `limit` asks for its link budget: `show` reports it, a number also fails the build past that many bits per second.

### Imports

A file imports the files that declare the names it uses: a constants file for `GimbalKp`, a types file for `meters`, a node file for that node's enums, the services file for a service name. Using a name without importing its file is an error that names the file to import. A file sees what it imports and what those import in turn, and nothing else.

A constant is its file's, so two files may each declare one name: each node can keep its own in `nodes/<node>/imports/<node>_const.yaml`, and a file that imports both of two that declare a name it uses is an error. Every name a value uses is imported, the node's period too: a node's `cycle` gives a number or an imported constant, and a block or an alarm that needs the period imports the same constant:

```yaml
# src/nighthawk/rocket/nodes/pyro/imports/pyro_const.yaml
constants:
  Period: 10_000_000

# src/nighthawk/rocket/nodes/pyro/pyro_node.yaml
imports:
  - services_svc
  - pyro_const
cycle:
  period: Period

# src/nighthawk/rocket/nodes/pyro/alarms/pyro_alarms.yaml
imports:
  - pyro_const
  # ...
      - { T: i64, value1: cycle.latency, op: gt, value2: Period / 2, persistence: 1 }
```

A constants file under a node renders to the node's namespace, `nighthawk::pyro::Constant`; a shared one to `nighthawk::Constant`.

### What ctrlgen does

It runs twelve passes in order. Each pass reports every error it finds, as `file:line: error: message`, and the run stops after the first pass that found any.

1. **ParseConfig** reads YAML into text-only models.
2. **FindDeps** finds and parses every file the manifest reaches, or the one file given.
3. **GatherTypes** collects constants, enums and types.
4. **CreateNodes** makes each physical node and its tasks.
5. **EvalExpressions** evaluates constants, periods, types and binds.
6. **CreateBlocks** makes the built-in blocks: commands, shares, telemetry, machines, alarms.
7. **TransformInputs** adds operator overrides.
8. **BuildModel** builds each node's fields and checks every input has a writer.
9. **CheckModel** checks the vehicle as a whole: messages of one node that nobody could tell apart, one share to a shared-memory service, link budgets.
10. **OutputArtifacts** writes a diagram per machine, the link budget, and each node's data graph, fields and blocks.
11. **Lower** turns the model into lines of code.
12. **Emit** writes the files, and removes generated files it no longer makes.

### One file alone

Given a file that is not a manifest, `ctrlgen` renders that file alone as one header, and reads only the files it reaches: its imports and the device lists it includes. The model's folder is the nearest one above the file that holds a manifest, which is where those are looked for. A company's own file, as `src/nighthawk/imports/node_id_enum.yaml`, has none above it, and sees the company's files. The header is printed, or with `-o` written where the vehicle's build puts it, with no other file touched.

```
build/control/ctrlgen src_falcon/svc/services_svc.yaml -n falcon
```

```cpp
// Generated by ctrlgen from the model; change the model, not this file.
#pragma once

#include "ctrl_rt/Net.h"

namespace falcon::Service
{
	inline constexpr Net::endpoint_t telem_general = { Net::ipv4_addr_t(239, 255, 47, 2), 27201 };
	// ...
	inline constexpr char s1_fc_to_s1_gnc[] = "falcon.s1_fc_to_s1_gnc";
	// ...
}
```

A vehicle is built from the same renders: each file's header is byte for byte the one it renders alone, and the code of each physical node names the headers it runs.

The header sits under the namespace's folder where its file sits in the model, with the same name: `src_falcon/nodes/merlin/telem/merlin_telemetry_telem.yaml` renders `build/gen/falcon/nodes/merlin/telem/merlin_telemetry_telem.h`.

| File | Holds |
|---|---|
| `<name>_svc.yaml` | a namespace of constants: an endpoint for each service with an address, the name of each shared-memory one |
| `<name>_const.yaml` | a namespace of constants: a whole number an `int64_t`, any other number a `double`, a flag a `bool` |
| `<name>_type.yaml` | its typedefs |
| `<name>_enum.yaml` | its enum |
| `<name>_telem.yaml` | its frames and how they are packed, and the name of the runtime's block that sends them |
| `<name>_share.yaml` | its frame and how it is packed and unpacked, and the names of the runtime's sender and receiver, for a socket or for shared memory as the service given with `--service` says |
| `<Name>_block.yaml` | the block's views and params |
| `<node>_alarms.yaml` | its alarms' block whole: the constants it compares against, its views, its `Init` and its `Run` |

What a block needs from the node that runs it comes as params: a telemetry's sender, a share's sender and service. A share alone is also told one service it rides, `--service s1_fc_to_m1`, since its file does not name one and the service says whether it goes by socket or through shared memory.

A state machine does not render alone yet: it reads fields whose types its node gives. An alarms file names each condition's type, `T`, so it renders alone; of its node it reads only the node's file and machines, for an enum they declare. A device list and a commands file have nothing to render: one block of the runtime takes every node's commands, from a table the node's own code holds. Each is refused with the reason, as a node and a task are, which render with their vehicle.

## Implementation

The repository holds two vehicles of one company, `src/nighthawk`, whose name is their namespace. `src/nighthawk/rocket` is a small rocket of six physical nodes, each sequenced by its own machine and watched by its own alarms; see the README for its launch. `src/nighthawk/ship` is its launch pad, of one.

| Node | Physical nodes | What it does |
|---|---|---|
| `fc` | `fc1` | the flight computer: takes the launch command, runs the checks, sequences the flight |
| `fc_gnc` | `fc_gnc1` | navigation and control, a second program beside `fc1`, over shared memory |
| `pyro` | `pyro1` | lights the motor, on the NUCLEO-H755's M7 |
| `pyro_co` | `pyro_co1` | the arming interlock, on the M4 |
| `motor` | `motor1`, `motor2` | a fin controller each, two fins that face each other |
| `pad` | `pad1` | the ship's: holds the rocket down by its clamps until it is told to let go |

They share the company's blocks, `Cycle`, `Mux`, `Pid` and `BoardIdentity`, and `Board.h`, the interface to what every board is asked, its node ids, its `general` service and `TelemetryPeriod`.

The rocket's manifest gives each motor the axis it steers, the one place the two differ:

```yaml
# src/nighthawk/rocket/rocket_manifest.yaml
vehicle: rocket
nodes:
  - node: pyro
    name: pyro1
  - node: pyro_co
    name: pyro_co1
  - node: fc
    name: fc1
  - node: fc_gnc
    name: fc_gnc1
  - node: motor
    name: motor1
    overrides:
      FinDrive:
        Axis: fc1.fc_gnc1.ctrl.pitch
  - node: motor
    name: motor2
    overrides:
      FinDrive:
        Axis: fc1.fc_gnc1.ctrl.yaw
```

```yaml
# src/nighthawk/imports/node_id_enum.yaml
name: node_id
members:
  - pyro1
  - pyro_co1
  - relay1
  - prism1
  - fc1
  - fc_gnc1
  - motor1
  - motor2
  - pad1
```

```yaml
# src/nighthawk/svc/general_svc.yaml
services:
  - { name: general, address: 239.1.1.1, port: 9000, limit: show }

# src/nighthawk/rocket/svc/services_svc.yaml, in part
services:
  - { name: cmd_fc, address: 239.255.60.4, port: 47604 }
  - { name: fc1_to_pyro1, address: 239.255.61.1, port: 47611 }
  - { name: fc1_to_fc_gnc1, local: true }
  - { name: pyro1_to_pyro_co1, local: true }
```

`./build.sh` runs the generator on each manifest and then compiles, the Linux programs, every node on simulated boards, and the NUCLEO's apps:

```
build/control/ctrlgen src/nighthawk/rocket/rocket_manifest.yaml -o build/gen -n nighthawk
ctrlgen: nighthawk: vehicle rocket, 6 physical nodes, 103 files, 103 written, 0 removed
build/control/ctrlgen src/nighthawk/ship/ship_manifest.yaml -o build/gen -n nighthawk
ctrlgen: nighthawk: vehicle ship, 1 physical nodes, 26 files, 26 written, 0 removed
```

What it writes under `build/gen/nighthawk/rocket`, a folder for the namespace and one for the model's folder:

| Path | What |
|---|---|
| `<node>/<node>.h`, `<node>/<node>.cpp` | one physical node: its state, views, `Init` and `Dispatch` |
| `<node>/` | beside them, that node's machines, its tasks, and `Program.h` |
| `blocks/`, `nodes/<node>/blocks/` | a header per block definition, where its file sits, and `instances/` beside it |
| `nighthawk/` | the vehicle's own copy of what it takes from its company, laid out as the rest: `nighthawk/blocks/Pid_block.h` |
| `svc/`, `imports/`, `nodes/<node>/imports/` | a header per services, constants, types and enum file: its endpoints, values, typedefs or enum |
| `nodes/<node>/alarms/` | a header per alarms file: its block, the same for each node that runs it |
| `share/`, `nodes/<node>/telem/` | a header per share and telemetry: its frame's schema, hash, size and period, and the blocks that send and receive it |
| `nodes/<node>/sm/`, `nodes/<node>/commands/` | a header per machine and command set |
| `<node>/<machine>.dot`, `budget.txt` | a diagram per machine, the link budget |
| `<node>/node_graph.dot` | the node's data graph: its blocks, joined by the fields one writes and another reads |
| `<node>/node_state.txt`, `<node>/node_blocks.txt` | the node's fields with their types, and each block's inputs, state and outputs |
| `<node>/node_commands.txt` | the commands the node takes, each with its type, and the service they arrive on |
| `node_ids.txt` | every member of the `node_id` enum with its id, which the tools name a frame's sender by |
| `telemetry.txt` | every telemetry's schema hash with its name |

`Program.h` includes the node and names its tasks for the platform's `main`, which the Makefile tells the node's namespace as `CONTROL_NODE`:

```cpp
// build/gen/nighthawk/rocket/fc1/Program.h
#include "nighthawk/rocket/fc1/fc1.h"
#include <tuple>

namespace nighthawk::fc1
{
	using tasks_t = std::tuple<>;
}
```

The Linux build compiles every generated and hand-written source into one library and links `fc1` and `fc_gnc1`, `build/linux/nighthawk/rocket/<node>`; the `hootl` build links every node with its simulated boards, `build/hootl/nighthawk/<vehicle>/<node>`, which `./hootl.sh` runs. The NUCLEO's build links `pyro1`, `motor1`, `motor2` and the ship's `pad1` for the M7 and `pyro_co1` for the M4 from the same library, built for each core. The examples on the other pages come from a Falcon 9 model this repository no longer holds; what they show of the generated code is from before Control's v1.1.0, which names some of it otherwise.
