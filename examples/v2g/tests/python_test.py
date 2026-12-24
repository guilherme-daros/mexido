"""usage: python_test.py <folder with *.tsv vectors>"""

import json
import sys
import threading
from pathlib import Path

import mexido_v2g

SAP = "urn:iso:15118:2:2010:AppProtocol"
RES = '{"supportedAppProtocolRes":{"ResponseCode":"OK_SuccessfulNegotiation","SchemaID":1}}'


def fails(call, *args, says: str) -> None:
    try:
        call(*args)
    except mexido_v2g.EXIError as error:
        assert says in str(error), error
    else:
        raise AssertionError(f"{args} was accepted")


count = 0
for path in Path(sys.argv[1]).glob("*.tsv"):
    for line in path.read_text(encoding="utf-8").split("\n")[:-1]:
        uri, text, exi = line.split("\t")
        assert mexido_v2g.encode(text, uri).hex() == exi, line
        # The order of members and the spacing do not matter.
        shuffled = json.dumps(json.loads(text), sort_keys=True, indent=1)
        assert mexido_v2g.encode(shuffled, uri).hex() == exi, line
        root = next(iter(json.loads(text)))
        fragment = not root.endswith(("Req", "Res"))
        assert mexido_v2g.decode(bytes.fromhex(exi), uri, fragment) == text, line
        count += 1
assert count > 600, count

codec = mexido_v2g.Codec()
assert codec.encode(RES, SAP) == bytes.fromhex("80400040")
assert codec.decode(bytearray.fromhex("80400040"), SAP) == RES
assert codec.get_version().startswith("mexido ")

fails(mexido_v2g.encode, RES, "urn:nope", says="no element supportedAppProtocolRes")
fails(mexido_v2g.encode, '{"Nope":{}}', SAP, says="no element Nope")
fails(mexido_v2g.encode, "[]", SAP, says="not an object")
fails(mexido_v2g.encode, RES[:-1], SAP, says="JSON: syntax")
fails(mexido_v2g.encode, '{"supportedAppProtocolReq":{"AppProtocol":[]}}', SAP, says="EXI: invalid_content")
fails(mexido_v2g.decode, b"", SAP, says="EXI: truncated")
fails(mexido_v2g.decode, b"\x80\x40\x00", SAP, says="EXI: truncated")
fails(mexido_v2g.decode, b"\x80", "urn:iso:std:iso:15118:-20:WPT", says="unsupported namespace")

# More than the first buffer holds, in both directions.
header = {"SessionID": "00" * 8, "TimeStamp": 1}
entries = [{"Duration": i, "Power": {"Exponent": 0, "Value": i}} for i in range(2048)]
big = {"PowerDeliveryReq": {"Header": header, "EVProcessing": "Finished", "ChargeProgress": "Start",
                            "EVPowerProfile": {"TimeAnchor": 0, "EVPowerProfileEntries": {"EVPowerProfileEntry": entries},
                                               "Dynamic_EVPPTControlMode": {}}}}
common = "urn:iso:std:iso:15118:-20:CommonMessages"
assert json.loads(mexido_v2g.decode(mexido_v2g.encode(json.dumps(big), common), common)) == big

# ctypes releases the GIL, so calls really do run at the same time.
errors = []


def work():
    try:
        for _ in range(300):
            assert mexido_v2g.decode(mexido_v2g.encode(RES, SAP), SAP) == RES
    except Exception as error:  # noqa: BLE001
        errors.append(error)


threads = [threading.Thread(target=work) for _ in range(4)]
[t.start() for t in threads]
[t.join() for t in threads]
assert not errors, errors
print(f"{count} vectors checked")
