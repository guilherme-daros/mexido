// The header of a stream (EXI 5), and the public interface.

#include "mexido/xml/codec.hpp"

#include <charconv>
#include <format>

#include "codec/codec_state.hpp"
#include "compression/deflate.hpp"

namespace mexido {
namespace {

constexpr std::string_view cookie = "$EXI";

/// EXI appendix C, without the types that only name datatypes.
constexpr std::string_view header_schema = R"(<xs:schema targetNamespace="http://www.w3.org/2009/exi"
    xmlns:xs="http://www.w3.org/2001/XMLSchema" elementFormDefault="qualified">
  <xs:element name="header"><xs:complexType><xs:sequence>
    <xs:element name="lesscommon" minOccurs="0"><xs:complexType><xs:sequence>
      <xs:element name="uncommon" minOccurs="0"><xs:complexType><xs:sequence>
        <xs:any namespace="##other" minOccurs="0" maxOccurs="unbounded" processContents="skip"/>
        <xs:element name="alignment" minOccurs="0"><xs:complexType><xs:choice>
          <xs:element name="byte"><xs:complexType/></xs:element>
          <xs:element name="pre-compress"><xs:complexType/></xs:element>
        </xs:choice></xs:complexType></xs:element>
        <xs:element name="selfContained" minOccurs="0"><xs:complexType/></xs:element>
        <xs:element name="valueMaxLength" minOccurs="0"><xs:simpleType><xs:restriction base="xs:unsignedInt"/></xs:simpleType></xs:element>
        <xs:element name="valuePartitionCapacity" minOccurs="0"><xs:simpleType><xs:restriction base="xs:unsignedInt"/></xs:simpleType></xs:element>
        <xs:element name="datatypeRepresentationMap" minOccurs="0" maxOccurs="unbounded"><xs:complexType><xs:sequence>
          <xs:any namespace="##other" processContents="skip"/>
          <xs:any processContents="skip"/>
        </xs:sequence></xs:complexType></xs:element>
      </xs:sequence></xs:complexType></xs:element>
      <xs:element name="preserve" minOccurs="0"><xs:complexType><xs:sequence>
        <xs:element name="dtd" minOccurs="0"><xs:complexType/></xs:element>
        <xs:element name="prefixes" minOccurs="0"><xs:complexType/></xs:element>
        <xs:element name="lexicalValues" minOccurs="0"><xs:complexType/></xs:element>
        <xs:element name="comments" minOccurs="0"><xs:complexType/></xs:element>
        <xs:element name="pis" minOccurs="0"><xs:complexType/></xs:element>
      </xs:sequence></xs:complexType></xs:element>
      <xs:element name="blockSize" minOccurs="0"><xs:simpleType><xs:restriction base="xs:unsignedInt">
        <xs:minInclusive value="1"/></xs:restriction></xs:simpleType></xs:element>
    </xs:sequence></xs:complexType></xs:element>
    <xs:element name="common" minOccurs="0"><xs:complexType><xs:sequence>
      <xs:element name="compression" minOccurs="0"><xs:complexType/></xs:element>
      <xs:element name="fragment" minOccurs="0"><xs:complexType/></xs:element>
      <xs:element name="schemaId" minOccurs="0" nillable="true"><xs:simpleType><xs:restriction base="xs:string"/></xs:simpleType></xs:element>
    </xs:sequence></xs:complexType></xs:element>
    <xs:element name="strict" minOccurs="0"><xs:complexType/></xs:element>
  </xs:sequence></xs:complexType></xs:element>
  <xs:simpleType name="base64Binary"><xs:restriction base="xs:base64Binary"/></xs:simpleType>
  <xs:simpleType name="hexBinary"><xs:restriction base="xs:hexBinary"/></xs:simpleType>
  <xs:simpleType name="boolean"><xs:restriction base="xs:boolean"/></xs:simpleType>
  <xs:simpleType name="decimal"><xs:restriction base="xs:decimal"/></xs:simpleType>
  <xs:simpleType name="double"><xs:restriction base="xs:double"/></xs:simpleType>
  <xs:simpleType name="integer"><xs:restriction base="xs:integer"/></xs:simpleType>
  <xs:simpleType name="string"><xs:restriction base="xs:string"/></xs:simpleType>
  <xs:simpleType name="dateTime"><xs:restriction base="xs:dateTime"/></xs:simpleType>
  <xs:simpleType name="date"><xs:restriction base="xs:date"/></xs:simpleType>
  <xs:simpleType name="time"><xs:restriction base="xs:time"/></xs:simpleType>
  <xs:simpleType name="gYearMonth"><xs:restriction base="xs:gYearMonth"/></xs:simpleType>
  <xs:simpleType name="gMonthDay"><xs:restriction base="xs:gMonthDay"/></xs:simpleType>
  <xs:simpleType name="gYear"><xs:restriction base="xs:gYear"/></xs:simpleType>
  <xs:simpleType name="gMonth"><xs:restriction base="xs:gMonth"/></xs:simpleType>
  <xs:simpleType name="gDay"><xs:restriction base="xs:gDay"/></xs:simpleType>
  <xs:simpleType name="ieeeBinary32"><xs:restriction base="xs:float"/></xs:simpleType>
  <xs:simpleType name="ieeeBinary64"><xs:restriction base="xs:double"/></xs:simpleType>
</xs:schema>)";

/// Those of the options in the header themselves.
constexpr exi_options header_options() {
    exi_options out;
    out.strict = true;
    out.value_partition_capacity = exi_options::unlimited;
    return out;
}

std::string escaped(std::string_view text) {
    std::string out;
    for (const char c : text) {
        if (c == '&' || c == '<' || c == '\r') {
            out += std::format("&#{};", static_cast<int>(c));
        } else {
            out += c;
        }
    }
    return out;
}

/// The options as the document that goes into the header.
std::string to_xml(const exi_options& o, content what, bool informed, bool has_globals) {
    const auto flag = [](bool on, std::string_view name) { return on ? std::format("<{}/>", name) : ""; };
    const auto number = [](std::uint32_t n, std::string_view name) {
        return n == exi_options::unlimited ? "" : std::format("<{0}>{1}</{0}>", name, n);
    };
    const auto group = [](std::string_view name, const std::string& inside) {
        return inside.empty() ? "" : std::format("<{0}>{1}</{0}>", name, inside);
    };
    std::string id;
    if (o.schema_id && informed) {
        id = std::format("<schemaId>{}</schemaId>", has_globals ? escaped(*o.schema_id) : "");
    } else if (o.schema_id) {
        id = std::format("<schemaId xmlns:i=\"{}\" i:nil=\"true\"/>", xsi);
    }
    const auto uncommon = group("alignment", flag(o.byte_aligned, "byte") + flag(o.pre_compression, "pre-compress")) +
                          number(o.value_max_length, "valueMaxLength") +
                          number(o.value_partition_capacity, "valuePartitionCapacity");
    const auto preserve = flag(o.dtd, "dtd") + flag(o.prefixes, "prefixes") + flag(o.lexical_values, "lexicalValues") +
                          flag(o.comments, "comments") + flag(o.processing_instructions, "pis");
    const auto block_size = has_channels(o) && o.block_size != exi_options{}.block_size
                                ? std::format("<blockSize>{}</blockSize>", o.block_size)
                                : "";
    return std::format("<header xmlns=\"http://www.w3.org/2009/exi\">{}{}{}</header>",
                       group("lesscommon", group("uncommon", uncommon) + group("preserve", preserve) + block_size),
                       group("common", flag(o.compression, "compression") + flag(what == content::fragment, "fragment") + id), flag(o.strict, "strict"));
}

void check_options(const exi_options& o) {
    if (o.strict && (o.comments || o.processing_instructions || o.dtd || o.prefixes)) {
        throw schema_error("strict EXI cannot keep comments, processing instructions, the DTD or prefixes");
    }
    if (o.byte_aligned + o.compression + o.pre_compression > 1) {
        throw schema_error("EXI can be byte-aligned, compressed or prepared for compression, but only one of them");
    }
    if (o.block_size == 0) throw schema_error("a block needs at least one value");
    if (o.schema_id && !is_xml_text(*o.schema_id)) throw schema_error("the schema id contains a character that XML does not allow");
}

/// A part of the schema that is not supported only matters to documents that use it, and is only
/// noticed then.
auto of_the_document(auto run) {
    try {
        return run();
    } catch (const schema_error& e) {
        throw document_error(e.what());
    }
}

xml_codec::state& header_codec(xml_codec::state& s) {
    if (!s.header_codec) s.header_codec = std::make_unique<xml_codec::state>(schema::schema_set(header_schema));
    return *s.header_codec;
}

void check(const bit_reader& r) {
    if (!r.ok()) throw document_error(std::format("{} at bit {}", to_string(r.error().code), r.error().bit));
}

struct header {
    exi_options options;
    content what;
    xml_codec::state* codec;
};

void write_header(bit_writer& w, xml_codec::state& codec, const exi_options& options, content what, bool informed,
                  bool has_globals) {
    if (options.cookie) {
        for (const char c : cookie) w.bits(static_cast<std::uint8_t>(c), 8);
    }
    w.bits(options.in_header ? detail::header | 0x20 : detail::header, 8);
    if (!options.in_header) return;
    const auto text = to_xml(options, what, informed, has_globals);
    pugi::xml_document document;
    document.load_buffer(text.data(), text.size(), pugi::parse_ws_pcdata, pugi::encoding_utf8);
    std::vector<std::size_t> not_compressed;
    encode_body(codec, header_options(), text, document, content::document, w, not_compressed);
}

header read_options(xml_codec::state& codec, bit_reader& r) {
    const auto xml = decode_body(header_codec(codec), header_options(), content::document, layout::compact, r);
    pugi::xml_document document;
    document.load_buffer(xml.data(), xml.size(), pugi::parse_default | pugi::parse_ws_pcdata, pugi::encoding_utf8);
    // Every element has this prefix or none; those with others are not for us.
    const auto root = document.document_element();
    const auto child = [](pugi::xml_node of, const char* name) { return of.child(name); };
    const auto uncommon = child(child(root, "lesscommon"), "uncommon");
    const auto preserve = child(child(root, "lesscommon"), "preserve");
    const auto common = child(root, "common");
    if (child(uncommon, "selfContained")) throw document_error("self-contained elements are not supported");
    if (child(uncommon, "datatypeRepresentationMap")) {
        throw document_error("the header changes how types are represented, which is not supported");
    }
    const auto number = [&](const char* name) {
        const auto node = child(uncommon, name);
        return node ? node.text().as_uint() : exi_options::unlimited;
    };
    header out{{}, child(common, "fragment") ? content::fragment : content::document, &codec};
    auto& o = out.options;
    o.strict = !!child(root, "strict");
    o.compression = !!child(common, "compression");
    if (o.compression && child(uncommon, "alignment")) throw document_error("the header asks for two alignments");
    o.byte_aligned = !!child(child(uncommon, "alignment"), "byte");
    o.pre_compression = !!child(child(uncommon, "alignment"), "pre-compress");
    if (const auto size = child(child(root, "lesscommon"), "blockSize")) o.block_size = size.text().as_uint();
    o.comments = !!child(preserve, "comments");
    o.processing_instructions = !!child(preserve, "pis");
    o.dtd = !!child(preserve, "dtd");
    o.prefixes = !!child(preserve, "prefixes");
    o.lexical_values = !!child(preserve, "lexicalValues");
    o.value_max_length = number("valueMaxLength");
    o.value_partition_capacity = number("valuePartitionCapacity");
    if (o.strict) o.comments = o.processing_instructions = o.dtd = o.prefixes = false;  // EXI 5.4
    if (const auto id = child(common, "schemaId")) {
        const bool has_globals = !codec.schemas.globals().empty();
        const std::string_view name = id.text().get();
        const auto& own = codec.options.schema_id;
        if (id.attribute("xsi:nil")) {
            if (codec.informed && !codec.with_nothing) {
                codec.with_nothing = std::make_unique<xml_codec::state>();
            }
            if (codec.informed) out.codec = codec.with_nothing.get();
        } else if (name.empty()) {
            if ((!codec.informed || has_globals) && !codec.with_types) {
                codec.with_types = std::make_unique<xml_codec::state>(schema::schema_set());
            }
            if (!codec.informed || has_globals) out.codec = codec.with_types.get();
        } else if (!has_globals || (own && *own != name)) {
            throw document_error(std::format("the document needs the schema '{}'", shortened(name)));
        }
    }
    return out;
}

}  // namespace

