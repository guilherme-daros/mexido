#!/usr/bin/env bash
# Prints what EXIficient makes of the documents in tests/library; needs Docker.
# usage: encode.sh <jar with EXIficient>     such as EXICodec.jar of JosEV's iso15118
# Save the output as tests/library/exificient.tsv after a change to the documents.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
jar=$(realpath "$1")
docker run --rm --network none -v "$here/..:/tests:ro" -v "$jar:/exificient.jar:ro" -w /tests/library eclipse-temurin:17-jdk \
    java -cp /exificient.jar /tests/exificient/Encode.java library.xsd \
    loan.xml loan_short.xml catalogue.xml catalogue_empty.xml fragment:item.xml
