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

# A schema without namespace.
echo '<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema"><xs:element name="M"><xs:complexType><xs:sequence>
    <xs:element name="a" type="xs:int"/></xs:sequence></xs:complexType></xs:element></xs:schema>' >plain.xsd
printf 'namespace - plain plain.hpp\nschema plain.xsd\nmessage M\n' >plain.conf
"$mexido" generate plain.conf --out plain
grep -q '^struct M {' plain/include/plain.hpp

# The options of EXI.
cat >notes.xml <<'END'
<!--hi--><p:a xmlns:p="urn:p" b="+01"><c>same</c><c>same</c><?go on?></p:a>
END
keep=(--keep comments,pis,prefixes,lexical --strings)
"$mexido" encode none notes.xml "${keep[@]}" | "$mexido" decode none - "${keep[@]}" | cmp - notes.xml
"$mexido" encode none notes.xml "${keep[@]}" --byte-aligned --header --cookie --out told.exi
[[ $(head -c 4 told.exi) == '$EXI' ]]
"$mexido" decode none told.exi | cmp - notes.xml
"$mexido" encode "$xsd" "$xml" --strict --out strict.exi
[[ $(stat -c %s strict.exi) -lt $(stat -c %s a.exi) ]]
"$mexido" decode "$xsd" strict.exi --strict | cmp - "$xml"
"$mexido" encode types notes.xml --string-length 3 --string-capacity 10 --header --schema-id '' | "$mexido" decode "$xsd" - | grep -q same
{ echo '<log>'; for i in {1..300}; do echo "<line n=\"$i\">same</line>"; done; echo '</log>'; } >log.xml
"$mexido" encode none log.xml --out log.exi
"$mexido" encode none log.xml --compress --block-size 250 --header --out small.exi
[[ $(($(stat -c %s small.exi) * 2)) -lt $(stat -c %s log.exi) ]]
"$mexido" decode none small.exi | cmp - <("$mexido" decode none log.exi)
"$mexido" encode none log.xml --pre-compress | "$mexido" decode none - --pre-compress | cmp - <("$mexido" decode none log.exi)
# Elements that can be read on their own, and types that are written like others.
echo '<log><line n="1">same</line><line n="2">same</line></log>' >log.xml
"$mexido" encode none log.xml --contain line --header --strings --out parts.exi
[[ $("$mexido" decode none parts.exi --list | wc -l) == 2 ]]
read -r begin size name < <("$mexido" decode none parts.exi --list | tail -1)
[[ $name == line && $size -gt 0 ]]
[[ $("$mexido" decode none parts.exi --at "$begin") == '<line n="2">same</line>' ]]
[[ $("$mexido" decode none parts.exi) == "$(cat log.xml)" ]]
types=$library/types.xsd
"$mexido" encode "$types" "$library/values.xml" --represent xs:decimal=string --represent '{urn:example:types}PinType=integer' \
    --validate --header --out mapped.exi 2>message.txt && exit 1
grep -q "'0420' cannot be written as a whole number" message.txt
"$mexido" encode "$types" "$library/values.xml" --represent xs:decimal=string --header --out mapped.exi
"$mexido" decode "$types" mapped.exi | grep -q '<Price>-1234.0500</Price>'
# What does not follow the schema takes more room, unless that is not wanted.
echo '<Loan xmlns="urn:example:library" due="soon"><Note>lost</Note></Loan>' >odd.xml
"$mexido" encode "$xsd" odd.xml --out odd.exi
"$mexido" decode "$xsd" odd.exi | cmp - odd.xml
! "$mexido" encode "$xsd" odd.xml --validate --hex 2>message.txt
grep -q "unexpected attribute 'due'" message.txt
! "$mexido" decode "$xsd" odd.exi --validate 2>message.txt
[[ -s message.txt ]]
# A map for a type that is broken does not make it usable.
echo '<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema" xmlns:m="urn:m" targetNamespace="urn:t" xmlns="urn:t">
    <xs:import namespace="urn:m"/><xs:element name="a" type="T"/><xs:element name="b" type="xs:int"/>
    <xs:complexType name="T"><xs:sequence><xs:element ref="m:y"/></xs:sequence></xs:complexType></xs:schema>' >broken.xsd
echo '<a xmlns="urn:t"/>' >broken.xml
! "$mexido" encode broken.xsd broken.xml --represent '{urn:t}T=string' --hex 2>message.txt
! "$mexido" encode broken.xsd broken.xml --hex 2>message.txt
grep -q "no such global element" message.txt
! "$mexido" encode none notes.xml --keep nothing 2>message.txt
grep -q "cannot keep 'nothing'" message.txt
! "$mexido" encode none notes.xml --strict --keep comments --hex 2>message.txt
grep -q "strict EXI cannot keep" message.txt
