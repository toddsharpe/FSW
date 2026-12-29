#!/bin/bash
#
# Runs a nighthawk board's programs for the STM32H755 on Synth, the emulator of its chip, until Ctrl-C: the bootrom, the bootloader, and its node's app: pyro1 with pyro_co1 on the M4, or with --node the rocket's motor1 or motor2, or the ship's pad1.
#
# Usage: ./synth.sh [synth's options], as ./synth.sh --node pyro1 --time 10; ./synth.sh --help lists them
#
# Its Ethernet is on the loopback, where the rest of the rocket flies with it: ./hootl.sh --launch fc1 fc_gnc1 motor1 motor2
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
synth="$root/build/tools/synth/synth"
images="$root/build/stm32h7/nighthawk/rocket"
if [[ " $*" =~ " --node"[\ =]([a-z0-9_]+) ]]; then
	app=("$root"/build/stm32h7/nighthawk/*/"${BASH_REMATCH[1]}.img")
	[ ! -f "${app[0]}" ] || images="$(dirname "${app[0]}")"
fi

if [ ! -x "$synth" ]; then
	echo "no $synth; run tools/publish.sh" >&2
	exit 1
fi
if [ ! -f "$images/bootrom.elf" ]; then
	echo "no $images/bootrom.elf; run ./build.sh" >&2
	exit 1
fi
exec "$synth" --boot "$images" "$@"
