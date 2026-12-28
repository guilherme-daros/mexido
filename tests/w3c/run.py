#!/usr/bin/env python3
"""Runs the interoperability test suite of the W3C EXI working group.

usage: python3 -I run.py <mexido> <suite> [-v] [test name...]

<suite> is a checkout of https://github.com/w3c/exi-testsuite, which is not part of this repository.
It has the streams that EXIficient, OpenEXI and the implementation of Canon made of every document.
Each of them must decode to the same document as ours. Most should also have the same bytes, but
EXI often leaves more than one way to write something.
"""
import collections
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import zipfile
import zlib
import xml.etree.ElementTree as ET

ARCHIVES = {
    "EXIficient": "encodings/EXIficient/2013-12-05_EXIficient.zip",
    "OpenEXI": "encodings/OpenEXI/2013-12-04_OpenEXI.zip",
    "Canon": "encodings/Canon/Canon_10122013.zip",
}
SUITE = "{http://www.sun.com/japex/testSuite}"
INCLUDE = "{http://www.w3.org/2001/XInclude}include"
PREFIX = "org.w3c.exi.ttf."
EXI = "{http://www.w3.org/2009/exi}"
KEEP = {"comments": ("c", "comments"), "dtds": ("d", "dtd"), "lexicalvalues": ("l", "lexical"), "pis": ("p", "pis"),
        "prefixes": ("x", "prefixes")}


def cases(file, inherited):
    """Every test case with its parameters. Groups pass theirs on."""
    yield from group(ET.parse(file).getroot(), file, inherited)


def group(node, file, inherited):
    known = dict(inherited)
    for child in node:
        if child.tag == SUITE + "param":
            text = child.get("value")
            known[child.get("name")] = re.sub(r"\$\{([^}]*)\}", lambda m: known.get(m[1], ""), text)
        elif child.tag == INCLUDE:
            yield from cases(file.parent / child.get("href"), known)
        elif child.tag == SUITE + "testCaseGroup":
            yield from group(child, file, known)
        elif child.tag == SUITE + "testCase":
            own = next(iter(group_params(child, known)))
            yield child.get("name"), own


def group_params(node, inherited):
    known = dict(inherited)
    for child in node:
        if child.tag == SUITE + "param":
            known[child.get("name")] = re.sub(r"\$\{([^}]*)\}", lambda m: known.get(m[1], ""), child.get("value"))
    yield known


class Case:
    def __init__(self, name, params):
        get = lambda key, default=None: params.get(PREFIX + key, default)
        on = lambda key: get(key) == "true"
        self.name = name
        self.xml = os.path.normpath(params["japex.inputFile"])
        kept = [KEEP[word] for word in (get("preserve") or "").split() if word in KEEP]
        contained = (get("selfContainedQNames") or "").split()
        strict = not on("schemaDeviations") and not contained and not any(k[0] != "l" for k in kept)
        informed = on("useSchemas")
        schema = os.path.normpath(get("schemaLocation")) if informed and get("schemaLocation") else ""
        maps = (get("datatypeRepresentationMap") or "").split()
        self.schema = schema or ("types" if informed else "none")
        self.fragment = on("fragments")
        self.encoded = get("encodedFile") if on("decodeOnly") else None
        header, schema_id = on("includeOptions") or on("includeSchemaId"), on("includeSchemaId")
        capacity, length, block = get("valuePartitionCapacity"), get("valueMaxLength"), get("blockSize")

        self.suffix = "%" + "".join(sorted(k[0] for k in kept)) + "%" + "v" * strict + "i" * informed
        self.suffix += "f" * self.fragment + "r" * bool(contained)
        self.suffix += "c" if on("compression") else "p" if on("preCompression") else "a" * on("byteAlign")
        self.suffix += "s" if schema_id else "o" * header
        self.suffix += "m" * on("includeCookie")
        self.suffix += f"%{capacity or ''}%{length or ''}%{block or ''}%%" + schema.replace("/", "@")
        local = lambda name: name.rpartition("}")[2]
        pairs = list(zip(maps[::2], maps[1::2]))
        self.suffix += "".join(f"%{local(a)}-{local(b)}" for a, b in pairs)

        self.options = ["--fragment"] * self.fragment + ["--strict"] * strict
        self.options += ["--string-capacity", capacity] if capacity else ["--strings"]
        self.options += ["--string-length", length] if length else []
        self.options += ["--block-size", block] if block else []
        self.options += ["--keep", ",".join(k[1] for k in kept)] if kept else []
        self.options += (["--compress"] if on("compression") else ["--pre-compress"] if on("preCompression")
                         else ["--byte-aligned"] * on("byteAlign"))
        for a, b in pairs:
            self.options += ["--represent", f"{a}={b.replace(EXI, '')}"]
        self.options += ["--self-contained"] if contained else []
        for name in contained:
            self.options += ["--contain", name]
        self.writing = ["--header"] * header + ["--cookie"] * on("includeCookie")

    def key(self):
        return self.xml.removesuffix(".xml").removesuffix(".frag") + ".exi" + self.suffix


