// Every schema construct that EXIficient has an opinion on. tests/general/NAME.txt holds one
// document per line for the schema NAME.xsd, exificient.tsv the bytes; see exificient/encode.sh.
// usage: general_test <folder tests/general>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <memory>
#include <print>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "check.hpp"
#include "xml_promises.hpp"

using mexido::content;

namespace {

std::vector<std::string> lines_of(const std::string& file) {
    std::ifstream in(file);
    std::vector<std::string> out;
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

struct schema_case {
    std::unique_ptr<mexido::xml_codec> codec;
    std::vector<std::string> documents;
    std::size_t seen = 0;
};

/// Documents that break the schema NAME.xsd in one way each. X stands for the xsi namespace.
constexpr std::pair<const char*, const char*> refused[]{
    {"numbers", "<dec>1e3</dec>"},
    {"numbers", "<dbl>1,5</dbl>"},
    {"numbers", "<nonneg>-1</nonneg>"},
    {"numbers", "<pos>0</pos>"},
    {"numbers", "<small>5</small>"},
    {"numbers", "<digits>1000</digits>"},
    {"numbers", "<intEnum>40</intEnum>"},
    {"numbers", "<decEnum>2.5</decEnum>"},
    {"times", "<date>2023-02-29</date>"},
    {"times", "<date>2024-02-30</date>"},
    {"times", "<dateTime>2024-02-28</dateTime>"},
    {"times", "<time>24:00:01</time>"},
    {"times", "<time>12:60:00</time>"},
    {"times", "<date>2024-01-01+14:01</date>"},
    {"times", "<gMonth>--13</gMonth>"},
    {"times", "<dateEnum>2027-01-01</dateEnum>"},
    {"lists", "<ints>1 x</ints>"},
    {"lists", "<few>1 2 3 4</few>"},
    {"lists", "<colors>red pink</colors>"},
    {"lists", "<either>pink</either>"},
    {"lists", "<listEnum>2 1</listEnum>"},
    {"nil", "<n xsi:nil='true' X>1</n>"},
    {"nil", "<c xsi:nil='true' X/>"},
    {"nil", "<c b='1'><e xsi:nil='true' X/></c>"},
    {"nil", "<n xsi:nil='maybe' X/>"},
    {"xsitype", "<shape><id>1</id></shape>"},
    {"xsitype", "<shape xsi:type='Triangle' X><id>1</id></shape>"},
    {"xsitype", "<number xsi:type='xs:string' xmlns:xs='http://www.w3.org/2001/XMLSchema' X>1</number>"},
    {"xsitype", "<number xsi:type='Circle' X><id>1</id><r>1</r></number>"},
    {"attributes", "<base><e>1</e></base>"},
    {"attributes", "<less z='1' m='1' d='1'><e>1</e><f>1</f></less>"},
    {"attributes", "<str2>m</str2>"},
    {"attributes", "<anyOther k='1' x='1'/>"},
    {"attributes", "<fixed>4</fixed>"},
    {"attributes", "<empty>text</empty>"},
    {"groups", "<bounded><a>1</a></bounded>"},
    {"groups", "<bounded><a>1</a><a>1</a><a>1</a><a>1</a></bounded>"},
    {"groups", "<four><a>1</a></four>"},
    {"groups", "<nested><x>1</x><a>1</a></nested>"},
    {"groups", "<all><a>1</a></all>"},
    {"groups", "<all><a>1</a><c>1</c><a>1</a></all>"},
    {"groups", "<none><a>1</a><b>1</b></none>"},
    {"groups", "<tree><tree/><tree/><tree/></tree>"},
    {"wildcards", "<other><a>1</a><known>1</known><b>1</b></other>"},
    {"wildcards", "<any><known>x</known></any>"},
    {"wildcards", "<mixedReq k='1'>only text</mixedReq>"},
    {"deviations", "<wild k='x' p:ga='y' xmlns:p='urn:t'/>"},
    {"deviations", "<when>2024-13-01T00:00:00Z</when>"},
};
/// Where EXIficient does something else: it leaves out the namespace of an attribute that a wildcard
/// allows but whose value does not fit, and has a thirteenth month.
constexpr std::pair<const char*, const char*> ours[]{
    {"<wild xmlns=\"urn:t\" xmlns:ns1=\"urn:t\" ns1:ga=\"y\" k=\"x\"/>", "809c7c00b01bcc603788"},
    {"<when xmlns=\"urn:t\">2024-13-01T00:00:00Z</when>", "80970b1918191a169899969818aa18181d18181d18182d40"},
};

/// Bytes that a fuzzer found. They must be refused with a document_error.
struct {
    const char* schema;
    const char* bytes;
    content what;
} constexpr damaged[]{
    {"strings", "80300415bd0080", content::document},  // a list item with a space in it
    {"attributes", "8043", content::fragment},         // ends early
};

/// A type that is broken only matters to the documents that use it, however often and in any order.
void check_broken_types() {
    const auto path = std::filesystem::temp_directory_path() / std::format("mexido_broken_{}.xsd", std::random_device{}());
    std::ofstream(path) << R"(<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema" xmlns:m="urn:m" xmlns="urn:t"
        targetNamespace="urn:t" elementFormDefault="qualified">
      <xs:import namespace="urn:m"/>
      <xs:element name="ok" type="xs:decimal"/>
      <xs:element name="self" type="Self"/>
      <xs:element name="two"><xs:complexType><xs:sequence>
        <xs:element name="a" type="A" minOccurs="0"/>
        <xs:element name="b" type="B" minOccurs="0"/>
        <xs:element name="c" type="C" minOccurs="0"/>
      </xs:sequence></xs:complexType></xs:element>
      <xs:element name="p" substitutionGroup="q"/><xs:element name="q" substitutionGroup="p"/>
      <xs:complexType name="A"><xs:sequence><xs:element name="z" type="Missing"/></xs:sequence></xs:complexType>
      <xs:complexType name="B"><xs:sequence><xs:element ref="m:y"/></xs:sequence></xs:complexType>
      <xs:complexType name="C"><xs:complexContent><xs:extension base="B"/></xs:complexContent></xs:complexType>
      <xs:complexType name="Self"><xs:complexContent><xs:extension base="Self"/></xs:complexContent></xs:complexType>
    </xs:schema>)";
    mexido::xml_codec codec(path);
    std::filesystem::remove(path);
    const std::pair<std::string, std::string> all[]{  // what is said about it, if it cannot be written
        {"<two xmlns=\"urn:t\"/>", ""},
        {"<ok xmlns=\"urn:t\">1</ok>", ""},
        {"<two xmlns=\"urn:t\"><a/></two>", "Missing: no such type"},
        {"<ok xmlns=\"urn:t\">1</ok>", ""},
        {"<two xmlns=\"urn:t\"><b/></two>", "y: no such global element"},
        {"<two xmlns=\"urn:t\"><c/></two>", "y: no such global element"},
        {"<p xmlns=\"urn:t\"/>", "p: stands for itself"},
        {"<self xmlns=\"urn:t\"/>", "Self: is derived from itself"},
        {"<ok xmlns=\"urn:t\">1</ok>", ""},
    };
    for (int round = 0; round < 2; ++round) {
        for (const auto& [document, reason] : all) {
            std::string error;
            try {
                CHECK(codec.decode(codec.encode(document)) == document);
            } catch (const std::exception& e) {
                error = e.what();
            }
            if (reason.empty() ? !error.empty() : !error.contains(reason)) {
                ++failures;
                std::println("{}: '{}' instead of '{}'", document, error, reason);
            }
        }
    }
}

/// Every level of a <redefine> can extend a group or do without the original.
void check_redefined_chains() {
    const auto folder = std::filesystem::temp_directory_path() / std::format("mexido_redefined_{}", std::random_device{}());
    std::filesystem::create_directory(folder);
    const auto write = [&](const char* name, std::string_view text) {
        std::ofstream(folder / name) << R"(<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema" xmlns="urn:t" targetNamespace="urn:t" elementFormDefault="qualified">)"
                                     << text << "</xs:schema>";
    };
    const auto level = [](std::string_view below, bool extends, const char* name) {
        return std::format(R"(<xs:redefine schemaLocation="{0}.xsd"><xs:group name="g"><xs:sequence>{1}<xs:element name="{3}" type="xs:int"/></xs:sequence></xs:group>
            <xs:attributeGroup name="h">{2}<xs:attribute name="{3}" type="xs:int" use="required"/></xs:attributeGroup></xs:redefine>)",
                           below, extends ? R"(<xs:group ref="g"/>)" : "", extends ? R"(<xs:attributeGroup ref="h"/>)" : "", name);
    };
    write("base.xsd", R"(<xs:group name="g"><xs:sequence><xs:element name="x" type="xs:int"/></xs:sequence></xs:group>
        <xs:attributeGroup name="h"><xs:attribute name="x" type="xs:int" use="required"/></xs:attributeGroup>
        <xs:element name="r"><xs:complexType><xs:group ref="g"/><xs:attributeGroup ref="h"/></xs:complexType></xs:element>)");
    for (const bool middle : {true, false}) {
        for (const bool top : {true, false}) {
            write("middle.xsd", level("base", middle, "y"));
            write("top.xsd", level("middle", top, "z"));
            const std::string names = !top ? "z" : middle ? "xyz" : "yz";
            std::string attributes, elements;
            for (const char c : names) {
                attributes += std::format(" {}=\"1\"", c);
                elements += std::format("<{0}>2</{0}>", c);
            }
            const auto document = std::format("<r xmlns=\"urn:t\"{}>{}</r>", attributes, elements);
            try {
                mexido::xml_codec codec(folder / "top.xsd", {}, {.strict = true, .validate = true});
                CHECK(codec.decode(codec.encode(document)) == document);
            } catch (const std::exception& e) {
                ++failures;
                std::println("{}: {}", document, e.what());
            }
        }
    }
    std::filesystem::remove_all(folder);
}