stream_header header_of(const schema::schema_set& schemas, const exi_options& options, content what) {
    check_options(options);
    xml_codec::state codec{schema::schema_set(header_schema)};
    stream_header out;
    out.bytes.resize(256 + (options.schema_id ? options.schema_id->size() * 3 : 0));
    bit_writer w(out.bytes);
    write_header(w, codec, options, what, true, !schemas.globals().empty());
    if (!w.ok()) throw schema_error("cannot write the options into the header");
    out.bits = w.bits_written();
    out.bytes.resize(w.bytes_written());
    if (out.bits % 8 != 0) out.bytes.back() = static_cast<std::uint8_t>(out.bytes.back() >> (8 - out.bits % 8));
    return out;
}

static std::unique_ptr<xml_codec::state> checked_state(std::unique_ptr<xml_codec::state> state, exi_options options) {
    check_options(options);
    state->options = std::move(options);
    return state;
}

xml_codec::xml_codec(const std::filesystem::path& schema, std::vector<std::filesystem::path> search, exi_options options)
    : state_(checked_state(std::make_unique<state>(schema::schema_set(schema, std::move(search), {}, true)),
                           std::move(options))) {}
xml_codec::xml_codec(without_schema known, exi_options options)
    : state_(checked_state(known == without_schema::nothing ? std::make_unique<state>()
                                                            : std::make_unique<state>(schema::schema_set()),
                           std::move(options))) {}
