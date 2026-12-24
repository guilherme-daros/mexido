#!/usr/bin/env bash
# Lets JosEV's simulated car charge once from the C++ charger, in a throwaway container.
# usage: run.sh <secc binary> <iso15118 checkout> <dc|dc_bpt|ac|ac_bpt> [charger options]
# Prints the charger's log. Succeeds if the charger saw a complete session and the car
# reported no error. The checkout is only read.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
secc=$(realpath "$1") checkout=$(realpath "$2") car=$3
shift 3
docker build -q -t v2g-josev-evcc -f "$here/Dockerfile" "$checkout" >/dev/null
exec docker run --rm --cap-add NET_ADMIN \
    --sysctl net.ipv6.conf.all.disable_ipv6=0 --sysctl net.ipv6.conf.default.disable_ipv6=0 \
    -v "$secc:/secc:ro" -v "$here/inside.sh:/inside.sh:ro" v2g-josev-evcc bash /inside.sh "$car" "$@"
