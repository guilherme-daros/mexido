#!/usr/bin/env bash
# Encodes random messages from XML, with mexido and with EXIficient, and compares the bytes.
# usage: compare_xml.sh <folder with random_messages and xml_messages> <schemas> <EXICodec.jar> [count] [seed]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
schemas=$(realpath "$2") jar=$(realpath "$3")
"$1/random_messages" "${4:-200}" "${5:-1}" | "$1/xml_messages" "$schemas" /dev/stdin | docker run --rm -i --network none \
    -v "$here:/oracle:ro" -v "$schemas:/schemas:ro" -v "$jar:/codec.jar:ro" eclipse-temurin:17-jdk \
    bash -c 'mkdir /all && cp /schemas/*.xsd /schemas/iso15118_20/*.xsd /all &&
             perl -0pi -e "s/<!DOCTYPE.*?(\[.*?\]\s*)?>//s" /all/xmldsig-core-schema.xsd &&  # it would download a DTD
             java -Dfile.encoding=UTF-8 -cp /codec.jar /oracle/CompareXml.java /all'
