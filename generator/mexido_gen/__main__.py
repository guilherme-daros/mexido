"""python -m mexido_gen --xsd-dir <dir> --out <dir> [--dump <file>]"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from .emit import Emitter, Target, Unit
from .xsd import SchemaError, SchemaSet

XMLDSIG = "http://www.w3.org/2000/09/xmldsig#"
V20 = "urn:iso:std:iso:15118:-20:"

SAP = Unit("urn:iso:15118:2:2010:AppProtocol", "v2g::sap", "v2g/sap.hpp")
TYPES = Unit(V20 + "CommonTypes", "v2g::iso20::types", "v2g/iso20/common_types.hpp")
COMMON = Unit(V20 + "CommonMessages", "v2g::iso20::common", "v2g/iso20/common_messages.hpp")

DC = Unit(V20 + "DC", "v2g::iso20::dc", "v2g/iso20/dc.hpp")
AC = Unit(V20 + "AC", "v2g::iso20::ac", "v2g/iso20/ac.hpp")
XMLSIG = Unit(XMLDSIG, "v2g::xmldsig", "v2g/xmldsig.hpp")

TARGETS = [
    (SAP, "V2G_CI_AppProtocol.xsd", ["supportedAppProtocolReq", "supportedAppProtocolRes"]),
    (COMMON, "V2G_CI_CommonMessages.xsd", None),
    (DC, "V2G_CI_DC.xsd", None),
    (AC, "V2G_CI_AC.xsd", None),
]

# Milestone 4 replaces this: the signature is recognised on the wire but not decoded.
OPAQUE = {(XMLDSIG, "Signature")}


def main() -> int:
    parser = argparse.ArgumentParser(prog="mexido_gen", description=__doc__)
    parser.add_argument("--xsd-dir", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--dump", type=Path, help="also write the grammars as text")
    args = parser.parse_args()

    search = [args.xsd_dir, args.xsd_dir / "iso15118_20"]
    try:
        emitter = Emitter([SAP, XMLSIG, TYPES, COMMON, DC, AC])
        for unit, file, messages in TARGETS:  # None: every request and response
            path = next((d / file for d in search if (d / file).is_file()), None)
            if path is None:
                raise SchemaError(f"cannot find {file} in {args.xsd_dir}")
            schemas = SchemaSet(path, search, OPAQUE)
            if messages is None:
                names = sorted(name for uri, name in schemas.globals if uri == unit.uri)
                messages = [n for n in names if n.endswith(("Req", "Res"))]
            emitter.target(Target(unit, schemas, messages))
        for name, text in emitter.files().items():
            path = args.out / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        if args.dump:
            args.dump.write_text("\n".join(emitter.dump), encoding="utf-8")
    except SchemaError as error:
        print(f"mexido_gen: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
