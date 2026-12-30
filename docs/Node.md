# Node

## Overview

A node is one program with one cycle. Its file names the command set it takes and lists the shares it takes, the blocks it runs, in order, and the shares and telemetry it sends. From those `ctrlgen` generates one struct that holds the node's state, the views that wire each block to that state, an `Init` and a `Dispatch`. A node may also own tasks, which are extra dispatches that run beside it.

## Details

### The node file

| Key | Meaning |
|---|---|
| `name` | the node's kind, which is also its file's name |
| `imports` | the constants, types and enums it uses |
| `cycle` | its `period`, the cycle's length in nanoseconds, a number or a constant it imports, and `spin`, true to spin until each cycle starts; the node sleeps when `spin` is left out |
| `commands` | the one command set it takes, by name, see [Commanding](Commanding.md); every node takes exactly one |
| `tasks` | the tasks it owns |
| `enums` | enums of its own, named `<node>.<Enum>` elsewhere |
| `share_rx` | the shares it takes, each `{ node: <peer>, share: <name> }` |
| `dispatch` | its blocks, in the order they run |
| `share_tx` | the shares it sends, each `{ node: <peer>, share: <name> }` |
| `telemetry` | the telemetry it sends, each by name |

### The cycle

Every cycle runs in one order, whatever order the file writes its keys in:

1. `Cycle`, which waits for the cycle to start and writes its time.
2. Its `commands`, see [Commanding](Commanding.md).
3. Each share under `share_rx`, see [Share](Share.md).
4. Each block of the `dispatch`.
5. Each share under `share_tx`.
6. Each telemetry under `telemetry`, see [Telemetry](Telemetry.md).

So a block reads the commands and the shares its node took this cycle, and a frame carries what its node wrote this cycle.

### The dispatch

Each entry is one block, and each runs where it stands.

| Entry | Block |
|---|---|
| `block: <Name>` | a hand-written block, see [Blocks](Blocks.md) |
| `alarms: <name>` | evaluates the node's alarms, see [Alarms](Alarms.md) |
| `machine: <name>` | runs a state machine, see [State machine](StateMachine.md) |

The rocket keeps one order in every node: alarms, the machine, its other blocks. The generator does not enforce the order. A share, a telemetry, `commands` or `Cycle` listed in a dispatch is an error.

### Fields

A node's state is the set of fields its blocks write. Each field has exactly one writer. A block reads a field by name, and reads whatever is there: a field written earlier in the dispatch holds this cycle's value, and one written later holds last cycle's. A hand-written block that reads a later field must say so with `prev: true`, so the delay is never an accident.

All fields start at zero.

### The cycle's time

`Cycle` is a hand-written block of the vehicle's, `blocks/Cycle_block.yaml`, and every node runs it first without its dispatch listing it. Its `Run` waits for the next period boundary and writes `cycle.time`. The node's `cycle` key gives the block its two params, so the block must have both: `period` is its `Period`, and `spin` is its `Spin`, which is false when the key leaves it out. A node that spins holds its core in a busy wait until the cycle starts, and one that sleeps gives the core up until then:

```yaml
cycle:
  period: 10_000_000 # 100Hz
  spin: true
```

A manifest's `overrides` can make one physical node of a kind spin, as `overrides: { Cycle: { Spin: true } }`. The built-in blocks read `cycle.time` to decide when a frame is due and when one is stale, through an input of their own named `cycle_time`. A vehicle whose `Cycle` writes no `cycle.time` fails the build when a block needs it.

### Init and Dispatch

- `Init` calls every block's `Init` in the cycle's order and returns false at the first one that fails.
- `Dispatch` calls every block's `Run` in the cycle's order. One call is one cycle.

A block reaches the node's state only through its two views, `Inputs` and `Outputs`, which hold references to exactly the fields it was bound to.

A node's state is one static object, and its views are one constant bound to it as the node compiles. So the views take no memory a program writes, and no code runs to bind them: on a microcontroller they sit in flash.

### Tasks

A task is a second dispatch that belongs to a node, with its own period and its own state.

- It is listed in the node's `tasks:` and its file sits in `nodes/<node>/task/`.
- Its file lists `share_rx`, `dispatch` and `share_tx` as a node's does, and it runs them in that order.
- It exchanges fields with its node only through shares, over shared memory.
- It takes no commands and sends no telemetry.
- It has no console of its own. What it prints goes through its node's program's.
- It is given no `Cycle` block. On Linux the platform's `main` runs each task once after its node's cycle, whatever the task's own `period`, and the task takes `cycle.time` from its node through a share.

The rocket in `src/nighthawk/rocket` has none: its guidance is a node of its own, `fc_gnc1`, a second program beside `fc1` on the flight computer, which it reaches through shared memory.

## Implementation

The pyro board's node file:

