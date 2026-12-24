#!/usr/bin/env bash
# Checks random messages against libcbv2g, the C codec that EVerest generates with cbexigen.
# usage: compare_cbexigen.sh <random_messages binary> <libcbv2g checkout> [count] [seed]
# The checkout is lib/everest/cbv2g in https://github.com/EVerest/EVerest.
# See cbexigen.c for what it prints. Set VERBOSE=1 to list the messages that libcbv2g refuses.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
lib=$(realpath "$2")
tool=$(mktemp)
trap 'rm -f "$tool"' EXIT
cc -w -O1 -I"$lib/include" "$here/cbexigen.c" "$lib"/lib/cbv2g/{common,app_handshake}/*.c \
    "$lib"/lib/cbv2g/iso_20/iso20_{AC,DC,CommonMessages}_*.c -o "$tool"
"$1" "${3:-2000}" "${4:-1}" ascii | "$tool"
