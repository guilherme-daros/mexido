"""Loads XSD files into a small resolved model.

Only the constructs used by the ISO 15118 schemas are understood. Anything else
raises SchemaError, so a schema change can never silently produce wrong bytes.
"""

from __future__ import annotations

import xml.etree.ElementTree as ET
from dataclasses import dataclass, field, replace
from pathlib import Path
from typing import Optional

XS = "http://www.w3.org/2001/XMLSchema"
QName = tuple[str, str]  # (namespace, local name)
UNBOUNDED = 0xFFFFFFFF
WILDCARD: QName = ("", "*")


class SchemaError(Exception):
    pass


@dataclass(frozen=True)
class Simple:
    kind: str  # string | uri | bool | int | big | hex | base64
    name: Optional[QName] = None
    lo: Optional[int] = None
    hi: Optional[int] = None
    min_len: int = 0
    max_len: int = UNBOUNDED
    values: tuple[str, ...] = ()


@dataclass
class Element:
    name: QName
    type: object  # Simple | Complex | None: has an event code, but cannot be read or written
    min: int = 1
    max: int = 1
    attribute: bool = False  # an attribute is an optional or required leaf before the content
    text: bool = False  # the character content of an element that also has attributes


@dataclass
class Group:
    kind: str  # sequence | choice
    items: list = field(default_factory=list)  # Element | Group
    min: int = 1


@dataclass
class Complex:
    name: QName
    content: Group
    attributes: list[Element] = field(default_factory=list)
    abstract: bool = False
    mixed: bool = False  # text may appear between the elements; it cannot be read or written


_INT_RANGES = {
    "byte": (-(2**7), 2**7 - 1),
    "short": (-(2**15), 2**15 - 1),
    "int": (-(2**31), 2**31 - 1),
    "long": (-(2**63), 2**63 - 1),
    "unsignedByte": (0, 2**8 - 1),
    "unsignedShort": (0, 2**16 - 1),
    "unsignedInt": (0, 2**32 - 1),
    "unsignedLong": (0, 2**64 - 1),
}
_BUILTINS = {
    "string": "string",
    "ID": "string",
    "anyURI": "uri",
    "boolean": "bool",
    "integer": "big",
    "hexBinary": "hex",
    "base64Binary": "base64",
}


def _tag(node) -> str:
    return node.tag.removeprefix(f"{{{XS}}}") if isinstance(node.tag, str) else ""


def _children(node):
    return [c for c in node if _tag(c) not in ("annotation", "")]