```yaml
# src/nighthawk/rocket/nodes/pyro/pyro_node.yaml
name: pyro
imports:
  - pyro_const
cycle:
  period: Period
commands: pyro_commands
share_rx:
  - { node: fc1, share: fc_to_pyro }
  - { node: pyro_co1, share: pyro_co_to_pyro }
dispatch:
  - block: BoardIdentity
  - alarms: pyro_alarms
  - machine: seq
  - block: Igniter
    bind:
      Arm: pyro_co1.interlock.arm
      Fire: seq.fire
share_tx:
  - { node: pyro_co1, share: pyro_to_pyro_co }
  - { node: fc1, share: pyro_to_fc }
telemetry:
  - pyro_telemetry
```

The node it generates for `pyro1`, `build/gen/nighthawk/rocket/pyro1/pyro1.h`. Dotted field names become nested structs:

```cpp
namespace nighthawk::pyro1
{
	inline constexpr Control::nano_t PERIOD = 10000000;

	struct State
	{
		// ...
		struct cycle_t
		{
			// ...
			int64_t time;
			// ...
		} cycle;
		// ...
		struct seq_t
		{
			// ...
			seq_state_t current_state;
			bool fire;
			bool fire_ctrl;
			// ...
		} seq;
		struct supply_t
		{
			float voltage;
			float voltage_ctrl;
			// ...
		} supply;
	};

	struct Views
	{
		Cycle::Inputs Cycle_in;
		Cycle::Outputs Cycle_out;
		// ...
		pyro_commands::Inputs Commands_in;
		pyro_commands::Outputs Commands_out;
		// ...
		Igniter::Inputs Igniter_in;
		Igniter::Outputs Igniter_out;
		// ...
	};

	struct Node
	{
		static State state;

		static const Views views;

		static bool Init();

		static void Dispatch();
	};
}
```

The state and the views are defined in `pyro1.cpp`. Each line of the views is one block's binds; `Igniter_in` reads the two fields the node file binds to `Arm` and `Fire`:

```cpp
constinit State Node::state{};

constinit const Views Node::views =
{
	// ...
	.Igniter_in{ state.pyro_co1.interlock.arm, state.seq.fire },
	.Igniter_out{ { state.igniter.continuity_ctrl, state.igniter.fired_ctrl }, { state.supply.voltage_ctrl } },
	// ...
};
```

`Init` and `Dispatch` follow the cycle's order. A `Mux` call follows each block whose outputs an operator may override, described in [Commanding](Commanding.md); most are left out here:

```cpp
bool Node::Init()
{
	RET_IF_NOT((Cycle::Init<Cycle::Params{ 10000000LL, false }>(views.Cycle_in, views.Cycle_out)), false);
	// ...
	RET_IF_NOT((pyro_commands::Init<pyro_commands::Params{ 34 }>(views.Commands_in, views.Commands_out)), false);
	// ...
	return true;
}

void Node::Dispatch()
{
	Cycle::Run<Cycle::Params{ 10000000LL, false }>(views.Cycle_in, views.Cycle_out);
	// ...
	pyro_commands::Run<pyro_commands::Params{ 34 }>(views.Commands_in, views.Commands_out);
	fc_to_pyro::Rx::Run<fc_to_pyro::Rx::Params{ fc1_to_pyro1 }>(views.Rx_fc1_fc_to_pyro_in, views.Rx_fc1_fc_to_pyro_out);
	// ...
	BoardIdentity::Run(views.BoardIdentity_in, views.BoardIdentity_out);
	pyro_alarms::Run(views.pyro_alarms_in, views.pyro_alarms_out);
	// ...
	seq::Run(views.seq_in, views.seq_out);
	Mux::Run<bool>(views.seq_arm_mux_in, views.seq_arm_mux_out);
	Mux::Run<bool>(views.seq_fire_mux_in, views.seq_fire_mux_out);
	Igniter::Run(views.Igniter_in, views.Igniter_out);
	// ...
	pyro_to_fc::Tx::Run<pyro_to_fc::Tx::Params{ pyro1_to_fc1 }>(views.Tx_fc1_pyro_to_fc_in, views.Tx_fc1_pyro_to_fc_out);
	pyro_telemetry::Tx::Run(views.Tx_pyro_telemetry_in, views.Tx_pyro_telemetry_out);
}
```

A share, a telemetry and an alarms file are not generated for each node. Each file renders once, to a header every node that runs it includes, which holds the frame and names the runtime's block for it, and the node's code gives the block what only a node knows: its own id to what it sends, and to a share the sender's id and the service. See [Share](Share.md) and [Telemetry](Telemetry.md). An alarms file renders once the same way, its limits in it, see [Alarms](Alarms.md). The commands block is generated for each physical node, in the node's own folder, `pyro1/pyro_commands.h`, with an output for every command that node takes. See [Commanding](Commanding.md).

The generator also writes what the node is made of, beside its code: `build/gen/nighthawk/rocket/pyro1/node_graph.dot`, its blocks joined by the fields one writes and another reads, `node_state.txt`, every field with its type, `node_blocks.txt`, each block's inputs, state and outputs, and `node_commands.txt`, each command it takes with its type.
