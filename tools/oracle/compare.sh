#!/usr/bin/env bash
# Checks random messages against the Java codec, in both directions.
# usage: compare.sh <random_messages binary> <EXICodec.jar> [count] [seed]
# Prints the messages on which both codecs agree, in the format of tests/vectors/java.tsv.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
jar=$(realpath "$2")
"$1" "${3:-200}" "${4:-1}" | docker run --rm -i \
    -v "$here:/oracle:ro" -v "$jar:/codec.jar:ro" eclipse-temurin:17-jdk \
    java -Dfile.encoding=UTF-8 -cp /codec.jar /oracle/Oracle.java
