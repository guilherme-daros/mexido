# mexido

*Portuguese for "scrambled": XML goes in, tightly packed bits come out.*

An EXI codec for ISO 15118-20 in C++23. A Python generator turns the XSDs into plain structs
and `constexpr` grammar tables; a small hand-written engine interprets them.

Status: milestone 3. These messages work in both directions, without signatures:

| Header | Namespace | Messages |
|---|---|---|
| `v2g/sap.hpp` | `v2g::sap` | `supportedAppProtocolReq/Res` |
| `v2g/iso20/common_messages.hpp` | `v2g::iso20::common` | all 26 of `V2G_CI_CommonMessages.xsd` |
| `v2g/iso20/dc.hpp` | `v2g::iso20::dc` | all 10 of `V2G_CI_DC.xsd`, including BPT |
| `v2g/iso20/ac.hpp` | `v2g::iso20::ac` | all 4 of `V2G_CI_AC.xsd`, including BPT |

Each namespace has its own `decode`. The V2GTP payload type tells which one a message needs.

## Build

Needs CMake 3.25, Python 3.10 and a compiler with `std::expected` (tested: GCC 15, Clang 21).
The XSDs belong to ISO and are not included; pass the folder that holds them. JosEV's
[iso15118](https://github.com/EcoG-io/iso15118) has them in `iso15118/shared/schemas`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMEXIDO_XSD_DIR=<path to the schemas>
cmake --build build
ctest --test-dir build -j8 --output-on-failure
```

Add `-DMEXIDO_SANITIZE=ON` for the address and undefined behaviour sanitizers.

## Use

Link the CMake target `mexido`, or compile the generated sources yourself.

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

## Example

[examples/secc](examples/secc) is a simulated charger that completes charging sessions with the
car simulator of [JosEV](https://github.com/EcoG-io/iso15118), which uses the Java codec.

## Layout

| Path | Contents |
|---|---|
| `generator/mexido_gen/xsd.py` | XSD to resolved types. Rejects anything it does not understand |
| `generator/mexido_gen/grammar.py` | Types to EXI grammars |
| `generator/mexido_gen/emit.py` | Grammars to C++ |
| `include/v2g/exi/codec.hpp` | The engine; every EXI rule lives here |
| `build/generated/grammars.txt` | The grammars as text, for debugging |
| `tests/vectors/java.tsv` | Messages on which this codec and the Java one agree |
| `tools/oracle/compare.sh` | Compares fresh random messages with the Java codec (needs Docker) |

## Decisions worth knowing

- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways**: lengths, ranges and occurrence counts.
- **`xs:integer`** (X.509 serial numbers) has no size limit, so it is a `big_integer`: big-endian
  bytes and a sign.
- **Attributes** such as `Id` are ordinary struct members, placed first.
- **Choices and substitution groups**, such as the control modes, are one `std::optional` member
  per alternative. Setting none or several where the schema wants one fails with `invalid_content`.
- **Signatures** keep their event code but are rejected with `opaque_content` until milestone 4.
- **The Java codec's JSON layer** cannot express an absent `SchemaID` in `supportedAppProtocolRes`;
  it writes 0. EXIficient itself agrees with this codec.
