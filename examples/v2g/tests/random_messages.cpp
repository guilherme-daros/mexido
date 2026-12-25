// Prints random messages as "namespace <tab> JSON <tab> EXI hex", to compare with other codecs.
// usage: random_messages [count] [seed] [ascii]

#include <cstdlib>
#include <vector>

#include "check.hpp"
#include "mexido/json/write.hpp"
#include "random_message.hpp"

using namespace v2g;

/// The Java codec writes these algorithms and no Ids into every SignedInfo it encodes on its
/// own, whatever it is given. Signatures inside messages are not changed.
static void as_java_signs(xmldsig::SignedInfo& info, mexido::arena& memory) {
    static constexpr std::string_view canonical = "http://www.w3.org/TR/canonical-exi/";
    static constexpr xmldsig::Transform transform{canonical};
    info.id.reset();
    info.canonicalization_method.algorithm = canonical;
    info.signature_method.algorithm = "http://www.w3.org/2001/04/xmldsig-more#ecdsa-sha256";
    mexido::list_builder<xmldsig::Reference> references(memory);
    for (xmldsig::Reference r : info.reference.first(std::min<std::size_t>(info.reference.size(), 4))) {
        r.id.reset();
        r.type.reset();
        if (!r.uri) r.uri = "#id";
        r.transforms = xmldsig::Transforms{std::span(&transform, 1)};
        r.digest_method.algorithm = "http://www.w3.org/2001/04/xmlenc#sha256";
        testing::push(references, r);
    }
    info.reference = references.view();
}

template <class Schema>
static bool print_one(testing::source& s, std::vector<std::uint8_t>& out) {
    s.memory.reset();
    auto message = testing::random_message<Schema>(s);
    if constexpr (std::is_same_v<Schema, xmldsig::fragment>) as_java_signs(std::get<0>(message), s.memory);
    const auto size = testing::encode<Schema>(message, out);
    if (!size) {
        std::fprintf(stderr, "encode failed: %s\n", mexido::to_string(size.error().code).data());
        return false;
    }
    std::printf("%s\t%s\t%s\n", Schema::uri.data(), mexido::to_json<Schema>(message).c_str(),
                to_hex(std::span(out).first(*size)).c_str());
    return true;
}

int main(int argc, char** argv) {
    const int count = argc > 1 ? std::atoi(argv[1]) : 10;
    const std::uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    std::vector<std::byte> storage(1 << 24);
    std::vector<std::uint8_t> out(1 << 24);
    mexido::arena memory(storage);
    testing::source s{std::mt19937_64(seed), memory, argc > 3 && std::string_view(argv[3]) == "ascii"};
    for (int i = 0; i < count; ++i) {
        bool ok = true;
        std::size_t n = 0;
        // Roughly in proportion to the number of messages: 2, 26, 10, 4, 1 and 6.
        constexpr std::size_t share[]{0, 1, 1, 1, 1, 2, 2, 3, 4, 5};
        testing::for_each_schema([&]<class Schema> {
            if (n++ == share[i % 10]) ok = print_one<Schema>(s, out);
        });
        if (!ok) return 1;
    }
}