def final(data):
    """Canon marks its streams as version 2 of a preview of the format, but follows the final one."""
    start = 4 if data[:4] == b"$EXI" else 0
    return data[:start] + bytes([data[start] & 0xE0]) + data[start + 1:] if data[start:] else data


def streams_of(data):
    """The inflated parts of a compressed body, after a header of unknown size."""
    for start in range(1, min(len(data), 200)):
        rest, out = data[start:], []
        try:
            while rest:
                one = zlib.decompressobj(-15)
                out.append(one.decompress(rest))
                if not one.eof:
                    raise zlib.error
                rest = one.unused_data
            return data[:start], [part for part in out if part]
        except zlib.error:
            pass
    return data


# Differences that are right, or a decision: words of the message, the case, and why.
EXPECTED = [
    ("unknown entity in", "builtin.element.other", "the entity is in another file, which we do not read"),
    ("unknown entity in", "schemaInformed.undeclared.er", "the entity is in another file, which we do not read"),
    ("need the prefixes of the document", "preserve.datatype.enumeration-03", "a value would lose its namespace"),
    ("differs after decoding", "schemaInformed.undeclared.namespaceDecl-0", "xsi:type and xsi:nil keep the prefix that they had"),
    ("differs in its namespace declarations", "builtin.sc-02", "the others do not declare all namespaces again in a self-contained element"),
    ("differs in its namespace declarations", "schemaInformed.undeclared.sc-02", "the same"),
]


def essence(xml, with_spaces):
    """What must be the same whoever wrote it. The order of namespace declarations is free, and the
    others leave out what is inside of a DTD. They also differ in which white space they drop
    before they encode, even from each other."""
    def tag(match):
        parts = re.findall(r' [^ =]+="[^"]*"', match[2])
        return match[1] + "".join(sorted(p for p in parts if p.startswith(" xmlns"))) + \
            "".join(p for p in parts if not p.startswith(" xmlns")) + match[3]
    xml = re.sub(r"(<!DOCTYPE [^\[>]*?) ?\[.*?\]>", r"\1>", xml, flags=re.S)
    xml = re.sub(r'(<[^ !?/>]+)((?: [^ =]+="[^"]*")*)(/?>)', tag, xml)
    xml = re.sub(r"<([^ />!?]+)([^>]*)/>", r"<\1\2></\1>", xml)
    if with_spaces:
        return xml
    return re.sub(r"\s+", " ", re.sub(r"\s*(<[^>]*>)\s*", r"\1", xml))


def run(command, case, data=None):
    file = "-" if data is not None else case.xml
    result = subprocess.run([TOOL, command, case.schema, file, "--hex", *case.options,
                             *(case.writing if command == "encode" else [])],
                            input=data.hex().encode() if data is not None else None, capture_output=True, cwd=ROOT, timeout=60)
    error = result.stderr.decode(errors="replace").strip()
    if result.returncode != 0:
        return None, error or f"exit code {result.returncode}"
    return result.stdout, None


