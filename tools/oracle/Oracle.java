// Compares "namespace <tab> JSON <tab> hex" lines on stdin with the Java codec, both ways.
// Matching lines go to stdout; differences and a summary go to stderr.

import com.fasterxml.jackson.databind.ObjectMapper;
import com.siemens.ct.exi.main.cmd.EXICodec;
import java.io.*;
import java.nio.charset.StandardCharsets;

public class Oracle {
    static final java.util.Set<String> FRAGMENTS =
        java.util.Set.of("SignedInfo", "PnC_AReqAuthorizationMode", "OEMProvisioningCertificateChain");

    public static void main(String[] args) throws Exception {
        var in = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));
        var out = new PrintStream(new FileOutputStream(FileDescriptor.out), true, "UTF-8");
        var err = new PrintStream(new FileOutputStream(FileDescriptor.err), true, "UTF-8");
        var codec = new EXICodec();
        var json = new ObjectMapper();
        int total = 0, skipped = 0, badEncode = 0, badDecode = 0, fragments = 0;
        for (String line; (line = in.readLine()) != null; ) {
            String[] f = line.split("\t");
            total++;
            // The codec's JSON layer turns an absent SchemaID into 0, so it cannot express this
            // message. EXIficient itself handles it; tests/codec_test.cpp has the bytes.
            if (f[1].startsWith("{\"supportedAppProtocolRes\"") && !f[1].contains("SchemaID")) {
                skipped++;
                continue;
            }
            String root = f[1].substring(2, f[1].indexOf('"', 2));
            boolean message = root.endsWith("Req") || root.endsWith("Res");
            // The codec writes only these as fragments, which is what a signature needs. It writes
            // the others as whole documents or not at all; tools/oracle/cbexigen.c covers them.
            if (!message && !FRAGMENTS.contains(root)) {
                skipped++;
                continue;
            }
            byte[] ours = java.util.HexFormat.of().parseHex(f[2]);
            byte[] theirs = codec.encode(f[1], f[0]);
            boolean same = java.util.Arrays.equals(ours, theirs);
            if (!same) {
                badEncode++;
                err.println("ENCODE " + f[1] + "\n  ours " + f[2] + "\n  java "
                    + (theirs == null ? codec.get_last_encoding_error() : java.util.HexFormat.of().formatHex(theirs)));
            }
            if (!message) {  // it cannot decode any of its fragments but SignedInfo
                fragments++;
                if (same) out.println(line);
                continue;
            }
            String decoded = codec.decode(ours, f[0]);
            if (decoded == null || !json.readTree(decoded).equals(json.readTree(f[1]))) {
                badDecode++;
                same = false;
                err.println("DECODE " + f[1] + "\n  java " + (decoded == null ? codec.get_last_decoding_error() : decoded));
            }
            if (same) out.println(line);
        }
        err.println(total + " messages, " + skipped + " skipped (not supported by it), " + fragments + " fragments compared one way, " + badEncode + " encoded differently, " + badDecode + " decoded differently");
        System.exit(badEncode + badDecode == 0 ? 0 : 1);
    }
}
