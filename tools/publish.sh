#!/bin/bash
#
# Publishes the programs of tools.slnx at their fastest: each built ahead of time to one native executable that needs no .NET, build/tools/synth/synth.
#
# Usage: tools/publish.sh
#
# It takes clang and zlib's headers to link: apt install clang zlib1g-dev.
set -euo pipefail
export OPENSSL_FORCE_FIPS_MODE=0

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if ! command -v clang > /dev/null; then
	echo "no clang; run apt install clang zlib1g-dev" >&2
	exit 1
fi
dotnet publish "$root/tools/tools.slnx" -c Release --nologo -v q
