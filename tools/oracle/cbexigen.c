// Compares "namespace <tab> JSON <tab> hex" lines on stdin with libcbv2g, the C codec that
// EVerest's cbexigen generates: it must decode each stream and encode it again to the same
// bytes. It has fixed-size buffers, so it refuses some valid messages; those are counted by
// error. Matching lines go to stdout; differences and a summary go to stderr.
//
// Known differences, all in libcbv2g:
// - After the last item that maxOccurs allows, some lists still expect an event code with room for
//   another item. EXI 8.5.4 has no such event there, and the Java codec agrees with this one.
//   Such messages are refused, mostly with -110 or -150 (EVerest/cbexigen#143). In the archived
//   standalone libcbv2g the encoder has the bug too, which shows up as DIFFERENT.
// - The canonical form of an empty string is refused with error -151.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cbv2g/app_handshake/appHand_Decoder.h"
#include "cbv2g/app_handshake/appHand_Encoder.h"
#include "cbv2g/iso_20/iso20_AC_Decoder.h"
#include "cbv2g/iso_20/iso20_AC_Encoder.h"
#include "cbv2g/iso_20/iso20_CommonMessages_Decoder.h"
#include "cbv2g/iso_20/iso20_CommonMessages_Encoder.h"
#include "cbv2g/iso_20/iso20_DC_Decoder.h"
#include "cbv2g/iso_20/iso20_DC_Encoder.h"

enum { MAX = 1 << 22 };
static uint8_t in[MAX], out[MAX];
static char line[4 * MAX];

#define TRY(NAME)                                                       \
    do {                                                                \
        static struct NAME value;                                       \
        memset(&value, 0, sizeof value);                                \
        exi_bitstream_init(&stream, in, size, 0, NULL);                 \
        error = decode_##NAME(&stream, &value);                         \
        if (error != 0) break;                                          \
        exi_bitstream_init(&stream, out, sizeof out, 0, NULL);          \
        error = encode_##NAME(&stream, &value);                         \
        length = exi_bitstream_get_length(&stream);                     \
    } while (0)

static int ends_with(const char* text, size_t size, const char* end) {
    const size_t n = strlen(end);
    return size >= n && memcmp(text + size - n, end, n) == 0;
}

int main(void) {
    int total = 0, same = 0, different = 0, refused[1024] = {0};
    while (fgets(line, sizeof line, stdin)) {
        char* json = strchr(line, '\t');
        char* hex = strrchr(line, '\t');
        const char* root = json + 3;  // after {"
        const size_t root_size = strcspn(root, "\"");
        const int message = ends_with(root, root_size, "Req") || ends_with(root, root_size, "Res");
        size_t size = 0, length = 0;
        for (const char* p = hex + 1; sscanf(p, "%2hhx", &in[size]) == 1; p += 2) ++size;

        exi_bitstream_t stream;
        int error = 0;
        const size_t uri = (size_t)(json - line);
        if (ends_with(line, uri, "AppProtocol")) TRY(appHand_exiDocument);
        else if (ends_with(line, uri, "xmldsig#")) TRY(iso20_xmldsigFragment);
        else if (ends_with(line, uri, ":AC")) TRY(iso20_ac_exiDocument);
        else if (ends_with(line, uri, ":DC")) TRY(iso20_dc_exiDocument);
        else if (message) TRY(iso20_exiDocument);
        else TRY(iso20_exiFragment);

        ++total;
        if (error != 0) {
            ++refused[(unsigned)-error % 1024];
            if (getenv("VERBOSE")) fprintf(stderr, "REFUSED %d %s", error, line);
        } else if (length != size || memcmp(in, out, size) != 0) {
            ++different;
            fprintf(stderr, "DIFFERENT %s  cbexigen ", line);
            for (size_t i = 0; i < length; ++i) fprintf(stderr, "%02x", out[i]);
            fputc('\n', stderr);
        } else {
            ++same;
            fputs(line, stdout);
        }
    }
    fprintf(stderr, "%d messages, %d the same, %d different", total, same, different);
    for (int i = 0; i < 1024; ++i) {
        if (refused[i]) fprintf(stderr, ", %d refused with error -%d", refused[i], i);
    }
    fputc('\n', stderr);
    return different != 0;
}
