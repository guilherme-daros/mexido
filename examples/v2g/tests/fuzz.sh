#!/usr/bin/env bash
# Fuzzes the codec, starting from the test vectors.
# usage: fuzz.sh <fuzz binary> <corpus folder> [seconds] [processes]
# The corpus folder is created if needed and grows with every run.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
fuzz=$(realpath "$1") seconds=${3:-60} processes=${4:-4}
mkdir -p "$2"
corpus=$(realpath "$2")
python3 - "$corpus" "$here"/vectors/*.tsv <<'PY'
import hashlib, json, sys
from pathlib import Path

base = "urn:iso:std:iso:15118:-20:"
schemas = {"urn:iso:15118:2:2010:AppProtocol": 0, base + "CommonMessages": 1, base + "DC": 2, base + "AC": 3,
           "http://www.w3.org/2000/09/xmldsig#": 4}
for path in sys.argv[2:]:
    for line in Path(path).read_text(encoding="utf-8").split("\n")[:-1]:
        uri, text, exi = line.split("\t")
        root = text.split('"')[1]
        n = schemas[uri] if root.endswith(("Req", "Res")) or schemas[uri] == 4 else 5
        exi, text = bytes.fromhex(exi), text.encode()
        # 0x40 selects JSON, 0x80 an arena that is too small for most messages.
        for seed in (bytes([n]) + exi, bytes([n | 0x40]) + text, bytes([n | 0x80]) + exi, bytes([n | 0xc0]) + text):
            Path(sys.argv[1], hashlib.sha1(seed).hexdigest()).write_bytes(seed)
PY
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
pids=()
for ((i = 0; i < processes; i++)); do
    "$fuzz" -max_total_time="$seconds" -max_len=4096 -rss_limit_mb=1024 -timeout=10 -print_final_stats=1 \
        -artifact_prefix="$corpus/../crash-" "$corpus" >"$i.log" 2>&1 &
    pids+=($!)
done
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=1; done
grep -hE 'number_of_executed_units|cov:|ERROR|broken promise|Test unit written' ./*.log | awk '
    /executed_units/ { total += $NF; next }
    /cov:/ { cover = $0; next }
    { print }
    END { print cover; print total " inputs tried" }'
exit $status
