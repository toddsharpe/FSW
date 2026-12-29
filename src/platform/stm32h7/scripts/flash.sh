#!/usr/bin/env bash
#
# Writes a board's flash over its ST-LINK and starts it: the app alone, or the whole boot chain, which is the bootrom, the bootloader in all three slots and the app.
#
#   flash.sh <app.img> [<bootrom.bin> <bootloader.img>]
#
# Writing the bootrom erases its sector, and the trust log in it: the board then takes both the test key and the prod key again.
set -euo pipefail

if [ $# -ne 1 ] && [ $# -ne 3 ]; then
	echo "usage: $0 <app.img> [<bootrom.bin> <bootloader.img>]" >&2
	exit 2
fi
for image in "$@"; do
	if [ ! -f "$image" ]; then
		echo "$image: no such image" >&2
		exit 2
	fi
done

cli=${STM32_PROGRAMMER_CLI:-$(command -v STM32_Programmer_CLI || echo /opt/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI)}
connect=(-c port=SWD mode=UR)

bytes=$("$cli" "${connect[@]}" -ob displ | sed 's/\x1b\[[0-9;]*m//g')
bcm4=$(awk '$1 == "BCM4" { print $3; exit }' <<< "$bytes")
bcm7=$(awk '$1 == "BCM7" { print $3; exit }' <<< "$bytes")
if [ -z "$bcm4" ] || [ -z "$bcm7" ]; then
	echo "could not read BCM4 and BCM7 from the option bytes" >&2
	exit 1
fi

if [ "$bcm4" != "0x0" ] || [ "$bcm7" != "0x1" ]; then
	echo "option bytes: BCM4=$bcm4 BCM7=$bcm7, setting BCM4=0 BCM7=1 so the M7 boots and the M4 waits for it"
	"$cli" "${connect[@]}" -ob BCM4=0 BCM7=1
fi

# The programmer tells a file's format by its name, so the images go to it as .bin.
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$1" "$work/app.bin"
writes=()
if [ $# -eq 3 ]; then
	cp "$2" "$work/bootrom.bin"
	cp "$3" "$work/bootloader.bin"
	writes+=(-w "$work/bootrom.bin" 0x08000000 -v)
	for slot in 0x08040000 0x08080000 0x080C0000; do
		writes+=(-w "$work/bootloader.bin" "$slot" -v)
	done
fi
writes+=(-w "$work/app.bin" 0x08100000 -v)
"$cli" "${connect[@]}" "${writes[@]}" -rst
