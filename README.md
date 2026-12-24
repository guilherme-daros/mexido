# mexido

*Portuguese for "scrambled": XML goes in, tightly packed bits come out.*

An EXI codec for ISO 15118-20 in C++23. Every message is a plain struct; `constexpr` grammar tables
describe how each one looks on the wire, and a small hand-written engine interprets them.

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

## Build

Needs CMake 3.25 and a compiler with `std::expected` (tested: GCC 15, Clang 21). The Python binding
also needs Python 3.10.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build -j8 --output-on-failure
```

| Option | Effect |
|---|---|
| `MEXIDO_SANITIZE=ON` | Address and undefined behaviour sanitizers |
| `MEXIDO_FUZZ=ON` | The fuzzer, with the sanitizers (needs Clang); run it with `tests/fuzz.sh` |
| `MEXIDO_TESTS=OFF` | No tests and no example charger |
| `MEXIDO_PYTHON=OFF` | No Python binding |
| `MEXIDO_XSD_DIR=<path>` | Adds the target `regenerate` and a test that the message classes match the schemas |

### Changing the message classes

The classes in `include/v2g` and `src/v2g` are written by `generator/mexido_gen` from the XSDs. That
is only needed again after a change to the generator or to the schemas:

```bash
cmake -S . -B build -DMEXIDO_XSD_DIR=<path to the schemas>
cmake --build build --target regenerate
```

The XSDs belong to ISO and are not included. JosEV's
[iso15118](https://github.com/EcoG-io/iso15118) has them in `iso15118/shared/schemas`.

## Use

Link the CMake target `mexido`, or compile the files in `src` yourself.

```cpp
#include "v2g/iso20/common_messages.hpp"
namespace common = v2g::iso20::common;

std::array<std::uint8_t, 1024> out;
auto size = encode(
    common::SessionSetupReq{.header = {.session_id = {}, .time_stamp = now}, .evccid = "ABC"}, out);

std::array<std::byte, 4096> memory;
v2g::exi::arena arena(memory);
auto message = common::decode(input, arena);  // expected<variant<...>, failure>
```

The engine is compiled once, inside the library. To encode at compile time, include
`v2g/exi/codec.hpp` and the matching `*_grammar.hpp`, and call `v2g::exi::encode<schema>`.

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

The build leaves a package in `build/python`. It has no dependencies.

```python
import mexido
exi = mexido.encode('{"SessionSetupReq": {...}}', "urn:iso:std:iso:15118:-20:CommonMessages")
text = mexido.decode(exi, "urn:iso:std:iso:15118:-20:CommonMessages")
```

`mexido.Codec()` can replace the Java codec in JosEV's iso15118, for ISO 15118-20 AC and DC. This
runs a session between JosEV's own charger and car in a container without Java:

```bash
python/josev/run.sh <path to iso15118> dc PNC
```

## Example

[examples/secc](examples/secc) is a simulated charger that completes charging sessions with the
car simulator of [JosEV](https://github.com/EcoG-io/iso15118), which uses the Java codec.

## Layout

| Path | Contents |
|---|---|
| `include/v2g/sap.hpp`, `xmldsig.hpp`, `iso20/*.hpp` | The message structs, and their grammar tables in `*_grammar.hpp` |
| `src/v2g/` | One encoder and one decoder per namespace |
| `generator/mexido_gen/xsd.py` | XSD to resolved types. Rejects anything it does not understand |
| `generator/mexido_gen/grammar.py` | Types to EXI grammars |
| `generator/mexido_gen/emit.py` | Grammars to C++ |
| `include/v2g/exi/codec.hpp` | The engine; every EXI rule lives here |
| `generator/grammars.txt` | The grammars as text, for debugging |
| `include/v2g/exi/json.hpp`, `json_parse.hpp` | Messages to JSON and back, for logs, tests and Python |
| `python/` | The Python binding, and JosEV sessions that use it |
| `tests/vectors/` | Messages on which this codec agrees with others; `session.tsv` is a real session |
| `tests/fuzz.cpp` | The fuzzer |
| `bench/benchmark.cpp` | Time per message of a real session |
| `tools/oracle/compare.sh` | Compares fresh random messages with the Java codec (needs Docker) |
| `tools/oracle/compare_cbexigen.sh` | The same with [libcbv2g](https://github.com/EVerest/EVerest/tree/main/lib/everest/cbv2g), EVerest's C codec |

## Speed

`build/benchmark tests/vectors/session.tsv` on an AMD Ryzen AI 7 350, GCC 15, `Release`:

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

- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways**: lengths, ranges and occurrence counts.
- **`xs:integer`** (X.509 serial numbers) has no size limit, so it is a `big_integer`: big-endian
  bytes and a sign.
- **Attributes** such as `Id` are ordinary struct members, placed first.
- **Choices and substitution groups**, such as the control modes, are one `std::optional` member
  per alternative. Setting none or several where the schema wants one fails with `invalid_content`.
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

## License

[MIT](LICENSE)
