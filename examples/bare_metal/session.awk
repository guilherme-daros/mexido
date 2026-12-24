# Turns tests/vectors/session.tsv into a C++ header.
BEGIN { FS = "\t"; print "#pragma once\n#include <array>\n#include <cstdint>\n#include <span>\n"
        print "struct recorded { char kind; std::span<const std::uint8_t> exi; };" }
$1 ~ /AppProtocol$|CommonMessages$|DC$/ && $2 ~ /^{"[A-Za-z_]*(Req|Res)"/ {
    kind = $1 ~ /AppProtocol$/ ? "s" : $1 ~ /DC$/ ? "d" : "c"
    printf "[[gnu::section(\".testdata\")]] constexpr std::uint8_t message_%d[]{", n
    for (i = 1; i < length($3); i += 2) printf "0x%s,", substr($3, i, 2)
    print "};"
    list = list "    {'" kind "', message_" n++ "},\n"
}
END { printf "constexpr std::array<recorded, %d> session{{\n%s}};\n", n, list }
