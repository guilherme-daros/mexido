// XML to EXI and back with a schema loaded at run time.
// The expected bytes come from EXIficient; see exificient/encode.sh.
// usage: xml_test <folder tests/library>

#include <format>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include "check.hpp"
#include "xml_promises.hpp"

using mexido::content;

namespace {

std::string read(const std::string& file) {
    std::ifstream in(file);
    return {std::istreambuf_iterator(in), {}};
}

/// The sample documents may be formatted; none has a line break inside a value.
std::string without_indentation(std::string_view xml) {
    std::string out;
    bool at_start = false;
    for (const char c : xml) {
        at_start = c == '\n' || (at_start && c == ' ');
        if (!at_start) out += c;
    }
    return out;
}

void check_error(std::string_view about, std::string_view expected, auto&& call) {
    std::string got = "accepted";
    try {
        call();
    } catch (const mexido::document_error& e) {
        got = e.what();
    }
    if (got.contains(expected)) return;
    ++failures;
    std::printf("%.*s\n  expected %.*s\n  got      %s\n", static_cast<int>(about.size()), about.data(),
                static_cast<int>(expected.size()), expected.data(), got.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string folder = argv[1];
    mexido::xml_codec codec(folder + "/library.xsd");

    // --- the same documents as the generated classes, both ways
    std::vector<std::pair<std::vector<std::uint8_t>, content>> all_exi;
    std::vector<std::pair<std::string, content>> all_xml;
    std::ifstream in(folder + "/exificient.tsv");
    for (std::string file, hex; std::getline(in, file, '\t') && std::getline(in, hex);) {
        const auto what = file == "item.xml" ? content::fragment : content::document;
        const auto xml = read(folder + "/" + file);
        const auto exi = codec.encode(xml, what);
        CHECK(to_hex(exi) == hex);
        const auto back = codec.decode(exi, what);
        CHECK(codec.encode(back, what) == exi);
        // The declaration of an unused prefix gets lost in the smallest documents.
        if (back != without_indentation(xml)) CHECK(file == "item.xml" || file == "catalogue_empty.xml");
        all_exi.emplace_back(exi, what);
        all_xml.emplace_back(xml, what);
    }
    CHECK(all_exi.size() == 5);

    // --- details of XML, also as EXIficient has them
    const auto loan = [](std::string_view name, std::string_view serial, std::string_view renewed,
                         std::string_view attributes = "", std::string_view before = "") {
        return std::format("{}<Loan xmlns=\"urn:example:library\" xmlns:p=\"urn:example:people\"{}><Reader><p:Name>{}"
                           "</p:Name></Reader><Serial>{}</Serial><Renewed>{}</Renewed><Count>0</Count>"
                           "<Balance>7</Balance></Loan>",
                           before, attributes, name, serial, renewed);
    };
    const auto encoded = [&](const std::string& xml) { return to_hex(codec.encode(xml)); };
    constexpr std::string_view plain = "80400d04800040000700";
    CHECK(encoded(loan("A", "0", "false")) == plain);
    CHECK(encoded(loan(" A  b ", " 12 ", " 1 ")) == "80402081048081888080c140000700");
    CHECK(encoded(loan("", "0", "0")) == "80442000100001c0");
    CHECK(encoded(loan("   ", "0", "0")) == "804014808080800040000700");
    CHECK(encoded(loan("A<!-- c -->B<![CDATA[<C>]]>&amp;&#x20AC;", "+007", "0")) == "8040250508f10cf89ab104807040000700");
    CHECK(encoded(loan("A", "-0", "false", " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
                                           "xsi:schemaLocation=\"urn:example:library library.xsd\"")) == plain);
    CHECK(encoded(loan("A", "0", "false", "", "\xef\xbb\xbf<?xml version=\"1.0\"?>\n<!-- hi -->\n<!DOCTYPE Loan>\n")) == plain);
    CHECK(encoded("<q:Loan xmlns:q=\"urn:example:library\">\r\n <q:Reader><Name xmlns=\"urn:example:people\">A</Name></q:Reader>"
                  "<q:Serial>0</q:Serial>\n<q:Renewed>false</q:Renewed><q:Count>0</q:Count><q:Balance>7</q:Balance></q:Loan>") == plain);
    const auto quoted = loan("&lt;&amp;&gt;&quot;&#13;\t&#x1F6B2;", "0", "0");
    CHECK(codec.decode(codec.encode(quoted)).contains("<p:Name>&lt;&amp;&gt;\"&#13;\t\U0001F6B2</p:Name>"));

    // --- indented
    CHECK(codec.decode(from_hex("8028"), content::document, mexido::layout::pretty) == "<Catalogue xmlns=\"urn:example:library\"/>");
    CHECK(codec.decode(all_exi.back().first, content::fragment, mexido::layout::pretty) ==
          "<Item xmlns=\"urn:example:library\" xmlns:p=\"urn:example:people\" shelf=\"1\">\n"
          "  <Book>\n"
          "    <Title>T</Title>\n"
          "    <Author>\n"
          "      <p:Name>A</p:Name>\n"
          "    </Author>\n"
          "  </Book>\n"
          "  <Condition>new</Condition>\n"
          "</Item>");

    // --- broken documents: the message must say what and where
    const auto refused = [&](std::string_view expected, const std::string& xml, content what = content::document) {
        check_error(xml, expected, [&] { return codec.encode(xml, what); });
    };
    codec.set_options({.validate = true});
    refused("no root element", "");
    refused("two attributes 'xmlns:q'", loan("A", "0", "0", " xmlns:q='u' xmlns:q='v'"));
    for (const auto* const name : {"type", "nil"}) {
        refused("two attributes", loan("A", "0", "0", std::format(" xmlns:x='http://www.w3.org/2001/XMLSchema-instance' x:{0}='1' x:{0}='true'", name)));
    }
    refused("line 2", "<Loan>\n</Loa>");
    refused("no root element", "<!-- nothing -->");
    refused("text outside", "x<a/>");
    refused("more than one root", "<a/><b/>");
    refused("no global element 'Loan' in the namespace ''", "<Loan/>");
    refused("no global element 'Item'", read(folder + "/item.xml"));
    refused("no element 'Nothing'", "<Nothing xmlns=\"urn:example:library\"/>", content::fragment);
    refused("the prefix 'q' is not declared", "<q:Loan/>");
    refused("expected Reader", "<Loan xmlns=\"urn:example:library\"/>");
    refused("line 3, in Serial: 'x' is not a whole number", loan("A\n\n", "x", "0"));
    refused("'1.5' is not a whole number", loan("A", "1.5", "0"));
    refused("'yes' is not a boolean", loan("A", "0", "yes"));
    refused("unknown entity in '&who;'", loan("&who;", "0", "0"));
    refused("invalid character", loan("&#1;", "0", "0"));
    refused("invalid character", loan("&#xD800;", "0", "0"));
    refused("invalid character", loan("\xff", "0", "0"));
    refused("invalid character", loan("<![CDATA[\x01]]>", "0", "0"));
    CHECK(encoded(loan("&a;", "0", "false", "", "<!DOCTYPE Loan [<!ENTITY a 'A'>]>")) == plain);
    for (const auto* const name : {"p:", ":a", "p:a:b", "p:1"}) {
        refused("is not a name", loan("A", "0", "0", std::format(" xmlns:{}=\"u\"", name)));
        refused("is not a name", loan("A", "0", "0", std::format(" {}=\"\"", name)));
        refused("is not a name", std::format("<{0} xmlns:p='u'/>", name));
    }
    refused("zero byte", loan(std::string_view("A\0B", 3), "0", "0"));
    refused("unexpected attribute 'a'", loan("A", "0", "0", " a=\"\""));
    refused("xsi:type names the unknown type 'b'", loan("A", "0", "0", " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:type=\"b\""));
    refused("only allows text", loan("<p:b/>", "0", "0"));
    refused("'Name' in the namespace 'urn:example:library' is not allowed here, expected Name",
            "<Loan xmlns=\"urn:example:library\"><Reader><Name>A</Name></Reader></Loan>");

    const auto catalogue = [](std::string_view attributes, std::string_view content) {
        return std::format("<Catalogue xmlns=\"urn:example:library\" xmlns:p=\"urn:example:people\"><Item {}>{}</Item></Catalogue>",
                           attributes, content);
    };
    const std::string tape = "<Tape><Title>x</Title><Minutes>1</Minutes></Tape>";
    CHECK(encoded(catalogue("shelf=' 1 '", "<Tape><Title>x</Title><Minutes>1</Minutes></Tape><Condition> new </Condition>"
                                           "<Barcode> 00ff10ab </Barcode>")) == "80229006f00020002007f8855940");
    refused("'13' is not between -3 and 12", catalogue("shelf='13'", tape));
    refused("'99999999999999999999999' is not between", catalogue("shelf='99999999999999999999999'", tape));
    refused("expected attribute added, attribute shelf", catalogue("", tape));
    refused("unexpected text 'hello'", catalogue("shelf='1'", "hello" + tape));
    refused("Medium: is abstract", catalogue("shelf='1'", "<Medium/>"));
    refused("not one of the enumeration values", catalogue("shelf='1'", tape + "<Condition>old</Condition>"));
    refused("is of length 3, which is not between 4 and 4", catalogue("shelf='1'", tape + "<Condition>new</Condition><Barcode>001122</Barcode>"));
    refused("is not hex", catalogue("shelf='1'", tape + "<Condition>new</Condition><Barcode>0011223g</Barcode>"));
    refused("is of length 0, which is not between 1 and 40", catalogue("shelf='1'", "<Tape><Title/></Tape>"));
    refused("expected Side", catalogue("shelf='1'", "<Tape><Title>x</Title><Side>a</Side></Tape>"));
    refused("two attributes", catalogue("shelf='1' shelf='1'", tape));

    // --- broken streams
    const auto broken = [&](std::string_view expected, std::string_view hex) {
        check_error(hex, expected, [&] { return codec.decode(from_hex(hex)); });
    };
    broken("truncated", "");
    broken("bad_header", "0040");
    broken("unknown_root", "80ff");
    broken("/Loan/Reader/Name: truncated", "80400d");
    broken("trailing_data", std::string(plain) + "00");

    // --- random damage
    std::mt19937 random(1);
    const auto below = [&](std::size_t n) { return std::uniform_int_distribution<std::size_t>(0, n - 1)(random); };
    int accepted = 0, rejected = 0;
    for (int i = 0; i < 20000; ++i) {
        const bool is_xml = i % 2 == 0;
        const std::size_t n = below(all_xml.size());
        const auto& [text, what] = all_xml[n];
        std::vector<std::uint8_t> bytes = is_xml ? std::vector<std::uint8_t>(text.begin(), text.end()) : all_exi[n].first;
        for (auto damage = below(3) + 1; damage > 0; --damage) {
            const auto at = below(bytes.size());
            switch (below(4)) {
                case 0: bytes[at] = static_cast<std::uint8_t>(below(256)); break;
                case 1: bytes[at] = static_cast<std::uint8_t>(bytes[at] ^ 1u << below(8)); break;
                case 2: bytes.insert(bytes.begin() + static_cast<std::ptrdiff_t>(at), bytes[below(bytes.size())]); break;
                default: bytes.resize(at + 1);
            }
        }
        codec.set_options({.validate = i % 4 < 2});
        ++(check_promises(codec, bytes, is_xml, what) ? accepted : rejected);
    }
    CHECK(accepted > 1000 && rejected > 1000);
    return failures == 0 ? 0 : 1;
}