xml_codec::~xml_codec() = default;
xml_codec::xml_codec(xml_codec&&) noexcept = default;
xml_codec& xml_codec::operator=(xml_codec&&) noexcept = default;

const exi_options& xml_codec::options() const { return state_->options; }
void xml_codec::set_options(exi_options options) {
    check_options(options);
    state_->options = std::move(options);
}

std::vector<std::uint8_t> xml_codec::encode(std::string_view xml, content what) {
    if (xml.contains('\0')) throw document_error("not UTF-8 text: it contains a zero byte");
    // Without parse_escapes, because pugixml would let unknown entities through as text.
    constexpr unsigned parsing = pugi::parse_cdata | pugi::parse_ws_pcdata | pugi::parse_eol | pugi::parse_doctype |
                                 pugi::parse_wconv_attribute | pugi::parse_comments | pugi::parse_pi;
    pugi::xml_document document;
    if (const auto result = document.load_buffer(xml.data(), xml.size(), parsing, pugi::encoding_utf8); !result) {
        const auto before = xml.substr(0, static_cast<std::size_t>(std::max<std::ptrdiff_t>(result.offset, 0)));
        throw document_error(
            std::format("line {}: {}", 1 + std::ranges::count(before, '\n'), result.description()));
    }
    pugi::xml_node root;
    bool has_doctype = false;
    for (const auto node : document.children()) {
        if (node.type() == pugi::node_doctype) {
            if (root || std::exchange(has_doctype, true)) throw document_error("a DTD must come first, and only once");
            if (what == content::fragment) throw document_error("a fragment cannot have a DTD");
        } else if (node.type() == pugi::node_element) {
            if (root) throw document_error("more than one root element");
            root = node;
        } else if (node.type() != pugi::node_comment && node.type() != pugi::node_pi && !is_blank(node.value())) {
            throw document_error("text outside of the root element");
        }
    }
    if (!root) throw document_error("no root element");

    const auto& options = state_->options;
    std::vector<std::size_t> stream_ends;  // the first is that of the header
    const auto run = [&](bit_writer& w) {
        write_header(w, header_codec(*state_), options, what, state_->informed, !state_->schemas.globals().empty());
        if (is_aligned(options)) w.align_to_bytes();
        stream_ends.assign(1, w.bytes_written());
        encode_body(*state_, options, xml, document, what, w, stream_ends);
    };
    for (std::vector<std::uint8_t> out(xml.size() + 256);; out.resize(out.size() * 2)) {
        bit_writer w(out);
        of_the_document([&] { return run(w), 0; });
        if (!w.ok()) continue;
        out.resize(w.bytes_written());
        if (!options.compression) return out;
        const std::span<const std::uint8_t> all(out);
        std::vector<std::uint8_t> compressed(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(stream_ends[0]));
        for (std::size_t i = 1; i < stream_ends.size(); ++i) {
            const auto size = stream_ends[i] - stream_ends[i - 1];
            if (size > 0) deflate(all.subspan(stream_ends[i - 1], size), compressed);
        }
        return compressed;
    }
}

std::string xml_codec::decode(std::span<const std::uint8_t> exi, content what, layout form) {
    if (exi.size() >= cookie.size() && std::ranges::equal(exi.first(cookie.size()), cookie, {},
                                                          [](std::uint8_t b) { return static_cast<char>(b); })) {
        exi = exi.subspan(cookie.size());
    }
    return of_the_document([&] {
        bit_reader r(exi);
        const auto first = r.bits(8);
        if ((first & ~0x20u) != detail::header) r.fail(errc::bad_header);
        check(r);
        header h{state_->options, what, state_.get()};
        if (first != detail::header) h = read_options(*state_, r);
        if (is_aligned(h.options)) r.align_to_bytes();
        auto out = decode_body(*h.codec, h.options, h.what, form, r);
        if (r.remaining() >= 8) r.fail(errc::trailing_data);
        check(r);
        return out;
    });
}

}  // namespace mexido