class SchemaSet:
    """All schemas reachable from one main XSD: exactly what EXI builds grammars from."""

    def __init__(self, main: Path, search: list[Path], opaque: set[QName]):
        self.opaque = opaque  # elements that keep their event code but have no content model
        self.globals: set[QName] = set()
        self.declared: dict[QName, list[ET.Element]] = {}  # every named element, at any depth
        self.target_ns = ""
        self._nodes: dict[tuple[str, QName], ET.Element] = {}
        self._prefixes: dict[int, dict[str, str]] = {}
        self._types: dict[QName, object] = {}
        self._in_progress: set[QName] = set()
        self._search = search
        self._qualified_attributes: dict[str, bool] = {}
        self._loaded: set[str] = set()
        self.target_ns = self._load(main)
        self._substitutes: dict[QName, list[QName]] = {}  # head -> direct members
        for (kind, qname), node in self._nodes.items():
            if kind == "element" and node.get("substitutionGroup"):
                head = self._qname(node, node.get("substitutionGroup"))
                self._substitutes.setdefault(head, []).append(qname)

    # --- loading -----------------------------------------------------------

    def _load(self, path: Path) -> str:
        prefixes: dict[str, str] = {}
        root = None
        for event, item in ET.iterparse(path, events=("start-ns", "end")):
            if event == "start-ns":
                prefix, uri = item
                if prefixes.setdefault(prefix, uri) != uri:
                    raise SchemaError(f"{path}: prefix '{prefix}' is bound twice")
            else:
                root = item
        ns = root.get("targetNamespace", "")
        self._loaded.add(path.name)
        self._qualified_attributes[ns] = root.get("attributeFormDefault") == "qualified"
        for node in root.iter():
            self._prefixes[id(node)] = prefixes
            if _tag(node) == "element" and node.get("name"):
                self.declared.setdefault((ns, node.get("name")), []).append(node)
        self._keep = getattr(self, "_keep", []) + [root]  # ids stay valid while roots live
        for node in _children(root):
            kind = _tag(node)
            if kind == "import":
                name = Path(node.get("schemaLocation")).name
                if name not in self._loaded:
                    self._load(self._find(name))
            elif kind in ("element", "complexType", "simpleType"):
                qname = (ns, node.get("name"))
                self._nodes[("type" if kind != "element" else kind, qname)] = node
                if kind == "element":
                    self.globals.add(qname)
            else:
                raise SchemaError(f"{path}: unsupported top-level <{kind}>")
        return ns

    def _find(self, name: str) -> Path:
        for directory in self._search:
            if (directory / name).is_file():
                return directory / name
        raise SchemaError(f"cannot find imported schema {name}")

    def _qname(self, node, text: str) -> QName:
        prefix, _, local = text.rpartition(":")
        prefixes = self._prefixes[id(node)]
        if prefix not in prefixes:
            if prefix:
                raise SchemaError(f"unknown prefix in '{text}'")
            return ("", local)
        return (prefixes[prefix], local)

    # --- resolving ---------------------------------------------------------

    def element(self, qname: QName) -> Element:
        return self._element(self._nodes[("element", qname)], qname[0])

    def fragment_element(self, qname: QName) -> Element:
        """An element that may start a fragment, wherever the schema declares it."""
        nodes = self.declared.get(qname)
        if not nodes:
            raise SchemaError(f"{qname[1]}: no such element")
        types = {self._qname(n, n.get("type")) if n.get("type") else id(n) for n in nodes}
        if len(types) != 1:  # EXI 8.5.3 would need a relaxed grammar
            raise SchemaError(f"{qname[1]}: declared with several types")
        return Element(qname, self._element(nodes[0], qname[0]).type)

    def _reference(self, node, ns: str) -> Element | Group:
        """An element particle. A substitution group head stands for all of its members."""
        head = self._qname(node, node.get("ref")) if node.get("ref") else None
        if head not in self._substitutes:
            return self._element(node, ns)
        if node.get("maxOccurs", "1") != "1":
            raise SchemaError(f"{head[1]}: repeated substitution groups are not supported")
        members, todo = [], [head]
        while todo:
            members.append(todo.pop())
            todo += self._substitutes.get(members[-1], [])
        members.sort(key=lambda q: (q[1], q[0]))  # EXI 8.5.4.1.6
        out = Group("choice", min=int(node.get("minOccurs", 1)))
        for qname in members:
            target = self._nodes[("element", qname)]
            if target.get("abstract") == "true":
                continue
            type_ = self.type(self._qname(target, target.get("type")))
            if isinstance(type_, Complex) and type_.abstract:
                # Counts for the event codes, but no valid document contains it.
                out.items.append(Element(qname, None))
            else:
                out.items.append(self._element(target, qname[0]))
        return out

    def _element(self, node, ns: str) -> Element:
        lo, hi = self._occurs(node)
        if node.get("ref"):
            qname = self._qname(node, node.get("ref"))
            target = self._nodes[("element", qname)]
        else:
            qname, target = (ns, node.get("name")), node
        if qname in self.opaque:
            return Element(qname, None, lo, hi)
        if target.get("abstract") == "true":
            raise SchemaError(f"{qname[1]}: abstract element without substitutes")
        if target.get("nillable") or target.get("default") or target.get("fixed"):
            raise SchemaError(f"{qname[1]}: nillable/default/fixed are not supported")
        if target.get("type"):
            type_ = self.type(self._qname(target, target.get("type")))
            if isinstance(type_, Complex) and type_.abstract:
                raise SchemaError(f"{qname[1]}: elements of an abstract type need xsi:type")
            return Element(qname, type_, lo, hi)
        inline = [c for c in _children(target) if _tag(c) in ("complexType", "simpleType")]
        if len(inline) != 1:
            raise SchemaError(f"{qname[1]}: element without a type")
        return Element(qname, self._define(inline[0], qname), lo, hi)

    def type(self, qname: QName):
        if qname[0] == XS:
            local = qname[1]
            if local in _INT_RANGES:
                lo, hi = _INT_RANGES[local]
                return Simple("int", lo=lo, hi=hi)
            if local in _BUILTINS:
                return Simple(_BUILTINS[local])
            raise SchemaError(f"unsupported built-in type xs:{local}")
        if qname not in self._types:
            if qname in self._in_progress:
                raise SchemaError(f"{qname[1]}: recursive types are not supported")
            self._in_progress.add(qname)
            self._types[qname] = self._define(self._nodes[("type", qname)], qname)
            self._in_progress.discard(qname)
        return self._types[qname]

    def _define(self, node, qname: QName):
        if _tag(node) == "simpleType":
            return self._simple(node, qname)
        attributes: list[Element] = []
        content = self._complex_content(node, qname, attributes)
        attributes.sort(key=lambda a: (a.name[1], a.name[0]))  # EXI 8.5.4.1.3.2
        mixed = node.get("mixed") == "true"
        return Complex(qname, content, attributes, node.get("abstract") == "true", mixed)

    def _simple(self, node, qname: QName) -> Simple:
        (restriction,) = _children(node)
        if _tag(restriction) != "restriction":
            raise SchemaError(f"{qname[1]}: unsupported <{_tag(restriction)}>")
        base = self.type(self._qname(restriction, restriction.get("base")))
        if base.kind == "big":
            raise SchemaError(f"{qname[1]}: restrictions of xs:integer are not supported")
        facts = dict(base.__dict__, name=qname)
        values = []
        for facet in _children(restriction):
            kind, value = _tag(facet), facet.get("value")
            if kind == "enumeration":
                values.append(value)
            elif kind == "minInclusive":
                facts["lo"] = int(value)
            elif kind == "maxInclusive":
                facts["hi"] = int(value)
            elif kind == "minLength":
                facts["min_len"] = int(value)
            elif kind == "maxLength":
                facts["max_len"] = int(value)
            elif kind == "length":
                facts["min_len"] = facts["max_len"] = int(value)
            else:
                # e.g. xs:pattern would switch EXI to a restricted character set
                raise SchemaError(f"{qname[1]}: unsupported facet {kind}")
        if values:
            if base.kind != "string":
                raise SchemaError(f"{qname[1]}: only string enumerations are supported")
            facts["values"] = tuple(values)
        return Simple(**facts)

    def _complex_content(self, node, qname: QName, attributes: list[Element]) -> Group:
        name = qname[1]
        out = Group("sequence")
        for child in _children(node):
            kind = _tag(child)
            if kind in ("sequence", "choice"):
                out.items.append(self._group(child, qname))
            elif kind == "complexContent":
                (ext,) = _children(child)
                if _tag(ext) != "extension":
                    raise SchemaError(f"{name}: unsupported <{_tag(ext)}>")
                base = self.type(self._qname(ext, ext.get("base")))
                if base.mixed or node.get("mixed") or child.get("mixed"):
                    raise SchemaError(f"{name}: extended mixed content is not supported")
                out.items.append(base.content)
                attributes += base.attributes
                out.items.append(self._complex_content(ext, qname, attributes))
            elif kind == "simpleContent":
                (ext,) = _children(child)
                if _tag(ext) != "extension":
                    raise SchemaError(f"{name}: unsupported <{_tag(ext)}>")
                base = self.type(self._qname(ext, ext.get("base")))
                if not isinstance(base, Simple):
                    raise SchemaError(f"{name}: extends another simpleContent")
                # Empty text would be written as a missing event. The only such type is
                # SignatureValue, and an empty signature is not worth a second form.
                base = replace(base, min_len=max(base.min_len, 1))
                out.items.append(Element(("", "value"), base, text=True))
                rest = self._complex_content(ext, qname, attributes)
                if rest.items:
                    raise SchemaError(f"{name}: elements in simpleContent")
            elif kind == "attribute":
                attributes.append(self._attribute(child, qname))
            else:
                raise SchemaError(f"{name}: unsupported <{kind}>")
        return out

    def _attribute(self, node, owner: QName) -> Element:
        name, use = node.get("name"), node.get("use", "optional")
        plain = {"name", "type", "use"} >= set(node.keys()) and name and node.get("type")
        if not plain or use not in ("optional", "required"):
            raise SchemaError(f"{owner[1]}: unsupported attribute declaration")
        type_ = self.type(self._qname(node, node.get("type")))
        if not isinstance(type_, Simple):
            raise SchemaError(f"{owner[1]}: attribute {name} needs a simple type")
        ns = owner[0] if self._qualified_attributes[owner[0]] else ""
        return Element((ns, name), type_, int(use == "required"), 1, attribute=True)

    def _group(self, node, qname: QName) -> Group:
        out = Group(_tag(node), min=int(node.get("minOccurs", 1)))
        for child in _children(node):
            kind = _tag(child)
            if kind == "element":
                out.items.append(self._reference(child, qname[0]))
            elif kind in ("sequence", "choice"):
                out.items.append(self._group(child, qname))
            elif kind == "any":
                if child.get("namespace", "##any") not in ("##any", "##other"):
                    raise SchemaError(f"{qname[1]}: unsupported wildcard")
                out.items.append(Element(WILDCARD, None, *self._occurs(child)))
            else:
                raise SchemaError(f"{qname[1]}: unsupported <{kind}>")
        # Repeating changes the grammar only after the first item, which cannot be passed
        # when nothing in the group can be read or written.
        opaque = all(isinstance(i, Element) and i.type is None for i in out.items)
        if node.get("maxOccurs", "1") != "1" and not opaque:
            raise SchemaError(f"{qname[1]}: repeated groups are not supported")
        return out

    @staticmethod
    def _occurs(node) -> tuple[int, int]:
        hi = node.get("maxOccurs", "1")
        return int(node.get("minOccurs", 1)), UNBOUNDED if hi == "unbounded" else int(hi)
