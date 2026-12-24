# mexido

*Portuguese for "scrambled": XML goes in, tightly packed bits come out.*

An [EXI](https://www.w3.org/TR/exi/) toolkit in C++23. `mexido generate` turns an XML schema into
plain C++ structs and `constexpr` grammar tables; a small header-only engine encodes and decodes
them. A device needs neither the schema nor any XML, and neither direction uses the heap,
exceptions or RTTI.

The goal is what [EXIficient](https://github.com/EXIficient/exificient) does, in C++, plus those
classes for small devices. **Reading and writing XML text does not work yet.**

| | |
|---|---|
| Message classes from an XSD | works, for the [XSD features below](#schemas) |
| XML ⇄ EXI with an XSD loaded at run time | planned |
| Other EXI options: strict, byte-aligned, string tables, schemaless, compression | planned |

[examples/v2g](examples/v2g) has the ISO 15118-20 messages between electric cars and chargers, a
simulated charger and a Python binding.

## Build

Needs CMake 3.25 and a compiler with `std::expected` (tested: GCC 15, Clang 21). The tool uses
[pugixml](https://pugixml.org), which CMake downloads unless it is installed.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build -j8 --output-on-failure
```

| Option | Effect |
|---|---|
| `MEXIDO_TOOL=OFF` | No command line tool, and no pugixml. For cross-compiling |
| `MEXIDO_EXAMPLES=OFF` | No V2G example |
| `MEXIDO_TESTS=OFF` | No tests |
| `MEXIDO_SANITIZE=ON` | Address and undefined behaviour sanitizers |

## Use

Say what you want in a config file:

```text
#         XML namespace         C++ namespace     header
namespace urn:example:library   library           library.hpp
namespace urn:example:people    library::people   people.hpp

schema library.xsd
message Loan Catalogue          # complete documents; *Req is every element that ends in Req
fragment Item                   # elements encoded on their own, as signatures need
```

```bash
build/mexido generate library.conf --out generated
```

That writes `generated/include` and `generated/src`. Compile the sources with mexido's `include`
folder on the path; in CMake, `mexido_add_messages(<target> <sources>)` does that.

```cpp
#include "library.hpp"

std::array<std::uint8_t, 1024> out;
auto size = encode(library::Loan{.reader = {.name = "Ada"}, .count = 1}, out);

std::array<std::byte, 4096> memory;
mexido::arena arena(memory);
auto message = library::decode(input, arena);  // expected<variant<...>, failure>
```

Messages do not own memory. When encoding, strings and lists must outlive the call. When decoding,
they point into the arena, so it must outlive the message.

To encode at compile time, include `mexido/codec.hpp` and the matching `*_grammar.hpp`, and call
`mexido::encode<library::schema>`.

## Schemas

The generator refuses what it does not understand, because a guess would produce wrong bytes.

| Works | Refused so far |
|---|---|
| `sequence`, `choice`, `any` (keeps its event code; messages with one are rejected) | `all`, `group`, repeated groups, `attributeGroup`, `anyAttribute` |
| Extension, abstract types, substitution groups | Complex restriction, `xsi:type`, repeated substitution groups, recursive types |
| Attributes, text with attributes | `nillable`, default and fixed values |
| Strings, integers, `boolean`, `anyURI`, binary types | Decimals, floats, dates, `QName`, lists, unions |
| Lengths, `minInclusive`, `maxInclusive`, string enumerations | `pattern`, other facets, other enumerations |
| `import` | `include`, `redefine` |

## Layout

| Path | Contents |
|---|---|
| `include/mexido/codec.hpp` | The engine; every EXI rule about messages lives here |
| `include/mexido/json.hpp`, `json_parse.hpp` | Messages to JSON and back, for logs and tests |
| `tool/xsd.cpp` | XSD to resolved types |
| `tool/grammar.cpp` | Types to EXI grammars |
| `tool/emit.cpp` | Grammars to C++ |
| `tests/library` | A schema with every supported construct, and what EXIficient makes of its documents |
| `examples/v2g` | ISO 15118-20 |

## Decisions worth knowing

- **EXI options** are fixed for now to those of ISO 15118: bit-packed, non-strict, no value string
  table.
- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways**: lengths, ranges and occurrence counts.
- **`xs:integer`** has no size limit, so it is a `big_integer`: big-endian bytes and a sign.
- **Attributes** are ordinary struct members, placed first.
- **Choices and substitution groups** are one `std::optional` member per alternative. Setting none
  or several where the schema wants one fails with `invalid_content`.

## License

[MIT](LICENSE)
