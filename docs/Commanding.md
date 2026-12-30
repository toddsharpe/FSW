# Commanding

## Overview

An operator changes a node's fields by sending commands, one field per frame. Every node takes exactly one command set: the set says which fields of its own the node takes, and the node's file names it under `commands`. The block that takes them also carries the operator's overrides, with nothing more to write: every value a block or a state machine produces on a node can be replaced by a value the operator sends.

## Details

### The command set

The file is `nodes/<node>/commands/<node>_commands.yaml`. Its name ends in `_commands` and is the file's name.

| Key | Meaning |
|---|---|
| `name` | the set's name |
| `service` | the service its frames arrive on |
| `commands` | the fields a command may set, each a name and one scalar type; left out when the node takes none of its own |

A node's file names its one command set, as `commands: <node>_commands`, a key beside its dispatch and never a block in it. A node whose file names none fails the build. Each cycle the node takes its commands right after its `Cycle` block and before its shares, so every block reads what the operator sent by then. A task names none.

### A command frame

A command is 40 bytes, all integers little-endian. Its first 20 bytes are the ones every frame starts with, see [Telemetry](Telemetry.md), and the whole frame is a C struct, `Control::command_frame_t` in `ctrl_rt/Commanding.h`.

| Offset | Bytes | Content |
|---|---|---|
| 0 | 4 | the magic, `NMP1` |
| 4 | 2 | the frame's type, 2 for a command |
| 6 | 2 | the id of the physical node it is for |
| 8 | 8 | the sender's timestamp |
| 16 | 4 | the vehicle's serial |
| 20 | 2 | the sender's sequence number |
| 22 | 1 | the value's type code |
| 23 | 1 | reserved, zero |
| 24 | 8 | the hash of the field's name: the first eight bytes of its MD5 |
| 32 | 8 | the value |

A node checks neither the serial nor the sequence number yet.

### What the block does each cycle

1. It reads the frames that wait on its service, up to one for every command of every node on that service. Its socket holds as many, so a burst that sets each command once arrives whole; a longer one is cut short without a count.
2. A frame that is not a command adds one to `commands.rx_rejected`.
3. A command for another node is ignored. Nodes of one kind share a service, so each sees the others' commands.
4. A command whose hash is one of the node's fields, and whose type code is that field's, sets the field and adds one to `commands.rx_valid`. An enum's value must also be one of its members.
5. Any other command adds one to `commands.rx_invalid`.

A command sets its field once. The field keeps that value until another command changes it.

### Operator overrides

On a node, each overridable field `X` becomes four fields and two commands:

| Field | Written by | Meaning |
|---|---|---|
| `X_ctrl` | the block or machine | what it computed |
| `X_override` | a command | whether the operator's value is used |
| `X_operator` | a command | the operator's value |
| `X` | a `Mux` block | what every reader sees |

A `Mux` block runs right after the writer, every cycle, and sets `X` to `X_operator` while `X_override` is true and to `X_ctrl` otherwise. The writer itself does not change: it writes its output as before, and the generator points that output at `X_ctrl`.

What is overridable:

- every scalar output of a hand-written block;
- every output a state machine declares;
- every number an alarm compares against, see [Alarms](Alarms.md).

What is not: arrays, a block's state, a machine's own state such as `current_state`, and received fields. An alarm is not overridable either; it has an inhibit command and a reset command instead.

`Mux` is a block of the model, not of the generator: `blocks/Mux_block.yaml` and `blocks/Mux.cpp`. A node with overridable fields and no such block fails the build.

A telemetry carries only what its file lists. With `X_override` beside `X`, a listener can tell a computed value from an overridden one; `X_ctrl` and `X_operator` say what each would be.

A task takes no commands, so its fields get no overrides.

## Implementation

The pad takes one command of its own, which releases its clamps:

```yaml
# src/nighthawk/ship/nodes/pad/commands/pad_commands.yaml
name: pad_commands
imports:
  - services_svc
service: cmd_pad
commands:
  - { name: cmd.release, type: bool }
```

```yaml
# src/nighthawk/ship/nodes/pad/pad_node.yaml
commands: pad_commands
```

The generator writes a commands block for each physical node, a header in the node's own folder. Every command the node takes is an output of that block: the set's own, each override's two halves, and each alarm's inhibit and reset. Each is a reference to its field, with the field's type:

```cpp
// build/gen/nighthawk/ship/pad1/pad_commands.h
struct Outputs
{
	struct alarm_t
	{
		int64_t& late_cycle_1_value2_operator;
		bool& late_cycle_1_value2_override;
		bool& late_cycle_inhibit;
		bool& late_cycle_reset;
	} alarm;
	// ...
	struct cmd_t
	{
		bool& release;
	} cmd;
	// ...
	struct hold_t
	{
		bool& release_operator;
		bool& release_override;
	} hold;
	uint16_t& node_id;
	uint32_t& rx_invalid;
	uint32_t& rx_rejected;
	uint32_t& rx_valid;
};
```

One `switch` on the frame's hash finds the command, with a `case` for each. `Hash` holds each command's hash under its name:

