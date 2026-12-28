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
| Other [EXI options](#exi-options): strict, byte-aligned, compressed, string tables, preserved items, no schema | work at run time; classes have strict, byte-aligned, compression and representations |

[examples/bare_metal](examples/bare_metal) runs message classes on emulated microcontrollers.
[examples/v2g](examples/v2g) has the ISO 15118-20 messages between electric cars and chargers, a
simulated charger and a Python binding.

## Build

Needs CMake 3.25 and a compiler with `std::expected` (tested: GCC 15, Clang 21). For classes with more than
256 messages in one namespace, a Clang with a low limit needs `-fbracket-depth=1024`. The tool uses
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
handles elements on their own: one, several or none. In C++, link the CMake target `mexido_xml`:

```cpp
#include "mexido/xml/codec.hpp"

mexido::xml_codec codec("library.xsd");
std::vector<std::uint8_t> exi = codec.encode(xml);
std::string back = codec.decode(exi);  // layout::pretty indents
```

It throws `schema_error` or `document_error`, which say what is wrong and where. This one needs the
option [`validate`](#documents-that-do-not-follow-the-schema):

```text
line 4, in Balance: '70000' is not between -32768 and 32767
```

By default comments, processing instructions, `xsi:schemaLocation` and white space between elements
are dropped, as in EXIficient. Decoding writes values in their canonical form, so `+007` comes back as `7`.

## EXI options

Both sides must use the same options, unless the header of the stream tells them.

| Command line | `mexido::exi_options` | Effect |
|---|---|---|
| `--strict` | `strict` | Shorter, but cannot write [everything that the schema does not declare](#documents-that-do-not-follow-the-schema) |
| `--validate` | `validate` | Refuses documents that [do not follow the schema](#documents-that-do-not-follow-the-schema). Never in the header |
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
| `--represent <type>=<other>` | `representations` | [Writes values of a type like those of another](#types-that-are-written-like-others) |
| `--self-contained`, `--contain <element>` | `self_contained`, `self_contained_elements` | Elements that can be [read on their own](#self-contained-elements) |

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

### Types that are written like others

`--represent` chooses how the values of a simple type, and of those derived from it, are written
(EXI calls this a datatype representation map). `string` keeps the text of a decimal exactly:

```bash
build/mexido encode prices.xsd prices.xml --represent xs:decimal=string --represent '{urn:shop}size=integer'
```

A type is `xs:decimal`, `{namespace}name`, or just `name` if it has no namespace. The others to choose from are
`string`, `boolean`, `decimal`, `double`, `integer`, `base64Binary`, `hexBinary`, `dateTime`, `time`,
`date`, `gYearMonth`, `gYear`, `gMonthDay`, `gDay` and `gMonth`. A value that would come back as
another one is refused. Of the types derived from it, those that EXI writes in a way of their own need
their own `--represent`: that of `xs:decimal` does not change `xs:integer`, or what is derived from that.

### Self-contained elements

`--contain` writes every element of a name so that it can be read without what comes before it, to
pick single records out of a large file. `--list` shows where they are, `--at` reads the one that
begins at a byte:

```bash
build/mexido encode none log.xml --contain line --header --out log.exi
build/mexido decode none log.exi --list
build/mexido decode none log.exi --at 57
```

```cpp
mexido::xml_codec codec("log.xsd", {}, {.self_contained = true, .self_contained_elements = {{"urn:log", "line"}}});
for (const auto& found : codec.self_contained_elements(exi)) codec.decode_element(exi, found.begin);
```

This costs some bytes for each, and does not work with `--strict` or compression. Elements that the
schema declares with several types cannot be self-contained.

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

A line `options strict byte-aligned compress pre-compress header schema-id=<id> cookie`, with any of these words, sets
[EXI options](#exi-options) for all the classes. They are fixed then: a header with others is refused.
`represent=<type>=<other>` works there too, and changes the C++ type: `represent=xs:decimal=string`
makes decimals a `std::string_view`. The limits of the original type are not checked then.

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

To encode at compile time, include `mexido/engine/codec.hpp` and the matching `*_grammar.hpp`, and call
`mexido::encode<library::schema>`.

### Compressed messages

With `options compress` or `pre-compress`, `encode` needs some memory to work in, which it gives back:

```cpp
std::array<std::byte, 4096> work;
mexido::arena scratch(work);
auto size = encode(message, out, scratch);
```

For `pre-compress` that is a table of the kinds of elements and attributes that have a value: 256
bytes for up to 16 kinds, 512 for up to 32, and so on. For `compress` it is also 2 KB, and what the
message takes with `pre-compress`, which can be several times its size without either option, as
nothing shares a byte. The arena for `decode` needs all that on top of the message, except for the 2 KB.
Too little of it is the error `arena_full`.

The values of each kind are together in the stream, so a message is gone through once for each of
them: compression takes several times as long. It uses the codes of DEFLATE that need no
description, which suits small messages; `mexido encode` makes large ones smaller. Messages with a
million values or more are refused, and so is another `blockSize`.

### On a microcontroller

Compile with `-Os -ffunction-sections` and link with `--gc-sections`, which drops the messages that
are never used. [examples/bare_metal](examples/bare_metal) measures this on Cortex-M:

| Firmware | Flash | Stack to encode / decode | Decoding buffer |
|---|---|---|---|
| The library example, both directions, Cortex-M0 | 10 KB | 0.5 / 0.6 KB | 52 bytes |
| The same classes with compression, one message in both directions, Cortex-M0 | 15 KB | 0.7 / 2.3 KB | 4.2 KB for 12 items |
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
| Limits: lengths, ranges and digits of numbers, enumerations, members of a union | enforced with `--validate` | only lengths, ranges of integers, and enumerations |
| Size of numbers | up to 5,000 digits | decimals have up to 19 digits on each side of the point; integers are 64 bits wide, or unlimited if the schema sets no limit |
| `nillable` | yes | yes, unless the type has required attributes or contains itself |
| Groups that repeat as a whole (`maxOccurs` above 1 on a `sequence`, `choice` or `group`) | yes | no |
| `any`, mixed text | yes | messages that use them are rejected |
| `anyAttribute`, `xsi:type`, abstract types and elements | yes | no |
| `redefine` | yes | yes |
| Fragments with an element that is declared with several types | yes | no |
| Simple types as the root element | yes | no |
| XSD 1.1, which EXI does not use | no | no |

### Documents that do not follow the schema

EXI can write any document with any schema: what the schema does not expect just takes more room. So
unknown elements and attributes, missing ones, and values that are not of their type (`<Count>many</Count>`)
come back as they were. This only works at run time, not in message classes. Two options change that:

- `--validate` refuses such documents, both when writing and when reading. It does not change the bytes
  of valid ones. Use it if a wrong document is a mistake that you want to hear about.
- `--strict` makes all documents shorter, and must be the same on both sides. It only refuses what strict EXI has no
  way to write: elements and attributes that are missing or not declared at that place, and values that are
  not of their type. A number that is out of range is usually still written, unless you add `--validate`.

Even with `--validate`, some rules of a schema have no influence on the bytes and are **not checked**: whether a string matches
its `pattern`, ranges of dates, enumerations of `QName`, `key`, `unique` and `ID`, and whether elements in an `any` are declared.
In a fragment, or with `--contain`, an element whose name is declared with several types is refused with
`--validate`, because nothing says which of them applies.
Classes also do not check that every required element of an `all` is there.

## The test suite of the W3C

The working group that made EXI has a [suite of 3,080 cases](https://github.com/w3c/exi-testsuite), with the
streams that EXIficient, OpenEXI and Canon's implementation made of them. mexido reads all of those
streams and writes its own. It is not part of `ctest`, because the suite is a separate download:

```bash
git clone https://github.com/w3c/exi-testsuite
```

```bash
python3 -I tests/w3c/run.py build/mexido exi-testsuite
```

It prints what differs. The differences that are known and intended are listed with their reasons at `EXPECTED` in
[run.py](tests/w3c/run.py). Differences that are only white space are counted, because the others drop it in
different places. Anything else is a failure, and there is none.

## Layout

| Path | Contents |
|---|---|
| `include/mexido/engine` | All that a device needs: the engine for message classes (`codec`, and `compressed` for those with compression), and the types they are made of |
| `include/mexido/json` | Messages to JSON and back, for logs and tests |
| `include/mexido/xml` | XML to EXI and back with a schema at run time, for computers |
| `src/schema` | XSD to resolved types (`xsd`); types to EXI grammars, step by step for documents (`automaton`) or complete for message classes (`grammar`); characters that a `pattern` allows |
| `src/values` | Values between text and bits; string tables for values (`strings`) and for names (`names`); types that are written like others (`representations`) |
| `src/compression` | DEFLATE, and which values go together (`channels`) |
| `src/codec` | A whole stream: its header (`xml`) and its body (`encoder`, `decoder`) |
| `tool/emit.cpp` | Grammars to C++ |
| `tests/library` | Schemas for message classes, and what EXIficient makes of their documents |
| `tests/general` | The same for XML at run time, with every supported construct |
| `tests/options` | The same with other EXI options |
| `tests/w3c` | Runs the [test suite of the W3C](#the-test-suite-of-the-w3c) |
| `examples/v2g` | ISO 15118-20 |
| `examples/bare_metal` | Firmware for emulated Cortex-M boards |

## Decisions worth knowing

- **EXI options** default to those of ISO 15118: bit-packed, non-strict, no value string table.
- **Entities** that a document declares itself are replaced by their text, or stay references with `--keep dtd`.
  Without it, a document whose DTD has default attributes or parameter entities is refused, because
  leaving those out would change it. External files are never read.
- **`QName` values** need `--keep prefixes` to be written: a prefix means nothing without its declaration.
- **`redefine`** gives a changed type one name. EXIficient has a second one for the original, so streams
  that contain an `xsi:type` can differ.
- **`NOTATION` enumerations** are written as strings, as EXI 7.2 says. EXIficient writes a number.
- **Representing a type like another** changes only values of that type. EXIficient then also writes
  other types without their short forms, and strings with a `pattern` too, so the two may differ.
- **Self-contained elements with `--keep prefixes`** repeat the namespace declarations around them.
  EXIficient leaves them out, so prefixes inside may mean nothing.
- **Blocks whose structure takes no bytes**, which small blocks in strict EXI can have, keep their
  values. EXIficient forgets those, and then cannot read its own output.
- **DEFLATE** is implemented here rather than taken from zlib, to have no other dependency than pugixml.
- **Empty strings** are written without a character event, as Canonical EXI 4.3.1 requires. The
  decoder also accepts the other legal form.
- **Schema limits are enforced both ways** in message classes, and at run time with `--validate`: lengths, ranges and occurrence counts.
- **Values that are not of their type** are written as text, but limits that do not influence how a
  value is written do not matter: 7 is still a number where the schema allows up to 5. In a few such cases EXIficient writes something
  else: it takes a thirteenth month for a date, cuts off digits of a very long `double`, and
  leaves out the namespace of attributes that a wildcard allows but whose value does not fit.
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
