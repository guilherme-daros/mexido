#!/usr/bin/env bash
# Runs one charging session between JosEV's own charger and car simulators, in a throwaway
# container. Both use mexido unless told otherwise; without "java" there is no Java at all.
# usage: run.sh <iso15118 checkout> <dc|dc_bpt|ac|ac_bpt> [EIM|PNC] [charger codec] [car codec]
#    or: run.sh <iso15118 checkout> signatures    signs and verifies across both codecs
# A codec is mexido or java. The checkout is only read. Set VERBOSE=1 for the full logs.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
checkout=$(realpath "$1") car=$2 auth=${3:-EIM} charger=${4:-mexido} ev=${5:-mexido}
target=mexido
[[ $charger == java || $ev == java || $car == signatures ]] && target=java
docker build -q --target "$target" -t "mexido-josev-$target" --build-context "source=$here/../../../.." \
    -f "$here/Dockerfile" "$checkout" >/dev/null
[ "$car" = signatures ] && exec docker run --rm "mexido-josev-$target" python /signatures.py
exec docker run --rm --cap-add NET_ADMIN -e VERBOSE \
    --sysctl net.ipv6.conf.all.disable_ipv6=0 --sysctl net.ipv6.conf.default.disable_ipv6=0 \
    "mexido-josev-$target" bash /inside.sh "$car" "$auth" "$charger" "$ev"
