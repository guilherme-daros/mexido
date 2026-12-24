"""python -m mexido_gen --xsd-dir <dir> --out <repository> [--check]

Writes the headers to include/, the sources to src/ and the grammars, as text, to
generator/grammars.txt."""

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

# Everything in CommonMessages that has an Id, which is what a signature refers to.
SIGNED = [
    "AbsolutePriceSchedule",
    "OEMProvisioningCertificateChain",
    "PnC_AReqAuthorizationMode",
    "PriceLevelSchedule",
    "SignedInstallationData",
    "SignedMeteringData",
]

# (unit, file, messages or None for every request and response, fragments)
TARGETS = [
    (SAP, "V2G_CI_AppProtocol.xsd", ["supportedAppProtocolReq", "supportedAppProtocolRes"], []),
    (XMLSIG, "xmldsig-core-schema.xsd", [], ["SignedInfo"]),
    (COMMON, "V2G_CI_CommonMessages.xsd", None, SIGNED),
    (DC, "V2G_CI_DC.xsd", None, []),
    (AC, "V2G_CI_AC.xsd", None, []),
]

# Parts of XML signatures that Plug & Charge does not need. They keep their event codes, but a
# message that contains one is rejected.
OPAQUE = {(XMLDSIG, n) for n in ("KeyInfo", "Object", "HMACOutputLength", "XPath")}


def main() -> int:
    parser = argparse.ArgumentParser(prog="mexido_gen", description=__doc__)
    parser.add_argument("--xsd-dir", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--check", action="store_true", help="write nothing; fail if a file is out of date")
    args = parser.parse_args()

    search = [args.xsd_dir, args.xsd_dir / "iso15118_20"]
    try:
        emitter = Emitter([SAP, XMLSIG, TYPES, COMMON, DC, AC])
        for unit, file, messages, fragments in TARGETS:
            path = next((d / file for d in search if (d / file).is_file()), None)
            if path is None:
                raise SchemaError(f"cannot find {file} in {args.xsd_dir}")
            schemas = SchemaSet(path, search, OPAQUE)
            if messages is None:
                names = sorted(name for uri, name in schemas.globals if uri == unit.uri)
                messages = [n for n in names if n.endswith(("Req", "Res"))]
            emitter.target(Target(unit, schemas, messages, fragments))
        files = {("include/" if n.endswith(".hpp") else "src/") + n: t for n, t in emitter.files().items()}
        files["generator/grammars.txt"] = "\n".join(emitter.dump)
        outdated = []
        for name, text in files.items():
            path = args.out / name
            if path.is_file() and path.read_text(encoding="utf-8") == text:
                continue
            outdated.append(str(path))
            if args.check:
                continue
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        if args.check and outdated:
            print("out of date:", *outdated, sep="\n  ", file=sys.stderr)
            return 1
    except SchemaError as error:
        print(f"mexido_gen: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
