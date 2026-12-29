#!/bin/bash
#
# Runs the nighthawk rocket and the ship it stands on, pad1, with their hardware out of the loop: every node on the simulated boards of src/platform/hootl, each its own program from its vehicle's folder in build/hootl/nighthawk, until Ctrl-C; each line a node prints starts with its name.
#
# Usage: ./hootl.sh [--board [address]] [--launch] [node...]
#
# Every node runs here by default, over the loopback. With --board, pyro1 and pyro_co1 run on the NUCLEO-H755 instead, and fc1, fc_gnc1, motor1, motor2 and pad1 reach it through the interface that has this computer's address on the bench, 10.248.0.1 unless another is given: it is both their --interfaces and their --dst_if.
#
# Nodes named run alone, as ./hootl.sh --board motor2 to start one again; the others are left as they are. ./hootl.sh fc1 fc_gnc1 motor1 motor2 leaves the pyro board's two to ./synth.sh.
#
# With --launch, fc1 is sent cmd.launch=true once the nodes are up; without it, launch as an operator would, with CmdCli or with tools/command.py fc1 cmd.launch=true.

set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exe="$root/build/hootl/nighthawk"
nodes=(pyro1 pyro_co1 fc1 fc_gnc1 motor1 motor2 pad1)
launch=false
board=
chosen=()

while [ $# -gt 0 ]; do
	case "$1" in
		--board)
			nodes=(fc1 fc_gnc1 motor1 motor2 pad1)
			board=10.248.0.1
			if [ $# -gt 1 ] && [[ "$2" =~ ^[0-9]+(\.[0-9]+){3}$ ]]; then
				board="$2"
				shift
			fi
			;;
		--launch)
			launch=true
			;;
		-*)
			echo "usage: $0 [--board [address]] [--launch] [node...]" >&2
			exit 2
			;;
		*)
			chosen+=("$1")
			;;
	esac
	shift
done

if [ ${#chosen[@]} -gt 0 ]; then
	nodes=("${chosen[@]}")
fi

programs=()
for node in "${nodes[@]}"; do
	program=("$exe"/*/"$node")
	if [ ! -x "${program[0]}" ]; then
		echo "no $node in $exe; run ./build.sh" >&2
		exit 1
	fi
	programs+=("${program[0]}")
done

joins=()
sends=()
if [ -n "$board" ]; then
	bench="$(ip -o -4 addr show to "$board/32" | awk '{ print $2; exit }')"
	if [ -z "$bench" ]; then
		echo "no interface here has $board, the bench's address; give --board the one it has" >&2
		exit 1
	fi
	joins=(--interfaces "$bench")
	sends=(--dst_if "$bench")
fi

pids=()
stop() {
	[ ${#pids[@]} -eq 0 ] || kill "${pids[@]}" 2>/dev/null || true
	wait 2>/dev/null || true
}
trap stop EXIT
trap 'exit 130' INT TERM

for i in "${!nodes[@]}"; do
	"${programs[i]}" "${joins[@]}" "${sends[@]}" > >(sed -u "s/^/${nodes[i]} | /") 2>&1 &
	pids+=($!)
done

if $launch; then
	sleep 2
	python3 "$root/tools/command.py" "${sends[@]}" fc1 cmd.launch=true
fi
wait "${pids[@]}"
