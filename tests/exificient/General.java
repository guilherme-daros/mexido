// What EXIficient makes of the documents in tests/general. NAME.txt has one document per line for
// the schema NAME.xsd; "fragment:" in front selects a fragment.
// usage: General <folder>
// Prints "NAME <tab> line <tab> hex, or the error" for each.

import com.siemens.ct.exi.core.helpers.DefaultEXIFactory;
import com.siemens.ct.exi.core.grammars.Grammars;
import com.siemens.ct.exi.grammars.GrammarFactory;
import com.siemens.ct.exi.main.api.sax.EXIResult;
import java.io.ByteArrayOutputStream;
import java.io.StringReader;
import java.nio.file.*;
import java.util.HexFormat;
import javax.xml.parsers.SAXParserFactory;
import org.xml.sax.InputSource;

public class General {
    public static void main(String[] args) throws Exception {
        try (var files = Files.list(Path.of(args[0]))) {
            for (var file : files.filter(f -> f.toString().endsWith(".txt")).sorted().toList()) run(file);
        }
    }

    static void run(Path file) throws Exception {
        String path = file.toString().replace(".txt", ".xsd");
        String name = file.getFileName().toString().replace(".txt", "");
        Grammars grammars;
        try {
            grammars = GrammarFactory.newInstance().createGrammars(path);
        } catch (Exception e) {
            System.out.println(name + "\t0\terror: " + e);
            return;
        }
        int line = 0;
        for (String document : Files.readAllLines(file)) {
            line++;
            boolean fragment = document.startsWith("fragment:");
            String result;
            try {
                var factory = DefaultEXIFactory.newInstance();
                factory.setGrammars(grammars);
                factory.setValuePartitionCapacity(0);
                factory.setFragment(fragment);
                var out = new ByteArrayOutputStream();
                var exi = new EXIResult(factory);
                exi.setOutputStream(out);
                var parser = SAXParserFactory.newInstance();
                parser.setNamespaceAware(true);
                var reader = parser.newSAXParser().getXMLReader();
                reader.setContentHandler(exi.getHandler());
                reader.parse(new InputSource(new StringReader(document.substring(fragment ? 9 : 0))));
                result = HexFormat.of().formatHex(out.toByteArray());
            } catch (Exception e) {
                result = "error: " + e;
            }
            System.out.println(name + "\t" + line + "\t" + result.replace('\n', ' '));
        }
    }
}
