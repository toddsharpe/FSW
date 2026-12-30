# Alarms

## Overview

An alarm is a named bool that is true while a set of conditions holds. A node lists its alarms in one file and one `alarms` block in its dispatch. Each alarm can be inhibited by the operator, latches a flag when it trips until the operator resets it, and lets the operator change the limits it compares against. Each condition names the type it compares, so the file renders to one header of its own, the same for every node that runs it.

## Details

### The alarm file

The file is `nodes/<node>/alarms/<node>_alarms.yaml`. Its name ends in `_alarms` and is the file's name. The node lists `- alarms: <name>` in its dispatch, before its state machine, so the machine can act on an alarm in the same cycle.

`imports` names the files that declare the constants and types it uses, as any file's does. A constant it does not import is an error, and so is the name `period`: a limit that follows the node's period takes the constant the node's cycle takes, as `Period / 2` with `Period` in `nodes/<node>/imports/<node>_const.yaml`.

Each entry of `alarms:` has a `name` and its conditions:

- `when_all` holds when every condition is active;
- `when_1` holds when any one is.

An alarm takes exactly one of the two.

### A condition

```yaml
- { T: f32, value1: nav.rate, op: gt, value2: TumbleRate, persistence: 10 }
```

| Key | Meaning |
|---|---|
| `T` | the type both values are: `bool`, `u8` to `u64`, `i8` to `i64`, `f32`, `f64`, a typedef or an enum |
| `value1`, `value2` | the two things compared |
| `op` | `gt`, `gte`, `lt`, `lte`, `eq` or `ne` |
| `persistence` | how many cycles in a row the comparison must be true before the condition is active; 1 or more |

Each value is a channel or a value, and one of the two is a channel. A value is a number, `true` or `false`, a member of `T`'s enum, a constant the file imports, or arithmetic on them, and it must fit `T`. A plain name that is none of these is a channel: a field of the node that runs the alarms, of type `T`, which the vehicle's build checks. A typedef and the type it names are one type here. A bool or an enum compares only by `eq` or `ne`.

An enum of the node's own, or of one of its machines, is named as it is, `seq_state`. Another node's is `<node>.<enum>`, and the file imports that node's file.

### What each alarm gives the node

For an alarm named `falling`:

| Field | Operator can command it | Meaning |
|---|---|---|
| `alarm.falling` | no | the alarm |
| `alarm.falling_inhibit` | yes | while true, the alarm is held false |
| `alarm.falling_reset` | yes | clears the latch on the cycle it goes from false to true |
| `alarm.falling_alarmed` | no | the latch: true once the alarm is true, until a reset |
| `alarm.falling_reset_previous` | no | the reset as the cycle before found it, which is how the block sees it go true |
| `alarm.falling_<n>_count` | no | condition `n`'s run of true cycles, when its persistence is over 1 |
| `alarm.falling_<n>_value<1 or 2>` | by override | the number condition `n` compares against, when it is not a channel |

Conditions are numbered from 1. A number's field is named for the condition and for the side it was written on, so a constant written as `value2` in the first condition is `alarm.falling_1_value2`. A bool or an enum's member gets no field: it is compared as it is written.

Each field has one writer. The operator's commands write the inhibit and the reset, which the block only reads; the block writes the alarm, its latch and its counts, which no command reaches. The block writes a number too, and the operator overrides it as any block's output.

A task takes no commands, so it has no operator: its alarms' inhibit and reset are each a constant false, so a latch stays set, and each number is a field that `Init` sets and nothing else writes.

### Each cycle

For each alarm, in the order listed:

1. Each condition with a persistence over 1 updates its count: one more while its comparison is true, and zero as soon as it is false.
2. The alarm is set: not inhibited, and all (or any) of its conditions active. A condition is active when its comparison is true, or when its count has reached its persistence.
3. The latch is cleared if the reset is true and was false the cycle before, and set if the alarm is true.

Five consequences:

- An inhibited alarm does not latch.
- Counts keep running while an alarm is inhibited, so it returns at once when the inhibit is lifted.
- A reset works on its rising edge only. One left true clears the latch once, and the latch sets again the next time the alarm is true.
- To reset again, the operator commands the reset false and then true.
- A reset that goes true while the alarm is still true does nothing, and is spent: the latch stays set until a later reset.

A channel written later in the dispatch is read as last cycle's value.

### Changing a limit while the node runs

