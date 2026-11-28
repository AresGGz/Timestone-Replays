#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
F=$(mktemp -d)
trap 'rm -rf "$F"' EXIT
python3 synthetic_fixtures.py "$F"
gcc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections test_v16.c -o "$F/test_v16"
"$F/test_v16" "$F"
if [[ $# -gt 0 ]]; then
 python3 reconstruct_v6.py --stock "$1" --out "$F/base.asi"
 python3 build_portable.py --base "$F/base.asi" --out ./out
 echo '3213126223a9675351f21ca5e21557dc750ec3d6b48fcb105953b490dff34b98  out/Timestone.asi' | sha256sum -c -
fi
