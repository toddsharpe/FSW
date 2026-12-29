# Console

## Overview

A node's console is what its program prints, sent to whatever listens as a file. The platform does it, not the model: `main` sends the text printed since the last frame after each of the node's cycles. `tools/files.py` writes each node's console to a file and prints it as it comes, and Prism shows it too: a page has what came since it was opened, and Prism keeps none.

The frame is a file stream: a file's name, an offset and the file's bytes from that offset. It is the frame for any file a node sends; the console is the one file there is today.

## Details

### What is sent

Everything the program prints on standard output, with `printf` or any other way: a machine's `trace`, `RET_IF_NOT`'s errors, a block's own prints. It still reaches standard output, whole.

- On Linux `Platform::Init` replaces `stdout` with a stream that writes to the program's standard output and to the console. What goes to stderr is not in it.
- On the NUCLEO's M7, `_write` gives the text to RTT, which a debug probe reads, and to the console, in the bootloader and the app alike. The bootrom has no network, so what it prints goes to RTT and waits in RAM for the next program to send.
- The M4 has no network either. The M7 takes what `pyro_co1` prints, a line at a time, and prints it among its own, so it reaches the ground in `pyro1`'s console.

The console holds 4096 bytes until a frame takes them. What is printed while it is full is on standard output alone, and is not counted. A cycle carries at most a frame's 1400 bytes less its 64-byte header.

A node on the NUCLEO's M7 that faults or fails its start stops, but goes on sending its console, so the ground reads why, until the watchdog restarts the board 10 s later.

Text leaves the console only when the socket takes its frame; what it refuses is tried again the next cycle. A board waits up to 3 s for its Ethernet's link as it starts, so what it prints before then is held and goes out once the link is up. Nothing watches the link after that: what is printed with the cable out is sent and lost.

### Where it goes

The Makefiles name the service as `CONSOLE`, `general` unless given, one of the vehicle's services: `make -C src/platform/linux CONSOLE=general`. No node takes a share or its commands on that service, since each console frame would count there as rejected. The frames are not in ctrlgen's link budget.

### A file stream frame

The header is 64 bytes, all integers little-endian and each on a multiple of its own size. Its first 20 bytes are the ones every frame starts with, see [Telemetry](Telemetry.md), and the header is a C struct, `Platform::NetConsole::file_header_t` in `src/platform/NetConsole.h`.

| Offset | Bytes | Content |
|---|---|---|
| 0 | 4 | the magic, `NMP1` |
| 4 | 2 | the frame's type, 4 for a file stream |
| 6 | 2 | the sending node's id |
| 8 | 8 | the sender's timestamp, the node's `cycle.time` |
| 16 | 4 | the vehicle's serial |
| 20 | 28 | the file's name, padded with zeros; a name of 28 bytes has no zero after it |
| 48 | 8 | where in the file the frame's bytes start |
| 56 | 8 | the file's length as of this frame |
| 64 | | the file's bytes from that offset, to the frame's end |

A frame has no sequence number. Its offset says where its bytes go, so frames may come in any order, and a lost one leaves a hole whose place and size the next frame shows. A cycle with nothing printed sends no frame, and nothing is sent twice.

## Implementation

`main`, on both platforms, after the node's `Dispatch`:

```cpp
Platform::NetConsole::Send(Platform::GetNodeId(), CONTROL_NODE::Node::state.cycle.time);
```

`tools/files.py` joins the service and writes each file it hears under a folder for its node, each frame's bytes at its offset. It names a node's folder from `node_ids.txt`, as `tools/decode.py` names a sender. A console it also prints, line by line, after the node's name:

```
$ python3 tools/files.py --out logs --seconds 20 &
listening on 239.1.1.1:9000, writing under logs
$ ./hootl.sh --launch
pyro1: igniter fired
logs/pyro1/console: 129 bytes of 129
```

- A frame that is lost leaves a hole, which reads as zeros. The console's print says how many bytes are missing where they would have been, and on leaving the tool says how much of each file it holds and which bytes it lacks.
- A frame that comes late is written at its offset and not printed.
- A file whose length is shorter in a later frame started over, as a console does when its node starts again, and is written afresh. So did one whose frame is stamped over 0.1 s before the last, as when a board resets and its clock starts from zero.
- A frame is refused when its name is one no folder may hold, such as one with a `/` in it, or when its bytes run past the length it gives.
- `--node` keeps to one node's files, and `--group` and `--port` name another service.