```cpp
inline bool Take(const Control::command_frame_t& command, const Outputs& out)
{
	switch (command.hash)
	{
		case Hash::cmd::release:
			return Control::TakeCommand(command, out.cmd.release);
		case Hash::alarm::late_cycle_inhibit:
			return Control::TakeCommand(command, out.alarm.late_cycle_inhibit);
		// ...
		case Hash::hold::release_override:
			return Control::TakeCommand(command, out.hold.release_override);
		case Hash::hold::release_operator:
			return Control::TakeCommand(command, out.hold.release_operator);
		// ...
		default:
			return false;
	}
}
```

`TakeCommand`, in `ctrl_rt/Commanding.h`, sets the field when the frame's type code is the field's. A float that is NaN or infinite is refused. For an enum the `case` also gives the end of its members, so an ordinal past them is refused.

The block's `Run` reads the frames and counts them:

```cpp
template <Params param>
inline void Run(const Inputs&, const Outputs& out)
{
	for (size_t i = 0; i < param.Frames; i++)
	{
		Control::command_frame_t command;
		const Control::command_read_e read = Control::ReadCommand(udp<param>, command);
		if (read == Control::command_read_e::None)
			break;
		if (read == Control::command_read_e::Rejected)
		{
			out.rx_rejected++;
			continue;
		}

		if (command.node != out.node_id)
			continue;

		if (Take(command, out))
			out.rx_valid++;
		else
			out.rx_invalid++;
	}
}
```

Its `Init` asks the platform for the node's id and opens the socket. The node gives it one param, the frames a cycle may take, one for each command on the service:

```cpp
// build/gen/nighthawk/ship/pad1/pad1.cpp
pad_commands::Run<pad_commands::Params{ 17 }>(views.Commands_in, views.Commands_out);
```

A field whose commands would have the name of one of the block's own outputs, `node_id`, `rx_valid`, `rx_invalid` or `rx_rejected`, fails the build.

A command set renders alone as one header, its block whole, as `ctrlgen` prints when given the file. Alone it has only the set's own commands, since the others come from the node.

The pad's machine declares the output `release`. In the node's state it is four fields:

```cpp
struct hold_t
{
	// ...
	bool release;
	bool release_ctrl;
	bool release_operator;
	bool release_override;
	// ...
} hold;
```

The node wires the machine to `release_ctrl` and a `Mux` to all four, and runs the `Mux` right after the machine:

```cpp
// build/gen/nighthawk/ship/pad1/pad1.cpp
.hold_out{ state.hold.current_state, /* ... */ state.hold.release_ctrl, state.hold.state_entry_time },
.hold_release_mux_in{ state.hold.release_override, state.hold.release_ctrl, state.hold.release_operator },
.hold_release_mux_out{ state.hold.release },

hold::Run(views.hold_in, views.hold_out);
Mux::Run<bool>(views.hold_release_mux_in, views.hold_release_mux_out);
Clamps::Run(views.Clamps_in, views.Clamps_out);
```

The `Mux` block itself:

```yaml
# src/nighthawk/blocks/Mux_block.yaml
name: Mux
types:
  - T
inputs:
  - { name: Value1, type: T }
  - { name: Value2, type: T }
  - { name: Select, type: bool }
outputs:
  - { name: Value, type: T }
```

```cpp
// src/nighthawk/blocks/Mux.cpp
template <typename T>
void nighthawk::Mux::Run(const Inputs<T>& in, const Outputs<T>& out)
{
	out.Value = in.Select ? in.Value2 : in.Value1;
}
```

A sender packs a command from the hash of its name and a value of its type:

```cpp
Control::command_frame_t command;
Control::PackCommand(command, node, nighthawk::pad1::pad_commands::Hash::cmd::release, true, now);
udp.Write(reinterpret_cast<const uint8_t*>(&command), sizeof(command));
```

The generator lists each node's commands beside its code, in `node_commands.txt`: the commands service with its address, then each command with its type, and an enum's members after it:

```
// build/gen/nighthawk/ship/pad1/node_commands.txt
cmd_pad 239.255.60.7:47607
cmd.release                         bool
alarm.late_cycle_inhibit            bool
alarm.late_cycle_reset              bool
```

`tools/command.py` sends the same frame from a shell. It reads the service and each command's type from that listing and the node's id from `node_ids.txt` beside the nodes' folders, and checks every command of a call before it sends the first, so a call with a mistake in it sends nothing:

```
$ python3 tools/command.py pad1 cmd.release=true
pad1: cmd.release = True (bool) -> 239.255.60.7:47607
$ python3 tools/command.py pad1 hold.release_operator=false hold.release_override=true
pad1: hold.release_operator = False (bool) -> 239.255.60.7:47607
pad1: hold.release_override = True (bool) -> 239.255.60.7:47607
```

The second call keeps the clamps closed whatever the machine asks for.

Prism's page sends them too, from its Command column: a node, a command, its type and its value. It reads no listing. It suggests what the node's telemetry names, `cmd.` fields, each override's two halves, and the inhibit and reset of each alarm, and any other command is typed in with its type. Where each node takes its commands is in `gsw/Common/Services.cs`, a copy of the model's services, to be changed with them. The page has no login, so whoever can open it can send commands. No node answers a command: its `commands.rx_valid` counts those it took, and `commands.rx_invalid` those it did not.
