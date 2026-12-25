# ISO 15118-20 messages

The messages between an electric car and its charger, as an example of what
[mexido](../../README.md) makes of real schemas. Link the CMake target `mexido_v2g`.

These messages work in both directions, including their XML signatures:

| Header | Namespace | Messages |
|---|---|---|
| `v2g/sap.hpp` | `v2g::sap` | `supportedAppProtocolReq/Res` |
| `v2g/iso20/common_messages.hpp` | `v2g::iso20::common` | all 26 of `V2G_CI_CommonMessages.xsd` |
| `v2g/iso20/dc.hpp` | `v2g::iso20::dc` | all 10 of `V2G_CI_DC.xsd`, including BPT |
| `v2g/iso20/ac.hpp` | `v2g::iso20::ac` | all 4 of `V2G_CI_AC.xsd`, including BPT |
| `v2g/xmldsig.hpp` | `v2g::xmldsig` | `SignedInfo` on its own, for signing |

Each namespace has its own `decode`. The V2GTP payload type tells which one a message needs.

Not supported: wireless and pantograph charging (WPT, ACDP), Amendment 1, ISO 15118-2 and
DIN 70121.

## Use

```cpp
#include "v2g/iso20/common_messages.hpp"
namespace common = v2g::iso20::common;

std::array<std::uint8_t, 1024> out;
auto size = encode(
    common::SessionSetupReq{.header = {.session_id = {}, .time_stamp = now}, .evccid = "ABC"}, out);

std::array<std::byte, 4096> memory;
mexido::arena arena(memory);
auto message = common::decode(input, arena);  // expected<variant<...>, failure>
```

The engine is compiled once, inside the library. To encode at compile time, include
`mexido/engine/codec.hpp` and the matching `*_grammar.hpp`, and call `mexido::encode<schema>`.

Messages do not own memory. When encoding, strings and lists must outlive the call. When decoding,
they point into the arena, so it must outlive the message.

### Signatures

A signature covers the hash of an element's EXI *fragment*. `encode_fragment` produces those bytes;
hashing and ECDSA are left to your crypto library.

```cpp
auto element = encode_fragment(authorization_mode, out);   // hash this into Reference.digest_value
auto info = encode_fragment(signed_info, out);             // sign this; it goes into signature_value
```

To verify a received message, encode its element and its `SignedInfo` again in the same way.
Fragments exist for `SignedInfo` and for every element of CommonMessages that has an `Id`.

### Python

The build leaves a package in `build/examples/v2g/python`. It has no dependencies.

```python
import mexido_v2g
exi = mexido_v2g.encode('{"SessionSetupReq": {...}}', "urn:iso:std:iso:15118:-20:CommonMessages")
text = mexido_v2g.decode(exi, "urn:iso:std:iso:15118:-20:CommonMessages")
```

`mexido_v2g.Codec()` can replace the Java codec in JosEV's iso15118, for ISO 15118-20 AC and DC. This
runs a session between JosEV's own charger and car in a container without Java:

```bash
examples/v2g/python/josev/run.sh <path to iso15118> dc PNC
```

## Simulated charger

[secc](secc) completes charging sessions with the car simulator of
[JosEV](https://github.com/EcoG-io/iso15118), which uses the Java codec.

## Changing the message classes

`mexido generate` wrote the classes from the XSDs, as [mexido.conf](mexido.conf) says. That is only
needed again after a change to the generator or to the schemas:

```bash
cmake -S . -B build -DMEXIDO_XSD_DIR=<path to the schemas>
cmake --build build --target regenerate
```

The XSDs belong to ISO and are not included. JosEV's
[iso15118](https://github.com/EcoG-io/iso15118) has them in `iso15118/shared/schemas`. With
`MEXIDO_XSD_DIR` set, a test checks that the classes match the schemas.

## Layout

| Path | Contents |
|---|---|
| `include/v2g`, `src/v2g` | The generated classes |
| `grammars.txt` | Their grammars as text, for debugging |
| `python/` | The Python binding, and JosEV sessions that use it |
| `tests/vectors/` | Messages on which this codec agrees with others; `session.tsv` is a real session |
| `tests/fuzz.sh` | Runs the fuzzer (`MEXIDO_FUZZ=ON`, needs Clang) |
| `oracle/compare.sh` | Compares fresh random messages with the Java codec (needs Docker) |
| `oracle/compare_xml.sh` | Encodes random messages from XML, with mexido and with EXIficient (needs Docker) |
| `oracle/compare_cbexigen.sh` | The same with [libcbv2g](https://github.com/EVerest/EVerest/tree/main/lib/everest/cbv2g), EVerest's C codec |

## Speed

`build/examples/v2g/benchmark examples/v2g/tests/vectors/session.tsv` on an AMD Ryzen AI 7 350, GCC 15, `Release`:

| Message | Bytes | Encode | Decode |
|---|---|---|---|
| `DC_ChargeLoopReq` | 34 | 0.41 µs | 0.49 µs |
| `DC_ChargeLoopRes` | 45 | 0.63 µs | 0.72 µs |
| `SessionSetupReq` | 42 | 0.57 µs | 0.45 µs |
| `ScheduleExchangeRes` | 420 | 7.3 µs | 5.8 µs |
| `AuthorizationReq` | 2183 | 15.7 µs | 15.1 µs |

Neither direction uses the heap. `AuthorizationReq` is the largest message of the session: it carries
a certificate chain and a signature.

## Decisions worth knowing

- **Control modes** are substitution groups: one `std::optional` member per alternative.
- **Signatures** support what Plug & Charge needs. `KeyInfo`, `Object`, `XPath`, `HMACOutputLength`,
  foreign elements and text between elements keep their event codes, but a message that contains one is
  rejected with `opaque_content`. So are the abstract control modes.
- **Full lists.** After the last item that `maxOccurs` allows, the grammar has no event for another one.
  The Java codec agrees. libcbv2g as of EVerest `35361e0` refuses some messages with an exactly full
  list, such as a certificate chain with three sub-certificates
  ([cbexigen#143](https://github.com/EVerest/cbexigen/issues/143)). The archived standalone libcbv2g
  also writes different bytes for some full lists. Both refuse empty strings in their canonical form.
- **The Java codec's JSON layer** cannot express an absent `SchemaID` in `supportedAppProtocolRes`;
  it writes 0. EXIficient itself agrees with this codec.
