// Checks that XML with a schema loaded at run time gives the same bytes as the message classes.
// usage: xml_messages <folder with the ISO 15118-20 schemas> <file with "namespace <tab> JSON <tab> EXI hex">...
// Each message is decoded to XML and encoded again. Prints "schema <tab> document|fragment <tab> XML
// <tab> EXI hex", which oracle/compare_xml.sh gives to EXIficient.

#include <cstdio>
#include <fstream>
#include <map>
#include <string>

#include "check.hpp"
#include "mexido/xml/codec.hpp"

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string folder = argv[1], v20 = "urn:iso:std:iso:15118:-20:";
    const std::map<std::string, std::string> files{{"urn:iso:15118:2:2010:AppProtocol", "V2G_CI_AppProtocol.xsd"},
                                                   {"http://www.w3.org/2000/09/xmldsig#", "xmldsig-core-schema.xsd"},
                                                   {v20 + "CommonMessages", "iso15118_20/V2G_CI_CommonMessages.xsd"},
                                                   {v20 + "DC", "iso15118_20/V2G_CI_DC.xsd"},
                                                   {v20 + "AC", "iso15118_20/V2G_CI_AC.xsd"}};
    std::map<std::string, mexido::xml_codec> codecs;
    for (const auto& [uri, file] : files) {
        codecs.emplace(uri, mexido::xml_codec(folder + "/" + file, {folder, folder + "/iso15118_20"}));
    }

    int same = 0, impossible = 0;
    for (int i = 2; i < argc; ++i) {
        std::ifstream in(argv[i]);
        CHECK(in.good());
        for (std::string uri, json, hex; std::getline(in, uri, '\t') && std::getline(in, json, '\t') && std::getline(in, hex);) {
            const auto root = json.substr(2, json.find('"', 2) - 2);
            const auto what = root.ends_with("Req") || root.ends_with("Res") ? mexido::content::document
                                                                             : mexido::content::fragment;
            auto& codec = codecs.at(uri);
            try {
                const auto xml = codec.decode(from_hex(hex), what);
                const auto again = to_hex(codec.encode(xml, what));
                CHECK(again == hex);
                if (again != hex) std::printf("%s\n%s\n%s\n", xml.c_str(), hex.c_str(), again.c_str());
                same += again == hex;
                std::string line;  // the same document without line breaks
                for (const char c : xml) line += c == '\n' ? "&#10;" : c == '\t' ? "&#9;" : std::string(1, c);
                std::printf("%s\t%s\t%s\t%s\n", files.at(uri).c_str(),
                            what == mexido::content::document ? "document" : "fragment", line.c_str(), hex.c_str());
            } catch (const mexido::document_error& e) {
                if (std::string_view(e.what()).contains("XML does not allow")) {  // e.g. U+0001
                    ++impossible;
                    continue;
                }
                ++failures;
                std::printf("%s\n%s\n", json.c_str(), e.what());
            }
        }
    }
    std::fprintf(stderr, "%d messages the same, %d cannot be XML\n", same, impossible);
    CHECK(same > 0);
    return failures == 0 ? 0 : 1;
}