A number a condition compares against starts as the file writes it, and is overridable like any block output, see [Commanding](Commanding.md): `alarm.falling_1_value2_operator` and `alarm.falling_1_value2_override` set it, and the override given back brings the file's number back. Set the `_operator` before the `_override`, since it starts at 0. The change takes effect one cycle after the command arrives.

A telemetry shows a limit by listing its field, as `pyro1`'s does for its `voltage` alarm, below, and the motors' for `overcurrent`. Both list its `_ctrl`, `_operator` and `_override` too. The manifest cannot give one node a limit of its own.

### One header

The file renders to one header at its own place, `build/gen/<namespace>/nodes/<node>/alarms/<node>_alarms.h`, in its node's namespace, the same whichever physical node runs it. `ctrlgen` renders it alone too, byte for byte the vehicle's, reading the file, its imports, and of its node only the node's file and machines, for an enum they declare:

```
build/control/ctrlgen src_falcon/nodes/afts/alarms/afts_alarms.yaml -n falcon
```

The header holds the block whole: the constants its conditions name, its views, `Init` and `Run`.

## Implementation

The voltage of `pyro1`'s supply, which `PyroBoard::Read` gives and the `Igniter` block writes as `supply.voltage`. Its limits are constants:

```yaml
# src/nighthawk/rocket/nodes/pyro/imports/hw_const.yaml
constants:
  supply_voltage_min: 11.0
  supply_voltage_max: 13.0
```

```yaml
# src/nighthawk/rocket/nodes/pyro/alarms/pyro_alarms.yaml
  - name: voltage
    when_1:
      - { T: f32, value1: supply.voltage, op: lt, value2: supply_voltage_min, persistence: 10 }
      - { T: f32, value1: supply.voltage, op: gt, value2: supply_voltage_max, persistence: 10 }
```

Its part of the block, `build/gen/nighthawk/rocket/nodes/pyro/alarms/pyro_alarms.h`. `Init` sets the limits, and `Run` compares against their fields, which the operator may have overridden:

```cpp
inline constexpr float supply_voltage_max = 13.0f;
inline constexpr float supply_voltage_min = 11.0f;

inline bool Init(const Inputs&, const Outputs& out)
{
	out.alarm.voltage_1_value2 = supply_voltage_min;
	out.alarm.voltage_2_value2 = supply_voltage_max;
	// ...
	return true;
}

inline void Run(const Inputs& in, const Outputs& out)
{
	// ...
	/*
	 * voltage: alarmed while any one of its conditions holds, unless inhibited
	 */
	// 1: supply.voltage < supply_voltage_min, for 10 cycles
	out.alarm.voltage_1_count = Control::Alarm::Count(in.supply.voltage < in.alarm.voltage_1_value2, out.alarm.voltage_1_count);
	// 2: supply.voltage > supply_voltage_max, for 10 cycles
	out.alarm.voltage_2_count = Control::Alarm::Count(in.supply.voltage > in.alarm.voltage_2_value2, out.alarm.voltage_2_count);
	out.alarm.voltage = !in.alarm.voltage_inhibit && (out.alarm.voltage_1_count >= 10u || out.alarm.voltage_2_count >= 10u);
	Control::Alarm::Latch(out.alarm.voltage, in.alarm.voltage_reset, out.alarm.voltage_reset_previous, out.alarm.voltage_alarmed);
	// ...
}
```

Counting and latching are the runtime's, `Control::Alarm` in `ctrl_rt/Alarms.h`:

```cpp
static uint32_t Count(const bool held, const uint32_t count)
{
	return held ? (count == UINT32_MAX ? count : count + 1u) : 0u;
}

static void Latch(const bool alarm, const bool reset, bool& previous, bool& alarmed)
{
	alarmed = alarm || (alarmed && (!reset || previous));
	previous = reset;
}
```

The simulated supply is always 12 V, inside both. This lowers the upper limit past it, which trips the alarm, then gives the limit back and clears the latch:

```
python3 tools/command.py pyro1 alarm.voltage_2_value2_operator=11.5 alarm.voltage_2_value2_override=true
python3 tools/command.py pyro1 alarm.voltage_2_value2_override=false
python3 tools/command.py pyro1 alarm.voltage_reset=false alarm.voltage_reset=true
```

Anything else in the node can use an alarm by its field, as `pyro1`'s machine does its links':

```yaml
# src/nighthawk/rocket/nodes/pyro/sm/seq_sm.yaml
  - name: lost
    command: SAFE
    when_1:
      - alarm.fc_link == true
      - alarm.co_link == true
```
