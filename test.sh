#!/bin/bash
#
# Runs what CI runs: a build of every ground project, every vehicle's nodes built for Linux, for hootl.sh and for the board, then the blocks' unit tests, and the board's programs and drivers tested on Synth.

set -euo pipefail
export OPENSSL_FORCE_FIPS_MODE=0

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$root"

./bootstrap.sh
dotnet build gsw/gsw.slnx -c Release --nologo
./build.sh
make -C src/platform/linux tests
make -C src/platform/stm32h7 tests -j"$(nproc)"
dotnet test tools/tools.slnx -c Release --nologo
