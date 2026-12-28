// EXI options. The expected bytes come from EXIficient; see exificient/Options.java.
// usage: options_test <folder tests>

#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <memory>
#include <print>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "check.hpp"
#include "compression/deflate.hpp"
#include "values/strings.hpp"
#include "xml_promises.hpp"

using mexido::content;
using mexido::exi_options;
using mexido::without_schema;

namespace {

std::vector<std::string> lines_of(const std::string& file) {
    std::ifstream in(file);
    std::vector<std::string> out;
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

/// "xs:decimal" or "{namespace}name".
mexido::xml_name name_of(const std::string& text) {
    if (text.starts_with("xs:")) return {"http://www.w3.org/2001/XMLSchema", text.substr(3)};
    const auto end = text.find('}');
    if (end == text.npos) return {"", text};
    return {text.substr(1, end - 1), text.substr(end + 1)};
}

/// The same words as in Options.java.
exi_options options_of(const std::string& words) {
    exi_options out;
    std::istringstream in(words);
    for (std::string word; in >> word;) {
        const auto name = word.substr(0, word.find('='));
        const auto value = word == name ? "" : word.substr(name.size() + 1);
        if (name == "strict") out.strict = true;
        else if (name == "validate") out.validate = true;
        else if (name == "bytes") out.byte_aligned = true;
        else if (name == "pre") out.pre_compression = true;
        else if (name == "compress") out.compression = true;
        else if (name == "block") out.block_size = static_cast<std::uint32_t>(std::stoul(value));
        else if (name == "strings") out.value_partition_capacity = exi_options::unlimited;
        else if (name == "capacity") out.value_partition_capacity = static_cast<std::uint32_t>(std::stoul(value));
        else if (name == "length") out.value_max_length = static_cast<std::uint32_t>(std::stoul(value));
        else if (name == "comments") out.comments = true;
        else if (name == "pis") out.processing_instructions = true;
        else if (name == "dtd") out.dtd = true;
        else if (name == "prefixes") out.prefixes = true;
        else if (name == "lexical") out.lexical_values = true;
        else if (name == "represent") {
            const auto at = value.rfind('=');
            out.representations.push_back({name_of(value.substr(0, at)), value.substr(at + 1)});
        } else if (name == "contained") {
            out.self_contained = true;
            if (!value.empty()) out.self_contained_elements.push_back(name_of(value));
        } else if (name == "header") out.in_header = true;
        else if (name == "schemaId") out.schema_id = value;
        else if (name == "cookie") out.cookie = true;
        else CHECK(name == "default");
    }
    return out;
}

/// Whether two compressed documents contain the same: there is more than one way to compress.
/// The header is not compressed, and must be the same.
bool same_streams(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    const auto streams = [](std::span<const std::uint8_t> rest) {
        std::vector<std::vector<std::uint8_t>> out;
        while (!rest.empty()) {
            const auto size = mexido::inflate(rest, out.emplace_back(), 1 << 20);
            if (!size) return std::vector<std::vector<std::uint8_t>>{};
            rest = rest.subspan(*size);
        }
        return out;
    };
    for (std::size_t header = 1; header <= std::min(a.size(), b.size()) && a[header - 1] == b[header - 1]; ++header) {
        const auto in_a = streams(std::span(a).subspan(header));
        if (!in_a.empty() && in_a == streams(std::span(b).subspan(header))) return true;
    }
    return a == b;
}

constexpr const char* xs_xsi =
    " xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance' xmlns:xs='http://www.w3.org/2001/XMLSchema'";

/// What comes out after encoding and decoding.
void check_back(mexido::xml_codec& codec, const std::string& options, const std::string& xml, const std::string& expected) {
    codec.set_options(options_of(options));
    std::string got;
    try {
        got = codec.decode(codec.encode(xml));
    } catch (const std::exception& e) {
        got = std::string("error: ") + e.what();
    }
    if (got == expected) return;
    ++failures;
    std::println("{} | {}\n  expected {}\n  got      {}", options, xml, expected, got);
}
void check_same(mexido::xml_codec& codec, const std::string& options, const std::string& xml) {
    check_back(codec, options, xml, xml);
}

void check_refused(mexido::xml_codec& codec, const std::string& options, const std::string& xml,
                   const std::string& expected) {
    codec.set_options(options_of(options + " validate"));
    std::string got = "accepted";
    try {
        codec.encode(xml);
    } catch (const mexido::document_error& e) {
        got = e.what();
    }
    if (got.contains(expected)) return;
    ++failures;
    std::println("{} | {}\n  expected {}\n  got      {}", options, xml, expected, got);
}

/// What EXIficient cannot tell.
void check_details(mexido::xml_codec& none, mexido::xml_codec& types, mexido::xml_codec& names) {
    const std::string x = xs_xsi;
    // --- the DTD, which EXIficient resolves instead of keeping it
    check_same(none, "dtd", "<!DOCTYPE a [<!ENTITY e \"x]>\"><!ELEMENT a ANY>]><a>1&e;2<b/>&e; &e;<b/></a>");
    check_same(none, "dtd prefixes strings", "<!DOCTYPE p:a PUBLIC \"-//A//B\" \"it's.dtd\" [<!-- ] -->]><p:a xmlns:p=\"urn:p\">&e;</p:a>");
    check_same(names, "dtd comments", "<!DOCTYPE mix SYSTEM \"a\"><mix xmlns=\"urn:t\">1&e;2<i>&lt;</i>&e;<!--x--></mix>");
    check_refused(none, "dtd", "<a>&e;</a>", "unknown entity");
    check_refused(none, "dtd", "<!DOCTYPE a><a b='&e;'/>", "unknown entity");
    // --- without the DTD, what it defines goes where it is used
    const std::string entities = "<!DOCTYPE a [<!-- <!ENTITY e '-'> --><!ENTITY e \"x&f;'\"><!ENTITY e 'later'><!ENTITY f '&#38;#60;<b>&#65;</b>'>"
                                 "<!ENTITY u 'urn:u'><!ENTITY q '&quot;\"&u;'><!ENTITY % p 'x'><!ELEMENT a ANY>]>";
    check_back(none, "default", entities + "<a>1&e;<!--&e;--><![CDATA[&e;]]></a>", "<a>1x&lt;<b>A</b>'&amp;e;</a>");
    check_back(none, "default", entities + "<u:a xmlns:u='&u;' k='&q;>'/>", "<a xmlns=\"urn:u\" k=\"&quot;&quot;urn:u&gt;\"/>");
    check_back(none, "dtd", "<!DOCTYPE a [<!ENTITY e 'x'>]><a k='&e;'>&e;</a>", "<!DOCTYPE a [<!ENTITY e 'x'>]><a k=\"x\">&e;</a>");
    check_refused(none, "default", entities + "<a k='&e;'/>", "an entity with '<'");
    check_refused(none, "default", "<!DOCTYPE a [<!ENTITY e '&f;'><!ENTITY f '&e;'>]><a>&e;</a>", "contains itself");
    check_refused(none, "default", "<!DOCTYPE a [<!ENTITY e SYSTEM 'x'>]><a>&e;</a>", "unknown entity");
    check_refused(none, "default", "<!DOCTYPE a [<!ENTITY e SYSTEM 'x'><!ENTITY e 'later'>]><a>&e;</a>", "unknown entity");
    for (const auto* const part : {"&#60;!--", "&#60;b>", "&#60;/b>", "&#60;b", "&#60;![CDATA[", "&#60;b>&#60;/b>&#60;/b>&#60;b>"}) {
        check_refused(none, "default", std::format("<!DOCTYPE a [<!ENTITY e '{}'>]><a><b>&e; x --></b></a>", part), "only a part");
    }
    check_back(none, "default", "<!DOCTYPE a [<!ENTITY r '&#13;'>]><a k='1&r;2'>1&r;2</a>", "<a k=\"1 2\">1&#13;2</a>");
    check_back(none, "default", "<!DOCTYPE a [<!ENTITY s ' x&#9;'><!ATTLIST a i ID #IMPLIED t CDATA #IMPLIED l NMTOKENS #REQUIRED e ( u | v ) #IMPLIED>"
                                "<!ATTLIST a t ID #IMPLIED><!ATTLIST b n NOTATION (n) #IMPLIED>]>"
                                "<a i=' 1 ' t = ' 1  2 ' l\n=\n'&s;  &s;&#32;' e=\" u\"><b n=' n ' i=' 1 '/></a>",
               "<a e=\"u\" i=\"1\" l=\"x x\" t=\" 1  2 \"><b i=\" 1 \" n=\"n\"/></a>");
    // Lines are those of the document, not of the text with entities.
    const std::string lines = "<!DOCTYPE a [<!ENTITY e '\n\n\n'><!ENTITY b '<b k=\"&#38;x;\"/>'><!ATTLIST a i ID #IMPLIED>]>\n";
    check_refused(none, "default", lines + "<a i=' &e; '>&e;\n<b>&x;</b></a>", "line 6,");
    check_refused(none, "default", lines + "<a>&e;\n&b;\n</a>", "line 6,");
    check_refused(none, "default", lines + "<a>&e;\n</b>", "line 6:");
    check_refused(none, "default", "<!DOCTYPE a [<!ENTITY % e 'x'> %e;]><a/>", "parameter entities");
    check_refused(none, "default", "<!DOCTYPE a [<!ATTLIST a k CDATA 'x'>]><a/>", "default values");
    std::string bomb = "<!DOCTYPE a [<!ENTITY e0 'xxxxxxxxxx'>";
    for (int i = 0; i < 12; ++i) {
        bomb += std::format("<!ENTITY e{} '", i + 1);
        for (int j = 0; j < 10; ++j) bomb += std::format("&e{};", i);
        bomb += "'>";
    }
    check_refused(none, "default", bomb + "]><a>&e12;</a>", "too large");
    check_refused(names, "dtd", "<!DOCTYPE doc><doc xmlns='urn:t'><a>1&e;</a></doc>", "entity");
    check_refused(names, "dtd", "<!DOCTYPE doc><doc xmlns='urn:t'>&e;</doc>", "entity");
    check_refused(none, "dtd", "<!DOCTYPE a b><a/>", "malformed DTD");
    check_refused(none, "dtd", "<a/><!DOCTYPE a>", "must come first");

    // --- comments and processing instructions
    check_same(names, "comments", "<doc xmlns=\"urn:t\"><!--1--><a>5<!--2--></a><!----><s> <!--3--></s></doc>");
    check_back(names, "comments", "<doc xmlns=\"urn:t\"><a> 5 <!--a\r\nb--> </a></doc>",
               "<doc xmlns=\"urn:t\"><a>5<!--a\nb--></a></doc>");
    check_refused(names, "comments", "<doc xmlns='urn:t'><a>5<!--2-->6</a></doc>", "splits the value");
    check_same(names, "default", "<doc xmlns=\"urn:t\"><a>56</a></doc>");
    check_refused(names, "comments", "<must xmlns='urn:t'><!--1--><a>1</a><b>2</b></must>", "expected attribute r");
    check_refused(none, "comments", "<a><!--1--2--></a>", "malformed comment");
    check_refused(none, "pis", "<a><?p:q x?></a>", "malformed processing instruction");
    names.set_options(options_of("comments"));
    CHECK(names.decode(names.encode("<!--0--><doc xmlns='urn:t'><!--1--><a>1</a></doc><!--2-->"), content::document,
                       mexido::layout::pretty) ==
          "<!--0-->\n<doc xmlns=\"urn:t\">\n  <!--1-->\n  <a>1</a>\n</doc>\n<!--2-->");

    // --- prefixes
    check_same(none, "prefixes", "<a xmlns=\"urn:a\"><b xmlns=\"\"><c xmlns=\"urn:a\" xmlns:d=\"urn:a\" d:k=\"\"/></b></a>");
    check_same(none, "prefixes", "<p:a xmlns:p=\"urn:1\"><p:a xmlns:p=\"urn:2\" p:k=\"1\"/><p:a p:k=\"1\"/></p:a>");
    check_same(names, "prefixes", "<t:q xmlns:t=\"urn:t\">t:q</t:q>");
    check_refused(names, "prefixes", "<q xmlns='urn:t'>x:y</q>", "the prefix 'x' is not declared");
    check_refused(names, "prefixes", "<q xmlns='urn:t'>x y</q>", "is not a name");
    check_refused(names, "prefixes strings", "<list xmlns='urn:t'>q x:y</list>", "the prefix 'x' is not declared");
    check_refused(names, "default", "<q xmlns='urn:t'>y</q>", "need the prefixes");
    check_refused(none, "prefixes", "<a xmlns:p=''/>", "cannot stand for");
    check_refused(none, "prefixes", "<a xmlns:xml='urn:x'/>", "cannot stand for");
    names.set_options(options_of("prefixes"));
    const auto notation = names.encode("<doc xmlns='urn:t' format='gif'/>");
    CHECK(names.decode(notation) == "<doc xmlns=\"urn:t\" format=\"gif\"/>");

    // --- strict
    check_refused(names, "strict", "<doc xmlns='urn:t'" + x + " xsi:type='t'/>", "unknown type");
    check_refused(names, "strict", "<must xmlns='urn:t' r='1'><a>1</a></must>", "expected b");
    check_back(none, "strict", "<a><!--1--><b c='d'/></a>", "<a><b c=\"d\"/></a>");
    for (const auto* const wrong : {"strict comments", "strict pis", "strict dtd", "strict prefixes", "bytes pre", "bytes compress", "pre compress",
                                   "compress block=0"}) {
        try {
            none.set_options(options_of(wrong));
            ++failures;
            std::println("{}: should be refused", wrong);
        } catch (const mexido::schema_error&) {
        }
    }

    // --- values as they were
    check_same(names, "lexical", "<doc xmlns=\"urn:t\" need=\"+01\"><a> 007\n</a></doc>");
    check_refused(names, "lexical", "<doc xmlns='urn:t'><a>x</a></doc>", "not a whole number");
    check_same(none, "lexical", "<a> <b/>\n<b> </b></a>");
    check_refused(types, "lexical", "<a" + x + " xsi:type='xs:int'>1</a>", "must keep the prefixes");

    // --- damaged compression
    none.set_options(options_of("compress"));
    const auto rejected = [&](const char* hex) {
        try {
            none.decode(from_hex(hex));
        } catch (const mexido::document_error&) {
            return true;
        }
        return false;
    };
    CHECK(none.decode(none.encode("<a>text</a>")) == "<a>text</a>");
    CHECK(rejected("80"));                // nothing
    CHECK(rejected("8007"));              // a block of the kind that does not exist
    CHECK(rejected("80010100feff"));      // a stored block that ends early
    CHECK(rejected("80010100ffff00"));    // whose size is wrong
    CHECK(rejected("804b0400"));          // refers to something before the start, or is no document
    auto more = none.encode("<a>text</a>");
    more.insert(more.end(), {0x63, 0x00, 0x00});  // one more stream, with a zero byte
    CHECK(rejected(to_hex(more).c_str()));

    // --- a header tells a decoder which schema, or that there is none
    const auto told = [](mexido::xml_codec& from, const std::string& options, const std::string& xml, mexido::xml_codec& to) {
        from.set_options(options_of(options));
        return to.decode(from.encode(xml));
    };
    const std::string typed = "<a xmlns:ns1=\"http://www.w3.org/2001/XMLSchema\" "
                              "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:type=\"ns1:int\">1</a>";
    names.set_options({});
    CHECK(told(none, "header schemaId", "<a>1</a>", names) == "<a>1</a>");
    CHECK(told(none, "header schemaId strings bytes", "<a>1</a>", types) == "<a>1</a>");
    CHECK(told(types, "header schemaId", typed, names) == typed);
    CHECK(told(types, "header schemaId", typed, none) == typed);
    const std::string doc = "<doc xmlns=\"urn:t\"/>";
    CHECK(told(names, "header schemaId=a&b strict", doc, names) == doc);
    const auto named = names.encode(doc);
    const auto refuses = [&](mexido::xml_codec& codec, const std::vector<std::uint8_t>& exi, const std::string& expected) {
        std::string got = "accepted";
        try {
            codec.decode(exi);
        } catch (const mexido::document_error& e) {
            got = e.what();
        }
        if (got.contains(expected)) return;
        ++failures;
        std::println("{}\n  expected {}\n  got      {}", to_hex(exi), expected, got);
    };
    refuses(none, named, "needs the schema 'a&b'");
    names.set_options(options_of("schemaId=other"));
    refuses(names, named, "needs the schema 'a&b'");
    refuses(none, from_hex("90"), "bad_header");       // a preview version
    refuses(none, from_hex("81"), "bad_header");       // version 2
    refuses(none, from_hex("24455849"), "truncated");  // only a cookie
}

/// Types that are represented like others, where EXIficient does something else.
void check_representations(mexido::xml_codec& maps, mexido::xml_codec& none) {
    const auto all = [](const std::string& inside) { return "<all xmlns=\"urn:m\">" + inside + "</all>"; };
    const auto hex = [&](const std::string& options, const std::string& xml) {
        maps.set_options(options_of(options));
        return to_hex(maps.encode(xml));
    };
    // Other types keep their short form.
    const auto others = all("<percent>50</percent><code>A1</code><flag>1</flag>");
    CHECK(hex("represent=xs:decimal=string", others) == hex("default", others));
    check_same(maps, "represent=xs:decimal=string", others);
    // The types themselves.
    for (const auto* const how : {"{urn:m}percent=string", "{urn:m}code=string", "{urn:m}flag=string", "xs:double=decimal", "xs:int=decimal",
                                  "xs:hexBinary=base64Binary", "xs:base64Binary=hexBinary", "{urn:m}step=double"}) {
        check_same(maps, std::string("strings represent=") + how,
                   all("<percent>50</percent><code>A1</code><flag>1</flag><double>1500</double><double>-0.015</double><hex>0AFF</hex>"
                       "<base64>AQID</base64><numbers>1 -2</numbers><step>-5</step>"));
    }
    CHECK(hex("represent=xs:hexBinary=base64Binary", all("<hex>0AFF</hex>")) == hex("default", all("<hex>0AFF</hex>")));
    check_back(maps, "represent=xs:decimal=integer", all("<decimal>5.0</decimal>"), all("<decimal>5</decimal>"));
    check_back(maps, "represent=xs:decimal=double", all("<decimal>123456789000000000000000</decimal>"), all("<decimal>123456789000000000000000</decimal>"));
    check_back(maps, "represent=xs:double=string", all("<double> 1.50E0 </double>"), all("<double>1.50E0</double>"));
    // Nothing changes silently, and limits still hold.
    check_refused(maps, "represent=xs:decimal=integer", all("<decimal>5.5</decimal>"), "'5.5' cannot be written as a whole number");
    check_refused(maps, "represent=xs:decimal=double", all("<decimal>1234567890.12345678901</decimal>"), "cannot be written");
    check_refused(maps, "represent=xs:double=decimal", all("<double>INF</double>"), "cannot be written");
    check_refused(maps, "represent=xs:double=decimal", all("<double>1E9999</double>"), "cannot be written");
    check_refused(maps, "represent=xs:string=integer", all("<string>007</string>"), "cannot be written");
    check_refused(maps, "represent=xs:decimal=string", all("<sale>9.6</sale>"), "not within the limit");
    check_refused(maps, "represent={urn:m}size=string", all("<size>X</size>"), "enumeration");
    maps.set_options(options_of("represent=xs:decimal=string validate"));
    const auto too_much = maps.encode(all("<price>9.6</price>"));
    auto as_sale = too_much;
    as_sale[1] = 0x06;  // the element after <price>
    try {
        maps.decode(as_sale);
        CHECK(false);
    } catch (const mexido::document_error&) {
    }

    // Without validation, what does not fit is written as it is.
    for (const auto* const how : {"represent=xs:decimal=integer", "represent=xs:decimal=double", "represent=xs:double=decimal",
                                  "represent=xs:string=integer", "represent={urn:m}size=string", "represent=xs:double=integer"}) {
        for (const auto* const strings : {"", "strings ", "pre ", "header "}) {
            check_same(maps, std::string(strings) + how,
                       all("<decimal>5.5</decimal><decimal>1234567890.12345678901</decimal><double>INF</double>"
                           "<string>007</string><sale>9.6</sale><size>X</size><double>1E4000</double><decimal>x</decimal>"));
        }
    }

    // Long numbers, which a few bytes can stand for.
    check_back(maps, "represent=xs:double=decimal", all("<double>1E300</double>"), all("<double>1E300</double>"));
    check_back(maps, "represent=xs:double=decimal", all("<double>1E-300</double>"), all("<double>1E-300</double>"));
    check_refused(maps, "represent=xs:double=integer", all("<double>1E4000</double>"), "cannot be written");
    check_back(maps, "default", all("<integer>" + std::string(5000, '9') + "</integer>"), all("<integer>" + std::string(5000, '9') + "</integer>"));
    check_refused(maps, "default", all("<integer>" + std::string(5001, '9') + "</integer>"), "5000 digits");
    maps.set_options(options_of("bytes represent=xs:integer=double validate"));
    auto large = maps.encode(all("<integer>1</integer>"));  // ends with the mantissa 1, the exponent 0 and EE twice
    try {
        const auto exponent = std::ranges::find_end(large, std::array<std::uint8_t, 4>{0, 1, 0, 0}).begin();
        CHECK(exponent != large.end());
        const std::array<std::uint8_t, 2> thousands{0x87, 0x27};
        large.erase(exponent + 3);
        large.insert(exponent + 3, thousands.begin(), thousands.end());
        maps.decode(large);
        CHECK(false);
    } catch (const mexido::document_error& e) {
        CHECK(std::string(e.what()).contains("exponent"));
    }

    check_same(maps, "represent=xs:boolean=integer", all("<boolean>true</boolean><boolean>false</boolean>"));
    check_same(maps, "represent=xs:boolean=double", all("<boolean>true</boolean><boolean>false</boolean>"));
    maps.set_options(options_of("bytes"));
    auto digits_5001 = maps.encode(all("<integer>1</integer>"));  // ends with the sign, 1 and EE twice
    const auto one = std::ranges::find(digits_5001.rbegin(), digits_5001.rend(), std::uint8_t{1}).base() - 1;
    std::vector<std::uint8_t> many(2373, 0xff);
    many.back() = 0x7f;
    digits_5001.insert(digits_5001.erase(one), many.begin(), many.end());
    try {
        maps.decode(digits_5001);
        CHECK(false);
    } catch (const mexido::document_error& e) {
        CHECK(std::string(e.what()).contains("5000 digits"));
    }

    // Space around a number means nothing, also if another encoder kept it.
    maps.set_options(options_of("bytes represent=xs:decimal=string"));
    auto spaced = maps.encode(all("<decimal>1.50</decimal>"));
    const auto first_digit = std::ranges::find(spaced, std::uint8_t{'1'});
    CHECK(first_digit != spaced.end());
    if (first_digit != spaced.end()) *first_digit = ' ';
    CHECK(maps.decode(spaced) == all("<decimal>.50</decimal>"));

    // With `validate`, only what can be written is read: the bytes 00 are the number 0, which has too few digits to be
    // written as bytes.
    maps.set_options(options_of("bytes represent=xs:integer=hexBinary validate"));
    auto digits = maps.encode(all("<integer>12</integer>"));
    const auto twelve = std::ranges::find(digits, std::uint8_t{0x12});
    CHECK(twelve != digits.end());
    if (twelve != digits.end()) *twelve = 0;
    try {
        maps.decode(digits);
        CHECK(false);
    } catch (const mexido::document_error&) {
    }
    maps.set_options(options_of("bytes represent=xs:integer=hexBinary"));
    CHECK(maps.decode(digits) == all("<integer>00</integer>"));

    const auto refused = [&](const std::string& options, const std::string& why) {
        std::string got = "accepted";
        try {
            maps.set_options(options_of(options));
        } catch (const mexido::schema_error& e) {
            got = e.what();
        }
        if (got.contains(why)) return;
        ++failures;
        std::println("{}\n  expected {}\n  got      {}", options, why, got);
    };
    refused("represent=xs:decimal=float", "no representation 'float'");
    refused("represent=xs:decimal=ieeeBinary32", "no representation");
    refused("represent={urn:m}none=string", "no simple type 'none'");
    refused("represent=xs:decimal=string represent=xs:decimal=double", "two representations");
    refused("represent=name=string header", "has no namespace");
    refused("represent={http://www.w3.org/2009/exi}a=string header", "the namespace of the header");
    refused("contained=p:r", "'p:r' cannot be the name of an element");
    refused("contained strict", "strict or compressed");
    refused("contained compress", "strict or compressed");
    refused("contained pre", "strict or compressed");

    // Without a schema there are no types to represent.
    none.set_options(options_of("header represent=xs:decimal=string"));
    CHECK(none.decode(none.encode("<a>1</a>")) == "<a>1</a>");
    // The header may name a representation that an application made up, here for xs:decimal. That only
    // matters where it is used.
    maps.set_options({});
    CHECK(maps.decode(from_hex("a000380098015d5c9b8e9e011bdddb8d0000060000050019")) == all("<int>5</int>"));
    try {
        maps.decode(from_hex("a000380098015d5c9b8e9e011bdddb8d000002000005000019"));
        CHECK(false);
    } catch (const mexido::document_error& e) {
        CHECK(std::string(e.what()).contains("represented as '{urn:x}own', which is not supported"));
    }
}

/// Reading elements that stand on their own.
void check_contained(mexido::xml_codec& maps, mexido::xml_codec& none) {
    const auto record = [](int id, const std::string& more = "") {
        return std::format("<record xmlns=\"urn:m\" id=\"{}\"><name>a</name><value>{}</value>{}</record>", id, id, more);
    };
    const auto without_namespace = [](std::string text) {
        for (std::size_t at; (at = text.find(" xmlns=\"urn:m\"")) != text.npos;) text.erase(at, 14);
        return text;
    };
    const auto log = "<log xmlns=\"urn:m\"><name>a</name>" + without_namespace(record(1) + record(2, record(3))) + "</log>";
    for (const auto* const options : {"contained={urn:m}record", "contained={urn:m}record strings", "contained={urn:m}record bytes strings",
                                      "contained={urn:m}record header cookie strings bytes", "contained={urn:m}record header prefixes comments strings",
                                      "contained={urn:m}record header represent=xs:decimal=string"}) {
        maps.set_options(options_of(options));
        const auto exi = maps.encode(log);
        if (maps.options().in_header) maps.set_options({});  // the header says it all
        const auto found = maps.self_contained_elements(exi);
        CHECK(found.size() == 3);
        if (found.size() != 3) continue;
        for (int i = 0; i < 3; ++i) {
            const auto& e = found[static_cast<std::size_t>(i)];
            CHECK((e.name == mexido::xml_name{"urn:m", "record"}));
            const auto expected = i == 1 ? without_namespace(record(2, record(3))) : without_namespace(record(i + 1));
            const auto got = maps.decode_element(exi, e.begin);
            CHECK(same_document(got, "<record xmlns=\"urn:m\"" + expected.substr(7)));
            // What comes before the element, apart from the header, does not matter. Nor does what follows.
            auto part = std::vector(exi.begin(), exi.begin() + static_cast<std::ptrdiff_t>(e.begin + e.size));
            const auto body = std::string(options).contains("header") ? e.begin : 1;
            std::fill(part.begin() + static_cast<std::ptrdiff_t>(body), part.begin() + static_cast<std::ptrdiff_t>(e.begin), std::uint8_t{0xff});
            CHECK(maps.decode_element(part, e.begin) == got);
        }
        CHECK(found[2].begin > found[1].begin && found[2].begin + found[2].size <= found[1].begin + found[1].size);
        CHECK(maps.decode_element(exi, found[0].begin, mexido::layout::pretty).contains("\n  <"));
        const auto fails = [&](std::size_t at) {
            try {
                maps.decode_element(exi, at);
            } catch (const mexido::document_error&) {
                return true;
            }
            return false;
        };
        CHECK(fails(exi.size()) && fails(exi.size() + 1) && fails(static_cast<std::size_t>(-1)));
    }
    // A namespace that is declared further out comes along.
    none.set_options(options_of("contained={urn:p}b prefixes"));
    const auto exi = none.encode("<a xmlns:p=\"urn:p\" xmlns:q=\"urn:q\" xmlns=\"urn:d\"><c xmlns=\"\"><p:b q:k=\"1\"><d/></p:b></c></a>");
    CHECK(none.decode_element(exi, none.self_contained_elements(exi).at(0).begin) ==
          "<p:b xmlns:p=\"urn:p\" xmlns:q=\"urn:q\" q:k=\"1\"><d/></p:b>");
    // White space that is kept because of something further out, and references to entities.
    const auto alone = [&](const std::string& options, const std::string& xml, const std::string& expected) {
        none.set_options(options_of(options));
        const auto bytes = none.encode(xml);
        CHECK(none.decode(bytes) == xml);
        CHECK(none.decode_element(bytes, none.self_contained_elements(bytes).at(0).begin) == expected);
    };
    alone("contained=r", "<a xml:space=\"preserve\"><r> <b/> <b/> </r></a>", "<r> <b/> <b/> </r>");
    alone("contained=r dtd", "<!DOCTYPE a [<!ENTITY e \"x\">]><a><r>1&e;2</r></a>", "<r>1&e;2</r>");
    // What repeated strings add up to counts for the whole stream.
    {
        mexido::strings outside(mexido::exi_options::unlimited, mexido::exi_options::unlimited, false);
        const std::string kilobytes(60'000, 'x');
        const auto repeat = [&](mexido::strings& table) {
            table.use({"", "a"});
            std::vector<std::uint8_t> bytes(80'000);
            mexido::bit_writer w(bytes);
            mexido::strings writing(mexido::exi_options::unlimited, mexido::exi_options::unlimited, false);
            writing.use({"", "a"});
            writing.write(w, kilobytes);
            for (int i = 0; i < 10'000; ++i) writing.write(w, kilobytes);
            mexido::bit_reader r(bytes);
            for (int i = 0; i < 10'001 && r.ok(); ++i) table.read(r);
            return r.ok();
        };
        auto inside = outside.fresh();
        CHECK(repeat(inside));
        outside.continue_after(inside);
        auto next = outside.fresh();
        CHECK(!repeat(next));
    }
    none.set_options({});
    try {
        none.decode_element(exi, 1);
        CHECK(false);
    } catch (const mexido::document_error& e) {
        CHECK(std::string(e.what()).contains("do not allow"));
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string folder = argv[1];
    std::map<std::string, std::unique_ptr<mexido::xml_codec>> codecs;
    const auto codec_for = [&](const std::string& name) -> mexido::xml_codec& {
        auto& codec = codecs[name];
        if (codec) return *codec;
        if (name == "-" || name == "+") {
            codec = std::make_unique<mexido::xml_codec>(name == "-" ? without_schema::nothing : without_schema::xsd_types);
        } else {
            auto file = folder + "/general/" + name + ".xsd";
            if (!std::filesystem::exists(file)) file = folder + "/options/" + name + ".xsd";
            if (!std::filesystem::exists(file)) file = folder + "/library/" + name + ".xsd";
            codec = std::make_unique<mexido::xml_codec>(file);
        }
        return *codec;
    };
    std::map<std::string, std::vector<std::string>> documents;
    const auto cases = lines_of(folder + "/options/cases.txt");
    const auto sets = lines_of(folder + "/options/sets.txt");
    std::size_t total = 0, lost = 0;
    for (const auto& line : lines_of(folder + "/options/exificient.tsv")) {
        std::istringstream in(line);
        std::string words, name, number, expected;
        std::getline(in, words, '\t');
        std::getline(in, name, '\t');
        std::getline(in, number, '\t');
        std::getline(in, expected);
        const auto index = std::stoul(number) - 1;
        std::string xml;
        if (total < sets.size() * 349) {
            auto& all = documents[name];
            if (all.empty()) all = lines_of(folder + "/general/" + name + ".txt");
            xml = all.at(index);
        } else {
            xml = cases.at(index);
            xml.erase(0, xml.find(" | ") + 3);
            xml.erase(0, xml.find(" | ") + 3);
        }
        ++total;
        // Of these documents, one is valid, and nobody checks patterns.
        const bool is_valid = xml.starts_with("<chars ") || xml.contains(" p:ga=\"5\"");
        if (name == "deviations" && !is_valid) {
            const bool is_fragment = xml.starts_with("fragment:");
            codec_for(name).set_options(options_of(words + " validate"));
            try {
                codec_for(name).encode(is_fragment ? xml.substr(9) : xml, is_fragment ? content::fragment : content::document);
                ++failures;
                std::println("{} | {}: should be refused", words, xml);
            } catch (const mexido::document_error&) {
            }
        }
        if (expected.starts_with("error:")) continue;
        // It writes the names of types without telling their namespace, and "" as a whole number.
        if (words.contains("lexical") && !words.contains("prefixes") && xml.contains("xsi:type=")) continue;
        if (words.starts_with("strict") && name == "attributes" && index == 19) continue;
        // Strict EXI has no xsi:nil for elements that are not nillable, and it silently leaves that out.
        if (words.contains("strict") && xml.starts_with("<g ") && xml.contains("xsi:nil=")) continue;
        auto& codec = codec_for(name);
        const auto options = options_of(words);
        codec.set_options(options);
        const bool fragment = xml.starts_with("fragment:");
        if (fragment) xml.erase(0, 9);
        const auto what = fragment ? content::fragment : content::document;
        std::string got, back;
        try {
            const auto exi = codec.encode(xml, what);
            got = options.compression && same_streams(exi, from_hex(expected)) ? expected : to_hex(exi);
            back = codec.decode(exi, what);
            if (words.contains("strict block=") && got.size() > expected.size()) {
                // It forgets the values of a block whose structure takes no space, and cannot read
                // the result. It does read ours.
                ++lost;
                got = expected;
            } else if (options.compression && codec.decode(from_hex(expected), what) != back) {
                got = "its compression is read differently";
            }
            if (codec.encode(back, what) != exi) got = "after decoding: " + to_hex(codec.encode(back, what));
            if (!check_promises(codec, exi, false, what)) got = "broken promise";
            if (options.in_header) {  // a decoder that knows nothing about the options
                codec.set_options({});
                if (codec.decode(exi, content::document) != back) got = "the header is not enough";
            }
        } catch (const std::exception& e) {
            got += std::string(" error: ") + e.what();
        }
        if (got == expected) continue;
        ++failures;
        std::println("{} | {} {}: {}\n  expected {}\n  got      {}\n  decoded  {}", words, name, number, xml, expected, got, back);
    }
    std::println("{} that EXIficient cannot read back", lost);
    CHECK(total > 3700 && lost == 11);
    check_details(codec_for("-"), codec_for("+"), codec_for("names"));
    check_representations(codec_for("maps"), codec_for("-"));
    check_contained(codec_for("maps"), codec_for("-"));
    for (const auto* const name : {"v", "w"}) {  // the default values are those of the place
        const auto options = std::string("contained=") + name;
        check_same(codec_for("defaults"), options, "<d><p><v>1</v><w>3</w></p><q><v>2</v><w/></q></d>");
        const auto exi = codec_for("defaults").encode("<d><p><v>1</v><w>3</w></p><q><v>2</v><w/></q></d>");
        const auto found = codec_for("defaults").self_contained_elements(exi);
        CHECK(found.size() == 2 && codec_for("defaults").decode_element(exi, found.back().begin) ==
                                       (*name == 'v' ? "<v>2</v>" : "<w/>"));
        check_refused(codec_for("defaults"), options, "<d><p><v>2</v><w>3</w></p><q><v>2</v><w/></q></d>", "fixed value '1'");
    }
    std::println("{} documents, {} failures", total, failures);
    return failures != 0;
}
