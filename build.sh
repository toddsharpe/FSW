#!/bin/bash
#
# Builds nighthawk's vehicles, the rocket and the ship, with the ctrlgen ./bootstrap.sh fetched. For each, its model, then the nodes that run on Linux, with src/platform/linux/Makefile, into build/linux/nighthawk/<vehicle>, then every node as a Linux program on simulated boards, with src/platform/hootl/Makefile, into build/hootl/nighthawk/<vehicle>, then the NUCLEO-H755's apps, with src/platform/stm32h7/Makefile, into build/stm32h7/nighthawk/<vehicle>.
#
# Usage: ./build.sh [whatever the stm32h7 Makefile takes], as ./build.sh flash, or ./build.sh flash VEHICLE=src/nighthawk/ship for the ship's; ./build.sh clean cleans them all
set -euo pipefail
export OPENSSL_FORCE_FIPS_MODE=0
root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
target=all
[ "${1:-}" != clean ] || target=clean
for vehicle in rocket ship; do
	for platform in linux hootl stm32h7; do
		make --no-print-directory -C "$root/src/platform/$platform" -j"$(nproc)" VEHICLE="src/nighthawk/$vehicle" "$target"
	done
done
if [ $# -gt 0 ] && [ "$target" != clean ]; then
	make --no-print-directory -C "$root/src/platform/stm32h7" -j"$(nproc)" "$@"
fi
