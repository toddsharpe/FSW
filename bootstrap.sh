#!/bin/bash
#
# Fetches a release of Control, https://github.com/toddsharpe/Control, into build/control: ctrlgen, which generates a vehicle from its model, and ctrl_rt/, the runtime's headers its code includes. The builds need both.
#
# Usage: ./bootstrap.sh [tag], the release this repository builds with when left out. It fetches nothing when that release is already there, as its SHA256SUMS has it now.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="https://github.com/toddsharpe/Control"
tag="${1:-v1.5.3}"
dest="$root/build/control"

case "$(uname -s)-$(uname -m)" in
	Linux-x86_64) rid=linux-x64 ;;
	Linux-aarch64 | Linux-arm64) rid=linux-arm64 ;;
	*)
		echo "Control has no release for $(uname -s) on $(uname -m)" >&2
		exit 1
		;;
esac
asset="ctrlgen-$tag-$rid.tar.xz"

mkdir -p "$root/build"
work="$(mktemp -d "$root/build/.control.XXXXXX")"
trap 'rm -rf "$work"' EXIT

curl -fsSL -o "$work/SHA256SUMS" "$repo/releases/download/$tag/SHA256SUMS" || { echo "cannot fetch Control $tag; its releases are at $repo/releases" >&2; exit 1; }
sum="$(grep "  $asset\$" "$work/SHA256SUMS" || true)"
if [ -z "$sum" ]; then
	echo "Control $tag has no $rid build" >&2
	exit 1
fi
if [ -x "$dest/ctrlgen" ] && [ -d "$dest/ctrl_rt" ] && [ "$(cat "$dest/SHA256SUM" 2>/dev/null)" = "$sum" ]; then
	echo "Control $tag already in build/control"
	exit 0
fi

echo "Fetching Control $tag"
curl -fsSL -o "$work/$asset" "$repo/releases/download/$tag/$asset"
(cd "$work" && echo "$sum" | sha256sum -c --quiet -)

# Unpacked with the time as it is now, so the builds see that ctrlgen and the headers changed.
mkdir "$work/control"
tar -xJmf "$work/$asset" -C "$work/control"
for part in ctrlgen ctrl_rt; do
	[ -e "$work/control/$part" ] || { echo "Control $tag's release has no $part" >&2; exit 1; }
done
echo "$sum" > "$work/control/SHA256SUM"
rm -rf "$dest"
mv "$work/control" "$dest"
echo "ctrlgen $("$dest/ctrlgen" --version) and ctrl_rt in build/control"
