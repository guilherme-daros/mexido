#!/usr/bin/env bash
# Writes down what EXIficient makes of the documents in tests/library and tests/general; needs Docker.
# usage: encode.sh <jar with EXIficient>     such as EXICodec.jar of JosEV's iso15118
# Run it after a change to the documents.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
jar=$(realpath "$1")
exificient() {
    docker run --rm --network none -v "$here/..:/tests:ro" -v "$jar:/exificient.jar:ro" -w /tests/library \
        eclipse-temurin:17-jdk java -cp /exificient.jar "/tests/exificient/$1.java" "${@:2}"
}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
exificient Encode library.xsd loan.xml loan_short.xml catalogue.xml catalogue_empty.xml fragment:item.xml >"$work/library" &
library=$!
exificient Encode types.xsd values.xml values_short.xml folder.xml settings.xml settings_full.xml >"$work/types" &
types=$!
exificient General /tests/general >"$work/general"
wait "$library"
wait "$types"
cp "$work/library" "$here/../library/exificient.tsv"
cp "$work/types" "$here/../library/types.tsv"
cp "$work/general" "$here/../general/exificient.tsv"
