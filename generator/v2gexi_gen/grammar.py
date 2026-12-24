"""Turns content models into EXI grammars (EXI 1.0, section 8.5.4).

A grammar is a set of states. Each state lists its first-level productions in event
code order. ISO 15118 uses non-strict EXI, so every state also reserves one more
first-level code that introduces the "undeclared" second-level productions.

Occurrence limits are kept as counters rather than expanded into one state per
occurrence: EXI only distinguishes "below minOccurs", "may repeat" and "exhausted".

Attributes are treated as elements that precede the content. That gives the event codes
of EXI 8.5.4.1.3.2, which places the attribute uses before the content model.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .xsd import Complex, Element, Group, SchemaError, SchemaSet

END = -1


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
    states: list[tuple[int, ...]] = field(default_factory=list)  # element index or END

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
        names = [(g.elements[s].name, g.elements[s].attribute) for s in symbols if s != END]
        if len(set(names)) != len(names):
            raise SchemaError(f"{type_.name[1]}: ambiguous content model")
        key = tuple(symbols)
        if key not in g.states:
            g.states.append(key)
        return g.states.index(key)

    # Schema order equals element index order; EE always comes last.
    state(sorted(first) + ([END] if nullable else []))
    for index, element in enumerate(g.elements):
        after = sorted(follow[index]) + ([END] if index in last else [])
        done = state(after)
        more = state([index] + after) if element.max > 1 else done
        again = state([index]) if element.min > 1 else done
        g.occurs.append(Occurs(max(element.min, 1), element.max, again, more, done))
    return g


@dataclass
class Document:
    """The document grammar: one code per global element of the whole schema set, plus SE(*)."""

    width: int
    codes: dict[tuple[str, str], int]


def document(schemas: SchemaSet) -> Document:
    ordered = sorted(schemas.globals, key=lambda q: (q[1], q[0]))
    return Document(code_width(len(ordered) + 1), {q: i for i, q in enumerate(ordered)})
