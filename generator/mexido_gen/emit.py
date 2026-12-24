"""Writes the C++ code. Each XML namespace becomes

- a header with plain structs, enums and the encode/decode declarations, for users;
- a *_grammar.hpp header with the constexpr grammar tables, for the engine;
- if it has messages, two sources that instantiate the engine, so users never compile it.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field

from .grammar import END, Grammar, build, code_width, document
from .xsd import UNBOUNDED, Complex, QName, SchemaError, SchemaSet, Simple

_KEYWORDS = set(
    """alignas alignof and asm auto bool break case catch char class const continue default
    delete do double else enum explicit export extern false float for friend goto if inline int
    long mutable namespace new not nullptr operator or private protected public register return
    short signed sizeof static struct switch template this throw true try typedef union unsigned
    using virtual void volatile while xor""".split()
)


@dataclass
class Unit:
    """One generated header, holding the types of one XML namespace."""

    uri: str
    cpp_ns: str
    header: str


@dataclass
class Target:
    """One schema set as seen on the wire, and the messages wanted from it."""

    unit: Unit
    schemas: SchemaSet
    messages: list[str]


def _identifier(text: str) -> str:
    text = re.sub(r"\W", "_", text)
    if text[0].isdigit():
        text = "_" + text
    return text + "_" if text in _KEYWORDS else text


def snake(name: str) -> str:
    name = re.sub(r"(?<=[a-z0-9])(?=[A-Z])|(?<=[A-Z])(?=[A-Z][a-z])", "_", name)
    return _identifier(re.sub(r"_+", "_", name).lower())


def type_name(qname: QName) -> str:
    name = qname[1].removesuffix("Type")
    return _identifier(name[0].upper() + name[1:])


@dataclass
class _Body:
    types: list[str] = field(default_factory=list)
    grammars: list[str] = field(default_factory=list)
    includes: set[str] = field(default_factory=set)
    names: dict[str, QName] = field(default_factory=dict)
    messages: list[str] = field(default_factory=list)


class Emitter:
    def __init__(self, units: list[Unit]):
        self.units = {u.uri: u for u in units}
        self.bodies = {u.uri: _Body() for u in units}
        self.done: dict[QName, Grammar | None] = {}
        self.dump: list[str] = []

    # --- naming ------------------------------------------------------------

    def _ref(self, qname: QName, user_ns: str) -> str:
        if qname[0] != user_ns:
            self.bodies[user_ns].includes.add(self.units[qname[0]].header)
        return f"::{self.units[qname[0]].cpp_ns}::{type_name(qname)}"

    def _claim(self, qname: QName) -> None:
        if qname[0] not in self.units:
            raise SchemaError(f"no C++ namespace configured for {qname[0]}")
        name = type_name(qname)
        if self.bodies[qname[0]].names.setdefault(name, qname) != qname:
            raise SchemaError(f"two types map to the C++ name {name}")

    # --- types -------------------------------------------------------------

    def _value(self, t, user_ns: str) -> tuple[str, str]:
        """Returns (C++ type, codec) for one value."""
        if isinstance(t, Complex):
            self.complex(t)
            ref = self._ref(t.name, user_ns)
            return ref, "exi::structure"
        if t.values:
            self.enum(t)
            count = len(t.values)
            return self._ref(t.name, user_ns), f"exi::enumeration<{count}, {code_width(count)}>"
        if t.kind == "big":
            return "exi::big_integer", "exi::unbounded_integer"
        if t.kind == "bool":
            return "bool", "exi::boolean"
        if t.kind in ("string", "uri"):
            return "std::string_view", f"exi::string<{t.min_len}, {self._limit(t.max_len)}>"
        if t.kind in ("hex", "base64"):
            codec = f"exi::binary<exi::text::{t.kind}, {t.min_len}, {self._limit(t.max_len)}>"
            if t.min_len == t.max_len:
                return f"std::array<std::uint8_t, {t.min_len}>", codec
            return "exi::bytes", codec
        assert t.kind == "int"
        signed = t.lo < 0
        bits = next(
            b
            for b in (8, 16, 32, 64)
            if (t.hi < 2 ** (b - 1) and t.lo >= -(2 ** (b - 1)) if signed else t.hi < 2**b)
        )
        cpp = f"std::{'' if signed else 'u'}int{bits}_t"
        limits = f"std::numeric_limits<{cpp}>"
        lo = f"{limits}::min()" if signed and t.lo == -(2 ** (bits - 1)) else str(t.lo)
        hi = f"{limits}::max()" if t.hi == 2 ** (bits - signed) - 1 else str(t.hi)
        # EXI 7.1.5: small ranges use an n-bit offset, others a variable-length integer.
        if t.hi - t.lo + 1 <= 4096:
            return cpp, f"exi::ranged<{t.lo}, {t.hi}, {code_width(t.hi - t.lo + 1)}>"
        return cpp, f"exi::{'integer' if signed else 'uinteger'}<{lo}, {hi}>"

    @staticmethod
    def _limit(value: int) -> str:
        return "exi::unbounded" if value == UNBOUNDED else str(value)

    def enum(self, t: Simple) -> None:
        if t.name in self.done:
            return
        self.done[t.name] = None
        self._claim(t.name)
        body, name = self.bodies[t.name[0]], type_name(t.name)
        members = [_identifier(v) for v in t.values]
        if len(set(members)) != len(members):
            raise SchemaError(f"{name}: enumeration values clash in C++")
        text = [f"enum class {name} : std::uint8_t {{"]
        text += [f"    {m}," for m in members]
        text += ["};", "", f"constexpr std::string_view to_string({name} v) {{"]
        text += [f"    constexpr std::array<std::string_view, {len(members)}> names{{"]
        text += [f'        "{v}",' for v in t.values]
        text += ["    };", "    const auto i = static_cast<std::size_t>(v);"]
        text += ['    return i < names.size() ? names[i] : "?";', "}"]
        body.types.append("\n".join(text))

    def complex(self, t: Complex) -> Grammar:
        g = build(t)
        if t.name in self.done:
            # Schema sets share types. Extra substitution group members would change them.
            if g != self.done[t.name]:
                raise SchemaError(f"{t.name[1]}: differs between two schema sets")
            return g
        self._claim(t.name)
        ns, name = t.name[0], type_name(t.name)
        members, fields, xml_names, number = [], [], [], {}
        for index, e in enumerate(g.elements):
            if e.type is None:
                continue  # opaque: keeps its event code, but has no C++ member
            cpp, codec = self._value(e.type, ns)
            if e.attribute:
                codec = f"exi::attribute<{codec}>"
            member = snake(e.name[1])
            if member in (m[1] for m in members):
                raise SchemaError(f"{name}: member {member} appears twice")
            if e.max > 1:
                shape, decl = "exi::list", f"std::span<const {cpp}> {member}{{}};"
            elif not self._always_present(g, index):
                shape, decl = "exi::optional", f"std::optional<{cpp}> {member}{{}};"
            else:
                shape, decl = "exi::required", f"{cpp} {member}{{}};"
            number[index] = len(members)
            members.append((decl, member))
            fields.append(f"exi::field<&{self._full(t.name)}::{member}, {shape}, {codec}>")
            xml_names.append(e.name[1])
        self.done[t.name] = g
        body = self.bodies[ns]
        body.types.append(
            "\n".join([f"struct {name} {{"] + [f"    {d}" for d, _ in members] + ["};"])
        )
        body.grammars.append(self._table(t.name, g, fields, xml_names, number))
        self._dump(g)
        return g

    def _full(self, qname: QName) -> str:
        return f"{self.units[qname[0]].cpp_ns}::{type_name(qname)}"

    @staticmethod
    def _always_present(g: Grammar, index: int) -> bool:
        """True when no path from the first state to EE avoids this element."""
        seen, todo = set(), [0]
        while todo:
            s = todo.pop()
            if s in seen:
                continue
            seen.add(s)
            for symbol in g.states[s]:
                if symbol == END:
                    return False
                if symbol != index:
                    o = g.occurs[symbol]
                    todo += [o.again, o.more, o.done]
        return True

    def _table(self, qname, g: Grammar, fields, xml_names, number) -> str:
        symbols, states = [], []
        for s in g.states:
            states.append(f"{{{Grammar.width(s)}, {len(s)}, {len(symbols)}}}")
            for symbol in s:
                symbols.append(
                    "exi::end_element" if symbol == END
                    else str(number[symbol]) if symbol in number
                    else "exi::opaque_element"
                )
        occurs = [
            f"{{{o.min}, {self._limit(o.max)}, {o.again}, {o.more}, {o.done}}}"
            for i, o in enumerate(g.occurs)
            if i in number
        ]
        full = self._full(qname)

        def array(kind, name, items):
            return (
                f"    static constexpr std::array<{kind}, {len(items)}> {name}"
                f"{{{{{', '.join(items)}}}}};"
            )

        lines = [f"template <>", f"struct exi::grammar<{full}> {{"]
        lines += ["    using fields = exi::field_list<"]
        lines += [",\n".join(f"        {f}" for f in fields) + ">;"]
        lines += [array("std::string_view", "names", [f'"{n}"' for n in xml_names])]
        lines += [array("exi::occurs", "occurrences", occurs)]
        lines += [array("exi::state", "states", states)]
        lines += [array("std::int16_t", "symbols", symbols), "};"]
        return "\n".join(lines)

    def _dump(self, g: Grammar) -> None:
        self.dump.append(f"{type_name(g.type.name)}  <{g.type.name[0]}>")
        for i, s in enumerate(g.states):
            self.dump.append(f"  state {i} ({Grammar.width(s)} bits)")
            for code, symbol in enumerate(s):
                if symbol == END:
                    self.dump.append(f"    {code}  EE")
                    continue
                o, e = g.occurs[symbol], g.elements[symbol]
                go = f"-> {o.done}"
                if e.max > 1:
                    go = f"x{o.min}..{self._limit(o.max)} -> {o.again}/{o.more}/{o.done}"
                note = "  (opaque)" if e.type is None else ""
                self.dump.append(f"    {code}  {'AT' if e.attribute else 'SE'}({e.name[1]}) {go}{note}")
            self.dump.append(f"    {len(s)}  undeclared")
        self.dump.append("")

    # --- roots -------------------------------------------------------------

    def target(self, target: Target) -> None:
        doc, unit = document(target.schemas), target.unit
        ns = unit.uri
        roots = []
        for message in target.messages:
            element = target.schemas.element((ns, message))
            if not isinstance(element.type, Complex):
                raise SchemaError(f"{message}: a message must have a complex type")
            self.complex(element.type)
            roots.append((doc.codes[(ns, message)], message, self._ref(element.type.name, ns)))
        types = [r[2] for r in roots]
        if len(set(types)) != len(types):
            raise SchemaError(f"{ns}: two messages share one type")
        items = ",\n        ".join(types)
        body = self.bodies[ns]
        body.messages = [t.rpartition("::")[2] for t in types]
        body.types.append(
            "\n".join(
                [
                    "/// The document grammar.",
                    "struct schema {",
                    f'    static constexpr std::string_view uri = "{ns}";',
                    f"    using message = std::variant<\n        {items}>;",
                    f"    static constexpr unsigned root_bits = {doc.width};",
                    f"    static constexpr std::array<std::uint16_t, {len(roots)}> root_codes"
                    f"{{{{{', '.join(str(r[0]) for r in roots)}}}}};",
                    f"    static constexpr std::array<std::string_view, {len(roots)}> root_names"
                    f"{{{{{', '.join(chr(34) + r[1] + chr(34) for r in roots)}}}}};",
                    "};",
                ]
            )
        )
        self.dump.append(f"document <{ns}> ({doc.width} bits, {len(doc.codes)} global elements)")
        self.dump += [f"    {code}  SE({name})" for code, name, _ in roots] + [""]

    def files(self) -> dict[str, str]:
        out = {}
        for uri, unit in self.units.items():
            body = self.bodies[uri]
            if not body.types:
                continue
            banner = f"// Generated by mexido_gen. Do not edit.\n// XML namespace: {uri}\n"
            stem = unit.header.removesuffix(".hpp")

            def includes(names) -> str:
                return "".join(f'#include "{n}"\n' for n in names)

            others = sorted(body.includes)
            engine = ["v2g/exi/arena.hpp", "v2g/exi/error.hpp"] if body.messages else []
            standard = "#include <expected>\n#include <variant>\n\n" if body.messages else ""
            parts = body.types + ([self._declarations(body)] if body.messages else [])
            out[unit.header] = (
                f"{banner}#pragma once\n\n{standard}"
                + includes([*engine, "v2g/exi/types.hpp", *others])
                + f"\nnamespace {unit.cpp_ns} {{\n\nnamespace exi = ::v2g::exi;\n\n"
                + "\n\n".join(parts)
                + f"\n\n}}  // namespace {unit.cpp_ns}\n"
            )
            tables = [o.removesuffix(".hpp") + "_grammar.hpp" for o in others]
            out[f"{stem}_grammar.hpp"] = (
                f"{banner}#pragma once\n\n"
                + includes(["v2g/exi/grammar.hpp", unit.header, *tables])
                + "\nnamespace v2g {\n\n"
                + "\n\n".join(body.grammars)
                + "\n\n}  // namespace v2g\n"
            )
            for verb, definitions in self._definitions(body).items():
                out[f"{stem}_{verb}.cpp"] = (
                    banner
                    + includes(["v2g/exi/codec.hpp", f"{stem}_grammar.hpp"])
                    + f"\nnamespace {unit.cpp_ns} {{\n\n{definitions}\n\n}}  // namespace {unit.cpp_ns}\n"
                )
        return out

    _ENCODE = "std::expected<std::size_t, exi::failure> encode(const {}& message, std::span<std::uint8_t> out)"
    _DECODE = (
        "std::expected<schema::message, exi::failure> decode(std::span<const std::uint8_t> in,\n"
        "                                                    exi::arena& memory)"
    )

    def _declarations(self, body: _Body) -> str:
        lines = ["/// Writes a message to `out` and returns the number of bytes used. Allocates nothing."]
        lines += [self._ENCODE.format(m) + ";" for m in body.messages]
        lines += ["", "/// Strings, binary values and lists in the result point into `memory`."]
        return "\n".join(lines + [self._DECODE + ";"])

    def _definitions(self, body: _Body) -> dict[str, str]:
        if not body.messages:
            return {}
        encode = [
            f"{self._ENCODE.format(m)} {{\n    return exi::encode<schema>(message, out);\n}}"
            for m in body.messages
        ]
        decode = f"{self._DECODE} {{\n    return exi::decode<schema>(in, memory);\n}}"
        return {"encode": "\n\n".join(encode), "decode": decode}
