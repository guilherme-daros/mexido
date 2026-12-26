#!/usr/bin/env bash
# Every unsupported or broken input must fail with a message that names the problem.
# usage: refusals.sh <mexido binary>
set -euo pipefail
mexido=$(realpath "$1")
library=$(cd "$(dirname "$0")" && pwd)/library
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
failures=0

# expect <part of the message> <exit code> <arguments>...
expect() {
    local text=$1 code=$2 status=0
    shift 2
    "$mexido" "$@" >out.txt 2>&1 || status=$?
    if [[ $status != "$code" ]] || ! grep -qF -- "$text" out.txt; then
        echo "expected '$text' and exit code $code, got $status:"
        sed 's/^/    /' out.txt
        failures=$((failures + 1))
    fi
}

# schema <part of the message> <contents of the schema>
schema() {
    echo "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema' xmlns='urn:t' targetNamespace='urn:t'
        elementFormDefault='qualified'>$2</xs:schema>" >t.xsd
    expect "$1" 1 generate t.conf --out generated
    [[ ! -e generated ]] || { echo "'$1' still wrote files"; failures=$((failures + 1)); }
}
# As the content of the message M.
content() { schema "$1" "<xs:element name='M'><xs:complexType>$2</xs:complexType></xs:element>${3:-}"; }
simple() { content "$1" "<xs:sequence><xs:element name='a' type='S'/></xs:sequence>" "<xs:simpleType name='S'>$2</xs:simpleType>"; }

printf 'namespace urn:t t t.hpp\nschema t.xsd\nmessage M\n' >t.conf

simple "xs:QName" "<xs:restriction base='xs:QName'/>"
simple "allows no value" "<xs:restriction base='xs:int'><xs:minInclusive value='2'/><xs:maxInclusive value='1'/></xs:restriction>"
simple "not a whole number" "<xs:restriction base='xs:int'><xs:minInclusive value='1.5'/></xs:restriction>"
simple "clash in C++" "<xs:restriction base='xs:string'><xs:enumeration value='a-b'/><xs:enumeration value='a.b'/></xs:restriction>"
content "repeated groups" "<xs:sequence maxOccurs='2'><xs:element name='a' type='xs:int'/></xs:sequence>"
content "ambiguous content model" "<xs:sequence><xs:element name='a' type='xs:int' minOccurs='0'/><xs:element name='a' type='xs:int'/></xs:sequence>"
content "anyAttribute" "<xs:anyAttribute/>"
content "nillable but has required attributes" "<xs:sequence><xs:element name='a' nillable='true' type='R'/></xs:sequence>" \
    "<xs:complexType name='R'><xs:attribute name='r' type='xs:int' use='required'/></xs:complexType>"
content "contains itself and is nillable" "<xs:sequence><xs:element name='a' type='R'/></xs:sequence>" \
    "<xs:complexType name='R'><xs:sequence><xs:element name='r' type='R' minOccurs='0' nillable='true'/></xs:sequence></xs:complexType>"
content "no such type" "<xs:sequence><xs:element name='a' type='Missing'/></xs:sequence>"
content "no such global element" "<xs:sequence><xs:element ref='missing'/></xs:sequence>"
content "unknown prefix" "<xs:sequence><xs:element name='a' type='q:a'/></xs:sequence>"
content "same C++ name" "<xs:sequence><xs:element name='aB' type='xs:int'/><xs:element name='a_b' type='xs:int'/></xs:sequence>"
# An enumeration as text next to attributes, and on its own, is one type.
echo "<xs:schema xmlns:xs='http://www.w3.org/2001/XMLSchema' xmlns='urn:t' targetNamespace='urn:t' elementFormDefault='qualified'>
    <xs:simpleType name='E'><xs:restriction base='xs:string'><xs:enumeration value='a'/></xs:restriction></xs:simpleType>
    <xs:element name='M'><xs:complexType><xs:sequence><xs:element name='p' type='E'/><xs:element name='q'><xs:complexType>
    <xs:simpleContent><xs:extension base='E'><xs:attribute name='k' type='E'/></xs:extension></xs:simpleContent>
    </xs:complexType></xs:element></xs:sequence></xs:complexType></xs:element></xs:schema>" >t.xsd
"$mexido" generate t.conf --out both
schema "o.xsd" "<xs:include schemaLocation='o.xsd'/>"
schema "redefine" "<xs:redefine schemaLocation='o.xsd'/>"
schema "cannot find imported schema" "<xs:import namespace='urn:o' schemaLocation='o.xsd'/>"
schema "defined twice" "<xs:element name='M' type='xs:int'/><xs:element name='M' type='xs:int'/>"
schema "must have a complex type" "<xs:element name='M' type='xs:int'/>"
schema "has no element M" ""
echo "<broken" >t.xsd
expect "t.xsd" 1 generate t.conf

echo "schema missing.xsd" >c.conf
expect "cannot find the schema missing.xsd" 1 generate c.conf
printf 'options represent=xs:decimal\n' >c.conf
expect "c.conf:1: expected: represent=<type>=<representation>" 1 generate c.conf
printf 'options represent=Wrong=string\nnamespace urn:example:types types types.hpp\nschema %s/types.xsd\nmessage Folder\n' "$library" >c.conf
expect "no schema has the simple type 'Wrong'" 1 generate c.conf
printf 'options represent=xs:decimal=nonsense\nnamespace urn:example:types types types.hpp\nschema %s/types.xsd\nmessage Folder\n' "$library" >c.conf
expect "EXI has no representation 'nonsense'" 1 generate c.conf
for options in "compress byte-aligned" "pre-compress byte-aligned" "compress pre-compress"; do
    printf 'options %s\nnamespace urn:example:types types types.hpp\nschema %s/types.xsd\nmessage Folder\n' "$options" "$library" >c.conf
    expect "only one of them" 1 generate c.conf
done
echo "nonsense" >c.conf
expect "c.conf:1: unknown directive" 1 generate c.conf
expect "cannot read" 1 generate missing.conf
expect "usage:" 2
expect "usage:" 2 generate
expect "usage:" 2 generate t.conf --wat
expect "usage:" 2 encode t.xsd
expect "unexpected argument '--check'" 2 decode t.xsd - --check
expect "--represent needs" 2 encode t.xsd - --represent xs:decimal
expect "unexpected argument '--list'" 2 encode t.xsd - --list
expect "no simple type 'decimal'" 1 encode "$library/library.xsd" - --represent decimal=string
expect "cannot read missing.xml" 1 encode "$library/library.xsd" missing.xml --hex
echo "80zz" >text.hex
expect "not hexadecimal" 1 decode "$library/library.xsd" text.hex --hex
expect "usage:" 0 --help
[[ $failures == 0 ]]