def check(case, references):
    """What is wrong, and how the bytes of each reference compare with ours."""
    wrong, bytes_of = [], {}
    if case.encoded:
        out, error = run("decode", case, final((ROOT / case.encoded).read_bytes()))
        return [f"cannot decode: {error}"] if error else [], {}, out
    ours, error = run("encode", case)
    if error:
        wrong.append(f"cannot encode: {error}")
        back = None
    else:
        ours = bytes.fromhex(ours.decode())
        back, error = run("decode", case, ours)
        if error:
            wrong.append(f"cannot decode our own stream: {error}")
    for name, all_files in references.items():
        data = all_files.get(case.key())
        if data is None:
            bytes_of[name] = "missing"
            continue
        out, error = run("decode", case, data)
        if error:
            wrong.append(f"cannot decode {name}: {error}")
        elif back is not None and essence(out.decode(), True) != essence(back.decode(), True):
            spaces = essence(out.decode(), False) == essence(back.decode(), False)
            plain = [re.sub(r' xmlns(:[^ =]+)?="[^"]*"', "", essence(x.decode(), True)) for x in (out, back)]
            what = "in its namespace declarations" if plain[0] == plain[1] else "after decoding"
            wrong.append(("(spaces) " if spaces else "") + f"{name} differs {what}:\n      ours   {back.decode()[:1500]!r}\n      theirs {out.decode()[:1500]!r}")
        if isinstance(ours, bytes):
            same = data == ours or ("--compress" in case.options and streams_of(data) == streams_of(ours))
            bytes_of[name] = "same" if same else "other"
            if not same and VERBOSE:
                wrong.append(f"(bytes) {name}\n      ours   {ours.hex()[:3000]}\n      theirs {data.hex()[:3000]}")
    return wrong, bytes_of, back


def main():
    config = ROOT / "config/testCases-interop/all.xml"
    found = {}
    for name, params in cases(config, {"japex.exi.ttfms.testCasesDir": "data"}):
        case = Case(name, params)
        found[case.name, case.key(), case.encoded] = case
    chosen = [c for c in found.values() if not NAMES or any(n in c.name for n in NAMES)]
    references = {}
    for name, archive in ARCHIVES.items():
        with zipfile.ZipFile(ROOT / archive) as z:
            references[name] = {i.filename[i.filename.index("data/"):]: final(z.read(i)) for i in z.infolist()
                                if "/data/" in "/" + i.filename}
    totals = collections.defaultdict(collections.Counter)
    failed, alone, expected, spaces = 0, [], collections.Counter(), 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for case, (wrong, bytes_of, _) in zip(chosen, pool.map(lambda c: check(c, references), chosen)):
            for name, result in bytes_of.items():
                totals[name][result] += 1
            serious = [w for w in wrong if not w.startswith("(")]
            spaces += any(w.startswith("(spaces)") for w in wrong)
            for words, name, why in EXPECTED:
                if case.name.startswith(name) and any(words in w for w in serious):
                    serious = [w for w in serious if words not in w]
                    expected[f"{name}: {why}"] += 1
            failed += bool(serious)
            if serious or (wrong and VERBOSE):
                print(f"{case.name}: {case.key()}")
                for w in wrong if VERBOSE else serious:
                    print(f"    {w}")
            compared = [r for r in bytes_of.values() if r != "missing"]
            if compared and "same" not in compared:
                alone.append(f"{case.name}: {case.key()}")
            totals["agreement"][f"{sum(r == 'same' for r in bytes_of.values())} of {sum(r != 'missing' for r in bytes_of.values())} have our bytes"] += bool(bytes_of)
    print(f"{len(chosen)} cases, {failed} failed")
    for name, counts in totals.items():
        print(f"  {name}: " + ", ".join(f"{n} {what}" for what, n in sorted(counts.items())))
    for what, count in expected.items():
        print(f"  expected in {count}: {what}")
    print(f"  only in white space, which the others drop in different places: {spaces}")
    for name in ARCHIVES:
        if not NAMES and totals[name]["same"] + totals[name]["other"] < len(chosen) / 2:
            print(f"  most streams of {name} are missing")
            failed += 1
    print(f"nobody else has our bytes in {len(alone)} cases" + "".join(f"\n  {a}" for a in alone))
    return failed != 0


if __name__ == "__main__":
    arguments = [a for a in sys.argv[1:] if a != "-v"]
    VERBOSE = "-v" in sys.argv
    TOOL, ROOT, NAMES = os.path.abspath(arguments[0]), pathlib.Path(arguments[1]).resolve(), arguments[2:]
    sys.exit(main())
