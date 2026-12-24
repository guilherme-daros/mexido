#!/usr/bin/env bash
# mexido encode and decode, through files, pipes and as hexadecimal text.
# usage: command_line.sh <mexido binary>
set -euo pipefail
mexido=$(realpath "$1")
library=$(cd "$(dirname "$0")" && pwd)/library
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
xsd=$library/library.xsd xml=$library/catalogue.xml

"$mexido" encode "$xsd" "$xml" --out a.exi
"$mexido" encode "$xsd" - <"$xml" >b.exi
cmp a.exi b.exi
"$mexido" decode "$xsd" a.exi --out a.xml
cmp a.xml "$xml"
"$mexido" encode "$xsd" "$xml" --hex >a.hex
grep -qx "catalogue.xml	$(cat a.hex)" "$library/exificient.tsv"
"$mexido" decode "$xsd" - --hex <a.hex | cmp - "$xml"
"$mexido" decode "$xsd" a.exi --pretty >pretty.xml
[[ $(wc -l <pretty.xml) -gt 30 ]]
"$mexido" encode "$xsd" pretty.xml | cmp - a.exi
"$mexido" encode "$xsd" "$library/item.xml" --fragment | "$mexido" decode --fragment "$xsd" - | grep -q '^<Item '
