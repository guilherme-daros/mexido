# v2g-exi

An EXI codec for ISO 15118-20 in C++23. A Python generator turns the XSDs into plain structs
and `constexpr` grammar tables; a small hand-written engine interprets them.

Status: milestone 1. `supportedAppProtocolReq/Res` and `SessionSetupReq/Res` work in both directions.

## Build

Needs CMake 3.25, Python 3.10 and a compiler with `std::expected` (tested: GCC 15, Clang 21).
The XSDs belong to ISO and are not included; pass the folder that holds them.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DV2G_XSD_DIR=../iso15118/iso15118/shared/schemas
cmake --build build
ctest --test-dir build --output-on-failure
```

Add `-DV2G_SANITIZE=ON` for the address and undefined behaviour sanitizers.

## Use

```cpp
namespace common = v2g::iso20::common;

std::array<std::uint8_t, 1024> out;
auto size = v2g::exi::encode<common::schema>(
    common::SessionSetupReq{.header = {.session_id = {}, .time_stamp = now}, .evccid = "ABC"}, out);

std::array<std::byte, 4096> memory;
v2g::exi::arena arena(memory);
auto message = v2g::exi::decode<common::schema>(input, arena);  // expected<variant<...>, failure>
```

Messages do not own memory. When encoding, strings and lists must outlive the call. When decoding,
they point into the arena, so it must outlive the message.

## Layout

| Path | Contents |
|---|---|
| `generator/v2gexi_gen/xsd.py` | XSD to resolved types. Rejects anything it does not understand |
| `generator/v2gexi_gen/grammar.py` | Types to EXI grammars |
| `generator/v2gexi_gen/emit.py` | Grammars to C++ |
| `include/v2g/exi/codec.hpp` | The engine; every EXI rule lives here |
| `build/generated/grammars.txt` | The grammars as text, for debugging |
| `tests/vectors/java.tsv` | Messages on which this codec and the Java one agree |
| `tools/oracle/compare.sh` | Compares fresh random messages with the Java codec (needs Docker) |

## Decisions worth knowing

- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways**: lengths, ranges and occurrence counts.
- **Signatures** keep their event code but are rejected with `opaque_content` until milestone 4.
- **The Java codec's JSON layer** cannot express an absent `SchemaID` in `supportedAppProtocolRes`;
  it writes 0. EXIficient itself agrees with this codec.
