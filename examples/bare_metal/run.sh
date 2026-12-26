#!/usr/bin/env bash
# Builds firmware with generated message classes, runs it on emulated boards and prints what it
# needs. Uses arm-none-eabi-g++, and QEMU from the system or else from a Docker image.
# usage: run.sh <mexido binary> [build folder]
set -euo pipefail
mexido=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
root=$here/../..
if [[ $# -gt 1 ]]; then mkdir -p "$2" && work=$(realpath "$2"); else work=$(mktemp -d) && trap 'rm -rf "$work"' EXIT; fi
cd "$work"

"$mexido" generate "$root/tests/library/mexido.conf" --out library

# The same classes with compression, and something to read.
sed "s|^schema |schema $root/tests/library/|" "$root/tests/library/mexido.conf" >compressed.conf
echo "options compress" >>compressed.conf
"$mexido" generate compressed.conf --out compressed
items=12
{
    echo '<Catalogue xmlns="urn:example:library" xmlns:p="urn:example:people">'
    for ((i = 0; i < items; ++i)); do
        echo "<Item shelf=\"$((i % 5))\"><Book><Title>The same title</Title><Author><p:Name>Ada</p:Name></Author></Book><Condition>new</Condition></Item>"
    done
    echo '</Catalogue>'
} >catalogue.xml
exi() { "$mexido" encode "$root/tests/library/library.xsd" catalogue.xml "$@" --hex; }
{
    echo "#include <array>"
    echo "#include <cstdint>"
    echo "inline constexpr unsigned catalogue_size = $items, catalogue_plain = $(($(exi | tr -d '\n' | wc -c) / 2));"
    bytes=$(exi --compress | sed 's/../0x&, /g')
    echo "inline constexpr auto catalogue_exi = std::to_array<std::uint8_t>({$bytes});"
} >catalogue.hpp

awk -f "$here/session.awk" "$root/examples/v2g/tests/vectors/session.tsv" >session.hpp

emulate() {
    if command -v qemu-system-arm >/dev/null; then
        timeout 60 qemu-system-arm "$@"
    else
        docker image inspect mexido-qemu >/dev/null 2>&1 || docker build -q -t mexido-qemu - >/dev/null <<'EOF'
FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends qemu-system-arm && rm -rf /var/lib/apt/lists/*
EOF
        docker run --rm --network none -v "$work:$work:ro" -w "$work" mexido-qemu timeout 60 qemu-system-arm "$@"
    fi
}

# firmware <name> <core> <flash> <ram> <QEMU board> <sources and include folders>...
firmware() {
    local name=$1 core=$2 flash=$3 ram=$4 board=$5 objects=() flags=() jobs=() job
    shift 5
    mkdir -p "$name"
    flags=(-std=c++23 -Os "-mcpu=$core" -mthumb -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections
        -Wall -Wextra -Wconversion -Wshadow -Werror "-I$root/include" "-I$here")
    local sources=("$here/board.cpp")
    for argument; do
        if [[ -d $argument ]]; then flags+=("-I$argument"); else sources+=("$argument"); fi
    done
    for source in "${sources[@]}"; do
        objects+=("$name/$(basename "$source" .cpp).o")
        arm-none-eabi-g++ "${flags[@]}" -c "$source" -o "${objects[-1]}" & jobs+=($!)
    done
    for job in "${jobs[@]}"; do wait "$job"; done
    # There is no _sbrk, so this would not link if anything allocated memory.
    arm-none-eabi-g++ "${flags[@]}" "${objects[@]}" -nostartfiles --specs=nano.specs -Wl,--gc-sections \
        "-Wl,--defsym=FLASH_SIZE=$flash,--defsym=RAM_SIZE=$ram" -T "$here/link.ld" -o "$name.elf"
    echo "$name on $core: $(arm-none-eabi-size -A "$name.elf" | awk '$1 == ".text" { print $2 }') bytes of flash"
    emulate -M "$board" -nographic -semihosting-config enable=on,target=native -kernel "$name.elf" 2>&1 | sed 's/^/    /'
}

generated=(library/src/*.cpp library/include)
firmware library_m0 cortex-m0 256K 16K microbit "$here/library.cpp" "${generated[@]}"
firmware library_m4 cortex-m4 4M 4M mps2-an386 "$here/library.cpp" "${generated[@]}"
firmware compressed_m0 cortex-m0 256K 16K microbit "$here/compressed.cpp" "$work" compressed/src/*.cpp compressed/include
v2g=$root/examples/v2g
firmware v2g_dc_m4 cortex-m4 4M 4M mps2-an386 "$here/v2g.cpp" "$work" "$v2g/include" \
    "$v2g"/src/v2g/{sap,iso20/common_messages,iso20/dc}_{encode,decode}.cpp