/// Prefixes that are not declared must not get a meaning, however many there are.
void check_undeclared_prefixes() {
    mexido::xml_codec codec(mexido::without_schema::nothing);
    std::string document = "<r xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">";
    for (int i = 0; i < 300; ++i) document += std::format("<x xmlns=\"urn:{0}\"/><y xsi:type=\"ns{0}:q\"/>", i);
    const auto back = codec.decode(codec.encode(document + "</r>"));
    CHECK(back.contains("xsi:type=\"ns299:q\"") && back.contains("xmlns:ns300=") && !back.contains("xmlns:ns299="));
    CHECK(codec.decode(codec.encode(back)) == back);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string folder = argv[1];
    std::map<std::string, schema_case> schemas;
    std::size_t total = 0;
    for (const auto& line : lines_of(folder + "/exificient.tsv")) {
        std::istringstream in(line);
        std::string name, number, expected;
        std::getline(in, name, '\t');
        std::getline(in, number, '\t');
        std::getline(in, expected);
        auto& s = schemas[name];
        if (!s.codec) {
            s.codec = std::make_unique<mexido::xml_codec>(folder + "/" + name + ".xsd");
            s.documents = lines_of(folder + "/" + name + ".txt");
        }
        ++s.seen;
        ++total;
        auto xml = s.documents.at(std::stoul(number) - 1);
        const bool fragment = xml.starts_with("fragment:");
        if (fragment) xml.erase(0, 9);
        const auto what = fragment ? content::fragment : content::document;
        std::string got, back;
        try {
            const auto exi = s.codec->encode(xml, what);
            got = to_hex(exi);
            back = s.codec->decode(exi, what);
            if (s.codec->encode(back, what) != exi) got = "after decoding: " + to_hex(s.codec->encode(back, what));
            if (!check_promises(*s.codec, exi, false, what)) got = "broken promise";
        } catch (const std::exception& e) {
            got += std::string(" error: ") + e.what();
        }
        if (got == expected) continue;
        ++failures;
        std::println("{} {}: {}\n  expected {}\n  got      {}\n  decoded  {}", name, number, xml, expected, got, back);
    }
    for (const auto& [name, s] : schemas) {
        if (s.seen != s.documents.size()) std::println("{}: {} documents, {} results", name, s.documents.size(), s.seen);
        CHECK(s.seen == s.documents.size());
    }
    CHECK(total > 200);
    check_redefined_chains();
    check_undeclared_prefixes();
    for (const auto& [name, document] : refused) {
        std::string xml = document;
        if (const auto x = xml.find(" X"); x != xml.npos) {
            xml.replace(x, 2, " xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance'");
        }
        xml.insert(xml.find_first_of(" />"), " xmlns='urn:t'");
        try {
            auto& codec = *schemas.at(name).codec;
            codec.set_options({});
            const auto exi = codec.encode(xml);
            CHECK(check_promises(codec, exi, false, content::document));
            codec.set_options({.validate = true});
            for (const bool writes : {true, false}) {
                try {
                    writes ? static_cast<void>(codec.encode(xml)) : static_cast<void>(codec.decode(exi));
                } catch (const mexido::document_error&) {
                    continue;
                }
                ++failures;
                std::println("{}: {}\n  should be refused when {}", name, xml, writes ? "writing" : "reading");
            }
            codec.set_options({});
        } catch (const mexido::document_error& e) {
            ++failures;
            std::println("{}: {}\n  should be accepted: {}", name, xml, e.what());
        }
    }
    for (const auto& [xml, bytes] : ours) {
        auto& codec = *schemas.at("deviations").codec;
        CHECK(to_hex(codec.encode(xml)) == bytes && codec.decode(from_hex(bytes)) == xml);
    }
    const auto check_bytes = [&](const char* name, const std::string& xml, const char* bytes, content what = content::document) {
        auto& codec = *schemas.at(name).codec;
        const auto exi = to_hex(codec.encode(xml, what));
        if (exi == bytes && codec.decode(from_hex(exi), what) == xml) return;
        ++failures;
        std::println("{}: {}\n  expected {}\n  got      {}", name, xml, bytes, exi);
    };
    // EXIficient has more names here, for the types that were redefined.
    check_bytes("redefined", "<re xmlns=\"urn:t\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"><derived xsi:type=\"Derived\">"
                             "<b1>1</b1><b2>a</b2><d1>b</d1></derived></re>", "803cd002801012");
    // Does not fit into the mantissa, which EXIficient ignores.
    check_bytes("wide", "<f xmlns=\"urn:t\">99999999999999999999999</f>", "801e19393939393939393939393939393939393939393939393980");
    // XML parsers cannot read several root elements, or none.
    check_bytes("wide", "<same xmlns=\"urn:t\">1</same><v xmlns=\"urn:t\">2</v><no/><no/><same xmlns=\"urn:t\">3</same>", "8060027680cca51206dcde448053003480", content::fragment);
    check_bytes("wide", "", "8090", content::fragment);
    // More digits than a number can have, so it is text. It must still be readable.
    const auto long_time = std::format("<ti xmlns=\"urn:t\">12:00:00.{}</ti>", std::string(6000, '1'));
    CHECK(schemas.at("wide").codec->decode(schemas.at("wide").codec->encode(long_time)) == long_time);
    // Without `validate` all of these can be written, see wide.txt and redefined.txt.
    const auto check_validation = [&](const char* name, const std::string& xml, bool is_valid) {
        mexido::xml_codec codec(folder + "/" + name + ".xsd", {}, {.validate = true});
        bool accepted = true;
        try {
            codec.encode(xml);
        } catch (const mexido::document_error&) {
            accepted = false;
        }
        if (accepted == is_valid) return;
        ++failures;
        std::println("{}: {} is {}", name, xml, accepted ? "accepted" : "refused");
    };
    check_validation("wide", "<w xmlns=\"urn:t\" xmlns:o=\"urn:o\" o:a=\"1\"><o:a/></w>", true);
    check_validation("wide", "<w xmlns=\"urn:t\" a=\"1\"/>", false);
    check_validation("wide", "<w xmlns=\"urn:t\"><v>1</v></w>", false);
    check_validation("wide", "<wider xmlns=\"urn:t\" xmlns:o=\"urn:o\" xmlns:p=\"urn:t\" a=\"1\" o:b=\"2\" p:ga=\"3\"/>", true);
    check_validation("wide", "<heads xmlns=\"urn:t\"><member>8</member></heads>", true);
    check_validation("wide", "<heads xmlns=\"urn:t\"><head>7</head></heads>", false);
    // What several declarations allow cannot be checked without knowing which one it is.
    for (const auto* const document : {"<v xmlns=\"urn:t\">1</v>", "<v xmlns=\"urn:t\"><junk/></v>"}) {
        mexido::xml_codec codec(folder + "/wide.xsd");
        const auto exi = codec.encode(document, content::fragment);
        codec.set_options({.validate = true});
        for (const bool writes : {true, false}) {
            std::string error;
            try {
                writes ? static_cast<void>(codec.encode(document, content::fragment)) : static_cast<void>(codec.decode(exi, content::fragment));
            } catch (const mexido::document_error& e) {
                error = e.what();
            }
            CHECK(error.contains("declared with several types"));
        }
    }
    // The hidden original of a redefined type is just an unknown type.
    {
        mexido::xml_codec codec(folder + "/redefined.xsd");
        const auto typed = [&](std::string_view type) {
            return codec.encode(std::format("<re xmlns=\"urn:t\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"><base xsi:type=\"{}\"><b1>1</b1></base></re>", type)).size();
        };
        for (int i = 1; i < 9; ++i) CHECK(typed(std::format("Base.{}", i)) == typed("Base.x"));
    }
    check_validation("redefined", "<re xmlns=\"urn:t\" x1=\"1\" x2=\"true\"><m1>1</m1><m2>2</m2></re>", true);
    check_validation("redefined", "<re xmlns=\"urn:t\"><base><b1>1</b1></base></re>", false);
    check_validation("redefined", "<re xmlns=\"urn:t\"><base><b1>1</b1><b2>b</b2></base></re>", true);
    check_validation("redefined", "<re xmlns=\"urn:t\"><base><b1>1</b1><b2>c</b2></base></re>", false);
    for (const auto& [name, bytes, what] : damaged) {
        try {
            const auto xml = schemas.at(name).codec->decode(from_hex(bytes), what);
            ++failures;
            std::println("{}: {}\n  should be refused, but gives {}", name, bytes, xml);
        } catch (const mexido::document_error&) {
        }
    }
    check_broken_types();
    std::println("{} documents", total);
    return failures != 0;
}
