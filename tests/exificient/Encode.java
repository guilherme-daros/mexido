// Encodes XML files with EXIficient, the reference implementation, using the options that mexido
// has: bit-packed, non-strict, no value string table.
// usage: Encode <schema.xsd> <document.xml | fragment:document.xml>...
// Prints "file <tab> hex" for each.

import com.siemens.ct.exi.core.helpers.DefaultEXIFactory;
import com.siemens.ct.exi.grammars.GrammarFactory;
import com.siemens.ct.exi.main.api.sax.EXIResult;
import java.io.ByteArrayOutputStream;
import java.util.HexFormat;
import javax.xml.parsers.SAXParserFactory;
import org.xml.sax.InputSource;

public class Encode {
    public static void main(String[] args) throws Exception {
        for (int i = 1; i < args.length; i++) {
            boolean fragment = args[i].startsWith("fragment:");
            String file = args[i].substring(fragment ? 9 : 0);
            var factory = DefaultEXIFactory.newInstance();
            factory.setGrammars(GrammarFactory.newInstance().createGrammars(args[0]));
            factory.setValuePartitionCapacity(0);
            factory.setFragment(fragment);
            var out = new ByteArrayOutputStream();
            var result = new EXIResult(factory);
            result.setOutputStream(out);
            var parser = SAXParserFactory.newInstance();
            parser.setNamespaceAware(true);
            var reader = parser.newSAXParser().getXMLReader();
            reader.setContentHandler(result.getHandler());
            reader.parse(new InputSource(new java.io.File(file).toURI().toString()));
            System.out.println(new java.io.File(file).getName() + "\t" + HexFormat.of().formatHex(out.toByteArray()));
        }
    }
}
