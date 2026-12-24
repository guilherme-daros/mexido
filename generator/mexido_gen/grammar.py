"""Turns content models into EXI grammars (EXI 1.0, section 8.5.4).

A grammar is a set of states. Each state lists its first-level productions in event
code order. ISO 15118 uses non-strict EXI, so every state also reserves one more
first-level code that introduces the "undeclared" second-level productions.

Occurrence limits are kept as counters rather than expanded into one state per
occurrence: EXI only distinguishes "below minOccurs", "may repeat" and "exhausted".

Attributes are treated as elements that precede the content. That gives the event codes
of EXI 8.5.4.1.3.2, which places the attribute uses before the content model.

Wildcards and mixed text take up event codes, in the order of EXI 8.5.4.3, but are not
followed any further: the codec rejects them.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .xsd import WILDCARD, Complex, Element, Group, SchemaError, SchemaSet

END = -1
MIXED = -2  # character data between elements


def code_width(count: int) -> int:
    """Bits needed for an n-bit integer that can take `count` values."""
    return (count - 1).bit_length()


@dataclass
class Occurs:
    """Where to go after one more occurrence of an element."""

    min: int
    max: int
    again: int  # count < min
    more: int  # min <= count < max
    done: int  # count == max


@dataclass
class Grammar:
    type: Complex
    elements: list[Element] = field(default_factory=list)
    occurs: list[Occurs] = field(default_factory=list)
    states: list[tuple[int, ...]] = field(default_factory=list)  # element index, END or MIXED

    @staticmethod
    def width(state: tuple[int, ...]) -> int:
        return code_width(len(state) + 1)


def build(type_: Complex) -> Grammar:
    g = Grammar(type_)
    follow: dict[int, set[int]] = {}

    def visit(node) -> tuple[bool, set[int], set[int]]:  # nullable, first, last
        if isinstance(node, Element):
            if node.max == 0:
                return True, set(), set()
            index = len(g.elements)
            g.elements.append(node)
            follow[index] = set()
            return node.min == 0, {index}, {index}
        assert isinstance(node, Group)
        if node.kind == "choice":
            parts = [visit(i) for i in node.items]
            nullable = any(p[0] for p in parts) or not parts
            first = set().union(*(p[1] for p in parts))
            last = set().union(*(p[2] for p in parts))
        else:
            nullable, first, last = True, set(), set()
            for item in node.items:
                n, f, l = visit(item)
                for index in last:
                    follow[index] |= f
                first = first | f if nullable else first
                last = last | l if n else l
                nullable = nullable and n
        return nullable or node.min == 0, first, last

    nullable, first, last = visit(Group("sequence", [*type_.attributes, type_.content]))

    def state(symbols: list[int]) -> int:
        elements = [s for s in symbols if s != END]
        names = [(g.elements[s].name, g.elements[s].attribute) for s in elements]
        if len(set(names)) != len(names):
            raise SchemaError(f"{type_.name[1]}: ambiguous content model")
        # SE(qname) comes before SE(*), then EE, then untyped CH.
        key = tuple(sorted(elements, key=lambda s: (g.elements[s].name == WILDCARD, s)))
        key += (END,) if END in symbols else ()
        # Text belongs to the content, which starts after the last required attribute.
        if type_.mixed and not any(g.elements[s].attribute and g.elements[s].min for s in elements):
            key += (MIXED,)
        if key not in g.states:
            g.states.append(key)
        return g.states.index(key)

    # Schema order equals element index order.
    state(sorted(first) + ([END] if nullable else []))
    for index, element in enumerate(g.elements):
        after = sorted(follow[index]) + ([END] if index in last else [])
        done = state(after)
        more = state([index] + after) if element.max > 1 else done
        again = state([index]) if element.min > 1 else done
        g.occurs.append(Occurs(max(element.min, 1), element.max, again, more, done))
    return g


@dataclass
class Roots:
    """The event codes that start a stream, and for fragments the one that ends it."""

    width: int
    codes: dict[tuple[str, str], int]
    end: int | None = None


def _numbered(names) -> dict[tuple[str, str], int]:
    return {q: i for i, q in enumerate(sorted(names, key=lambda q: (q[1], q[0])))}


def document(schemas: SchemaSet) -> Roots:
    """EXI 8.5.1: one code per global element of the whole schema set, plus SE(*)."""
    codes = _numbered(schemas.globals)
    return Roots(code_width(len(codes) + 1), codes)


def fragment(schemas: SchemaSet) -> Roots:
    """EXI 8.5.2: one code per element name declared anywhere, plus SE(*) and ED."""
    codes = _numbered(schemas.declared)
    return Roots(code_width(len(codes) + 2), codes, len(codes) + 1)
