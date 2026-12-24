// Encodes the output of tests/xml_messages with EXIficient and compares the bytes.
// usage: CompareXml <folder with all schemas>

import com.siemens.ct.exi.core.EXIFactory;
import com.siemens.ct.exi.core.helpers.DefaultEXIFactory;
import com.siemens.ct.exi.grammars.GrammarFactory;
import com.siemens.ct.exi.main.api.sax.EXIResult;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import javax.xml.parsers.SAXParserFactory;
import org.xml.sax.InputSource;

public class CompareXml {
    public static void main(String[] args) throws Exception {
        var in = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));
        var factories = new HashMap<String, EXIFactory>();
        var parser = SAXParserFactory.newInstance();
        parser.setNamespaceAware(true);
        int total = 0, different = 0;
        for (String line; (line = in.readLine()) != null; total++) {
            String[] f = line.split("\t");
            var factory = factories.get(f[0] + f[1]);
            if (factory == null) {
                factory = DefaultEXIFactory.newInstance();
                factory.setGrammars(GrammarFactory.newInstance().createGrammars(args[0] + "/" + new File(f[0]).getName()));
                factory.setValuePartitionCapacity(0);
                factory.setFragment(f[1].equals("fragment"));
                factories.put(f[0] + f[1], factory);
            }
            var out = new ByteArrayOutputStream();
            var result = new EXIResult(factory);
            result.setOutputStream(out);
            var reader = parser.newSAXParser().getXMLReader();
            reader.setContentHandler(result.getHandler());
            reader.parse(new InputSource(new StringReader(f[2])));
            String theirs = HexFormat.of().formatHex(out.toByteArray());
            if (!theirs.equals(f[3])) {
                different++;
                System.out.println(f[2] + "\n  mexido     " + f[3] + "\n  exificient " + theirs);
            }
        }
        System.out.println(total + " documents, " + different + " encoded differently");
        System.exit(total > 0 && different == 0 ? 0 : 1);
    }
}
