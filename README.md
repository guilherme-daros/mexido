# mexido

*Portuguese for "scrambled": XML goes in, tightly packed bits come out.*

An [EXI](https://www.w3.org/TR/exi/) toolkit in C++23, for two situations:

- **On a computer**, it loads an XML schema at run time and turns XML into EXI and back, like
  [EXIficient](https://github.com/EXIficient/exificient) does in Java.
- **On a small device**, `mexido generate` turns the schema into plain C++ structs and `constexpr`
  grammar tables beforehand; a header-only engine encodes and decodes them. The device needs neither
  the schema nor any XML, and neither direction uses the heap, exceptions or RTTI.

Both give the same bytes.

| | |
|---|---|
| XML ⇄ EXI with an XSD loaded at run time | works, for the [XSD features below](#schemas) |
| Message classes from an XSD | works, for the same features |
| Other EXI options: strict, byte-aligned, string tables, schemaless, compression | planned |

[examples/bare_metal](examples/bare_metal) runs message classes on emulated microcontrollers.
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
| `MEXIDO_TOOL=OFF` | No command line tool, no XML library and no pugixml. For cross-compiling |
| `MEXIDO_EXAMPLES=OFF` | No V2G example |
| `MEXIDO_TESTS=OFF` | No tests |
| `MEXIDO_SANITIZE=ON` | Address and undefined behaviour sanitizers |
| `MEXIDO_FUZZ=ON` | The fuzzers, with the sanitizers (needs Clang) |

## XML to EXI and back

```bash
build/mexido encode tests/library/library.xsd tests/library/loan.xml --out loan.exi
build/mexido decode tests/library/library.xsd loan.exi
```

`--pretty` makes `decode` indent its output. `--hex` reads and writes the EXI side as hexadecimal text, `-` is standard input, and `--fragment`
handles one element on its own. In C++, link the CMake target `mexido_xml`:

```cpp
#include "mexido/xml.hpp"

mexido::xml_codec codec("library.xsd");
std::vector<std::uint8_t> exi = codec.encode(xml);
std::string back = codec.decode(exi);  // layout::pretty indents
```

It throws `schema_error` or `document_error`, which say what is wrong and where:

```text
line 4, in Balance: '70000' is not between -32768 and 32767
```

As in EXIficient, comments, processing instructions, `xsi:schemaLocation` and white space between
elements are dropped. Decoding writes values in their canonical form, so `+007` comes back as `7`.

## Message classes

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

### On a microcontroller

Compile with `-Os -ffunction-sections` and link with `--gc-sections`, which drops the messages that
are never used. [examples/bare_metal](examples/bare_metal) measures this on Cortex-M:

| Firmware | Flash | Stack to encode / decode | Decoding buffer |
|---|---|---|---|
| The library example, both directions, Cortex-M0 | 10 KB | 0.5 / 0.6 KB | 52 bytes |
| A DC charging session of ISO 15118-20, both directions, Cortex-M4 | 62 KB | 0.4 / 1.8 KB | 3.2 KB |

That includes the test program. Neither has a heap: the firmware would not link if anything
allocated memory.

## Schemas

What mexido does not understand it refuses, because a guess would produce wrong bytes. The generator
refuses the schema. `encode` and `decode` only refuse documents that use such an element.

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
| `include/mexido/codec.hpp` | The engine for message classes, and how every kind of value is encoded |
| `include/mexido/json.hpp`, `json_parse.hpp` | Messages to JSON and back, for logs and tests |
| `include/mexido/xml.hpp`, `src/xml.cpp` | XML to EXI and back |
| `src/xsd.cpp` | XSD to resolved types |
| `src/grammar.cpp` | Types to EXI grammars |
| `tool/emit.cpp` | Grammars to C++ |
| `tests/library` | A schema with every supported construct, and what EXIficient makes of its documents |
| `examples/v2g` | ISO 15118-20 |
| `examples/bare_metal` | Firmware for emulated Cortex-M boards |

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
