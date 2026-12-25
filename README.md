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
| Message classes from an XSD | works, for [most of the same](#schemas) |
| Other [EXI options](#exi-options): strict, byte-aligned, compressed, string tables, preserved items, no schema | work at run time; classes have strict and byte-aligned |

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

By default comments, processing instructions, `xsi:schemaLocation` and white space between elements
are dropped, as in EXIficient. Decoding writes values in their canonical form, so `+007` comes back as `7`.

## EXI options

Both sides must use the same options, unless the header of the stream tells them.

| Command line | `mexido::exi_options` | Effect |
|---|---|---|
| `--strict` | `strict` | Shorter, but only for what the schema declares |
| `--byte-aligned` | `byte_aligned` | Every part starts at a whole byte |
| `--compress` | `compression` | Groups similar values and compresses them with DEFLATE |
| `--pre-compress` | `pre_compression` | Only groups them, for a channel that compresses anyway |
| `--block-size <n>` | `block_size` | How many values to group at a time. Less takes less memory |
| `--keep comments,pis,dtd,prefixes,lexical` | `comments`, `processing_instructions`, `dtd`, `prefixes`, `lexical_values` | Keeps these instead of dropping them; `lexical` keeps values as they were written |
| `--strings` | `value_partition_capacity` | Repeated strings are written once |
| `--string-capacity <n>`, `--string-length <n>` | the same, `value_max_length` | Limits on the strings to remember |
| `--header` | `in_header` | Writes the options into the header |
| `--schema-id <id>` | `schema_id` | Names the schema in that header |
| `--cookie` | `cookie` | Starts the stream with `$EXI` |

The defaults are those of ISO 15118: all of them off. EXI itself, and so EXIficient, has `--strings`
on by default.

```bash
build/mexido encode tests/library/library.xsd tests/library/loan.xml --strict --strings --header --out loan.exi
build/mexido decode tests/library/library.xsd loan.exi
```

`decode` follows the options in a header whatever its own are. Write `none` in place of the schema to
encode any XML without one, or `types` to know only the built-in types, for `xsi:type`:

```bash
build/mexido encode none tests/library/loan.xml --strings --out loan.exi
```

```cpp
mexido::xml_codec codec("library.xsd", {}, {.strict = true, .in_header = true});
mexido::xml_codec any_xml(mexido::without_schema::nothing);
```

Compression pays off for documents with many similar elements; small messages can get larger. The
compressed bytes differ from those of EXIficient, because there is more than one way to compress, but
each reads those of the other.

Self-contained elements and datatype representation maps are refused.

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

A line `options strict byte-aligned header schema-id=<id> cookie`, with any of these words, sets
[EXI options](#exi-options) for all the classes. They are fixed then: a header with others is refused.

Write `-` for the XML namespace of a schema without one.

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
| A DC charging session of ISO 15118-20, both directions, Cortex-M4 | 61 KB | 0.4 / 1.8 KB | 3.2 KB |

That includes the test program. Neither has a heap: the firmware would not link if anything
allocated memory.

## Schemas

What mexido does not understand it refuses, because a guess would produce wrong bytes. The generator
refuses the schema. `encode` and `decode` only refuse documents that use such an element.

| | XML at run time | Message classes |
|---|---|---|
| `sequence`, `choice`, `all`, `group`, `attributeGroup`, `import`, `include` | yes | yes |
| Extension, restriction, substitution groups, types that contain themselves | yes | yes |
| Attributes, text with attributes, default and fixed values | yes | yes; defaults are only a comment |
| All data types except the next two, with lists, unions and enumerations | yes | yes |
| `QName`, `NOTATION` | only with `--keep prefixes` | no |
| Limits: lengths, ranges and digits of numbers, enumerations, members of a union | enforced | only lengths, ranges of integers, and enumerations |
| Size of numbers | unlimited | decimals have up to 19 digits on each side of the point; integers are 64 bits wide, or unlimited if the schema sets no limit |
| `nillable` | yes | yes, unless the type has required attributes or contains itself |
| Groups that repeat as a whole (`maxOccurs` above 1 on a `sequence`, `choice` or `group`) | yes | no |
| `any`, mixed text | yes | messages that use them are rejected |
| `anyAttribute`, `xsi:type`, elements of an abstract type | yes | no |
| Simple types as the root element | yes | no |
| `redefine`, XSD 1.1, fragments that are declared with several types | no | no |

Some rules of a schema have no influence on the bytes and are **not checked**: whether a string matches
its `pattern`, ranges of dates, enumerations of `QName`, `key`, `unique` and `ID`, and whether elements in an `any` are declared.
Classes also do not check that every required element of an `all` is there.

## Layout

| Path | Contents |
|---|---|
| `include/mexido/codec.hpp` | The engine for message classes, and how every kind of value is encoded |
| `include/mexido/json.hpp`, `json_parse.hpp` | Messages to JSON and back, for logs and tests |
| `include/mexido/xml.hpp`, `src/xml.cpp` | XML to EXI and back: the interface, and the header of a stream |
| `src/encoder.cpp`, `src/decoder.cpp` | The body of a stream |
| `src/channels.hpp`, `src/deflate.cpp` | Compression: which values go together, and DEFLATE |
| `src/strings.hpp`, `src/names.hpp` | String tables for values and for names |
| `src/xsd.cpp` | XSD to resolved types |
| `src/automaton.cpp` | Types to EXI grammars, step by step while a document is read |
| `src/values.cpp`, `src/pattern.cpp` | Values between text and bits; the characters that a pattern allows |
| `src/grammar.cpp` | Types to complete EXI grammars, for message classes |
| `tool/emit.cpp` | Grammars to C++ |
| `tests/library` | Schemas for message classes, and what EXIficient makes of their documents |
| `tests/general` | The same for XML at run time, with every supported construct |
| `tests/options` | The same with other EXI options |
| `examples/v2g` | ISO 15118-20 |
| `examples/bare_metal` | Firmware for emulated Cortex-M boards |

## Decisions worth knowing

- **EXI options** default to those of ISO 15118: bit-packed, non-strict, no value string table.
- **With `--keep dtd`**, references to entities stay references. EXIficient replaces them.
- **`NOTATION` enumerations** are written as strings, as EXI 7.2 says. EXIficient writes a number.
- **Blocks whose structure takes no bytes**, which small blocks in strict EXI can have, keep their
  values. EXIficient forgets those, and then cannot read its own output.
- **DEFLATE** is implemented here rather than taken from zlib, to have no other dependency than pugixml.
- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways**: lengths, ranges and occurrence counts.
- **`xs:integer`** has no size limit, so it is a `big_integer`: big-endian bytes and a sign.
- **Decimals, floats and dates** are structs with whole numbers in them (`mexido::decimal`, `floating`,
  `date_time`), so a device needs no floating point support. The first two have a `to_double()`.
- **`nillable` elements** are a `mexido::nillable<T>`, which is empty for `xsi:nil="true"`.
- **Types that contain themselves** are decoded up to 16 levels deep (`mexido::max_nesting`) in message
  classes, because every level takes stack, and up to 256 at run time.
- **Attributes** are ordinary struct members, placed first.
- **Choices and substitution groups** are one `std::optional` member per alternative. Setting none
  or several where the schema wants one fails with `invalid_content`.

## License

[MIT](LICENSE)
