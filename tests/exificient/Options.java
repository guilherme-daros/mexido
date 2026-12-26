// What EXIficient makes of documents with other EXI options than those of ISO 15118.
// usage: Options <tests folder>
// Every document in general/ with each set of options in options/sets.txt, then those in
// options/cases.txt, which are "options | schema | document". The schema is a file in general/ or
// options/, "-" for none, or "+" for just the types of XML Schema.
// Prints "options <tab> schema <tab> line <tab> hex, or the error" for each.

import com.siemens.ct.exi.core.*;
import com.siemens.ct.exi.core.grammars.Grammars;
import com.siemens.ct.exi.core.helpers.DefaultEXIFactory;
import com.siemens.ct.exi.grammars.GrammarFactory;
import com.siemens.ct.exi.main.api.sax.EXIResult;
import java.io.ByteArrayOutputStream;
import java.io.StringReader;
import java.nio.file.*;
import java.util.*;
import javax.xml.namespace.QName;
import javax.xml.parsers.SAXParserFactory;
import org.xml.sax.InputSource;

public class Options {
    static final Map<String, Grammars> known = new HashMap<>();

    static Grammars grammars(Path tests, String name) throws Exception {
        var factory = GrammarFactory.newInstance();
        if (name.equals("-")) return factory.createSchemaLessGrammars();
        if (name.equals("+")) return factory.createXSDTypesOnlyGrammars();
        if (!known.containsKey(name)) {
            var file = tests.resolve("general/" + name + ".xsd");
            if (!Files.exists(file)) file = tests.resolve("options/" + name + ".xsd");
            if (!Files.exists(file)) file = tests.resolve("library/" + name + ".xsd");
            known.put(name, factory.createGrammars(file.toString()));
        }
        return known.get(name);
    }

    /// "xs:decimal" or "{namespace}name".
    static QName name(String text) {
        if (text.startsWith("xs:")) return new QName("http://www.w3.org/2001/XMLSchema", text.substring(3));
        return QName.valueOf(text);
    }

    static String encode(Grammars grammars, String options, String document) {
        try {
            var factory = DefaultEXIFactory.newInstance();
            factory.setGrammars(grammars);
            factory.setValuePartitionCapacity(0);
            var words = new ArrayList<>(List.of(options.split(" ")));
            if (document.startsWith("fragment:")) {
                document = document.substring(9);
                words.add("fragment");
            }
            var fidelity = words.contains("strict") ? FidelityOptions.createStrict() : FidelityOptions.createDefault();
            factory.setFidelityOptions(fidelity);
            var types = new ArrayList<QName>();
            var representations = new ArrayList<QName>();
            var contained = new ArrayList<QName>();
            for (var word : words) {
                var value = word.replaceFirst("[^=]*=?", "");
                switch (word.replaceFirst("=.*", "")) {
                    case "", "strict", "default" -> {}
                    case "bytes" -> factory.setCodingMode(CodingMode.BYTE_PACKED);
                    case "pre" -> factory.setCodingMode(CodingMode.PRE_COMPRESSION);
                    case "compress" -> factory.setCodingMode(CodingMode.COMPRESSION);
                    case "block" -> factory.setBlockSize(Integer.parseInt(value));
                    case "strings" -> { factory.setValuePartitionCapacity(-1); factory.setValueMaxLength(-1); }
                    case "capacity" -> factory.setValuePartitionCapacity(Integer.parseInt(value));
                    case "length" -> factory.setValueMaxLength(Integer.parseInt(value));
                    case "fragment" -> factory.setFragment(true);
                    case "comments" -> fidelity.setFidelity(FidelityOptions.FEATURE_COMMENT, true);
                    case "pis" -> fidelity.setFidelity(FidelityOptions.FEATURE_PI, true);
                    case "dtd" -> fidelity.setFidelity(FidelityOptions.FEATURE_DTD, true);
                    case "prefixes" -> fidelity.setFidelity(FidelityOptions.FEATURE_PREFIX, true);
                    case "lexical" -> fidelity.setFidelity(FidelityOptions.FEATURE_LEXICAL_VALUE, true);
                    case "represent" -> {
                        int at = value.lastIndexOf('=');
                        types.add(name(value.substring(0, at)));
                        representations.add(new QName("http://www.w3.org/2009/exi", value.substring(at + 1)));
                    }
                    case "contained" -> {
                        fidelity.setFidelity(FidelityOptions.FEATURE_SC, true);
                        if (!value.isEmpty()) contained.add(name(value));
                    }
                    case "header" -> factory.getEncodingOptions().setOption(EncodingOptions.INCLUDE_OPTIONS);
                    case "cookie" -> factory.getEncodingOptions().setOption(EncodingOptions.INCLUDE_COOKIE);
                    case "schemaId" -> {
                        factory.getEncodingOptions().setOption(EncodingOptions.INCLUDE_SCHEMA_ID);
                        if (!value.isEmpty()) grammars.setSchemaId(value);
                    }
                    default -> throw new IllegalArgumentException(word);
                }
            }
            if (!types.isEmpty()) {
                factory.setDatatypeRepresentationMap(types.toArray(new QName[0]), representations.toArray(new QName[0]));
            }
            if (!contained.isEmpty()) factory.setSelfContainedElements(contained.toArray(new QName[0]));
            var out = new ByteArrayOutputStream();
            var exi = new EXIResult(factory);
            exi.setOutputStream(out);
            var parser = SAXParserFactory.newInstance();
            parser.setNamespaceAware(true);
            var reader = parser.newSAXParser().getXMLReader();
            reader.setContentHandler(exi.getHandler());
            reader.setProperty("http://xml.org/sax/properties/lexical-handler", exi.getLexicalHandler());
            reader.setEntityResolver((a, b) -> new InputSource(new StringReader("")));
            reader.parse(new InputSource(new StringReader(document)));
            return HexFormat.of().formatHex(out.toByteArray());
        } catch (Exception e) {
            return "error: " + e.toString().replace('\n', ' ').replace('\t', ' ');
        }
    }

    public static void main(String[] args) throws Exception {
        var tests = Path.of(args[0]);
        for (var options : Files.readAllLines(tests.resolve("options/sets.txt"))) {
            try (var files = Files.list(tests.resolve("general"))) {
                for (var file : files.filter(f -> f.toString().endsWith(".txt")).sorted().toList()) {
                    var name = file.getFileName().toString().replace(".txt", "");
                    int line = 0;
                    for (var document : Files.readAllLines(file)) {
                        System.out.println(options + "\t" + name + "\t" + ++line + "\t" + encode(grammars(tests, name), options, document));
                    }
                }
            }
        }
        int line = 0;
        for (var text : Files.readAllLines(tests.resolve("options/cases.txt"))) {
            line++;
            if (text.startsWith("#") || text.isEmpty()) continue;
            var parts = text.split(" \\| ", 3);
            System.out.println(parts[0] + "\t" + parts[1] + "\t" + line + "\t" + encode(grammars(tests, parts[1]), parts[0], parts[2]));
        }
    }
}
