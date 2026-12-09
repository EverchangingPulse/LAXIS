package org.nativelisp.app;

import android.util.JsonReader;
import android.util.JsonToken;
import java.io.IOException;
import java.io.StringReader;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.regex.Pattern;

/** Data-only snapshot from the small standalone LAXIS renderer. */
final class StandaloneModel {
    static final int MAX_SOURCE_BYTES = 256 * 1024;
    private static final int MAX_REPLY_BYTES = 512 * 1024;
    private static final int MAX_NODES = 512, MAX_DEPTH = 16, MAX_TEXT = 4096;
    private static final Pattern EVENT = Pattern.compile("[a-z][a-z0-9-]{0,63}");

    enum Kind { COLUMN, LABEL, BUTTON }

    static final class Node {
        final Kind kind;
        final String text, event, argument;
        final List<Node> children;
        Node(Kind kind, String text, String event, String argument, List<Node> children) {
            this.kind = kind;
            this.text = text;
            this.event = event;
            this.argument = argument;
            this.children = children;
        }
    }

    final Node root;
    final byte[] state;
    private StandaloneModel(Node root, byte[] state) {
        this.root = root;
        this.state = state;
    }

    static StandaloneModel decode(byte[] reply) throws IOException {
        if (reply == null || reply.length == 0 || reply.length > MAX_REPLY_BYTES)
            throw new IOException("The app did not return a valid screen.");
        String encoded;
        try {
            encoded = StandardCharsets.UTF_8.newDecoder()
                .onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)
                .decode(ByteBuffer.wrap(reply)).toString();
        } catch (CharacterCodingException invalid) {
            throw new IOException("The app returned invalid UTF-8.", invalid);
        }
        try (JsonReader json = new JsonReader(new StringReader(encoded))) {
            json.setLenient(false);
            expect(json, JsonToken.BEGIN_ARRAY);
            json.beginArray();
            expect(json, JsonToken.BOOLEAN);
            if (!json.nextBoolean()) {
                String error = string(json, MAX_TEXT);
                json.endArray();
                expect(json, JsonToken.END_DOCUMENT);
                throw new IOException(error.isEmpty() ? "The LAXIS app rejected this request." : error);
            }
            Node root = node(json, 0, new int[1]);
            byte[] state = bytes(string(json, StandaloneStateStore.MAX_STATE_BYTES),
                                 StandaloneStateStore.MAX_STATE_BYTES);
            if (state.length == 0) throw new IOException("The app did not return a serializable state.");
            json.endArray();
            expect(json, JsonToken.END_DOCUMENT);
            return new StandaloneModel(root, state);
        } catch (IllegalStateException invalid) {
            throw new IOException("The app returned a malformed screen or state.", invalid);
        }
    }

    private static Node node(JsonReader json, int depth, int[] count) throws IOException {
        if (depth >= MAX_DEPTH || ++count[0] > MAX_NODES)
            throw new IOException("This screen exceeds the standalone view limit.");
        expect(json, JsonToken.BEGIN_ARRAY);
        json.beginArray();
        String kind = string(json, 16);
        Node result;
        switch (kind) {
            case "column": {
                expect(json, JsonToken.BEGIN_ARRAY);
                json.beginArray();
                List<Node> children = new ArrayList<>();
                while (json.hasNext()) children.add(node(json, depth + 1, count));
                json.endArray();
                result = new Node(Kind.COLUMN, "", "", "", Collections.unmodifiableList(children));
                break;
            }
            case "label":
                result = new Node(Kind.LABEL, string(json, MAX_TEXT), "", "", Collections.emptyList());
                break;
            case "button": {
                String caption = string(json, MAX_TEXT);
                String event = string(json, 64);
                String argument = string(json, MAX_TEXT);
                if (caption.trim().isEmpty() || !EVENT.matcher(event).matches() || event.equals("init"))
                    throw new IOException("The app returned an inaccessible button or invalid action.");
                result = new Node(Kind.BUTTON, caption, event, argument, Collections.emptyList());
                break;
            }
            default:
                throw new IOException("Unsupported standalone view kind: " + kind);
        }
        json.endArray();
        return result;
    }

    private static void expect(JsonReader json, JsonToken token) throws IOException {
        if (json.peek() != token) throw new IOException("The app returned a malformed screen or state.");
    }

    private static String string(JsonReader json, int limit) throws IOException {
        expect(json, JsonToken.STRING); // JsonReader otherwise coerces numbers to strings.
        String result = json.nextString();
        bytes(result, limit);
        return result;
    }

    static byte[] bytes(String value, int limit) throws IOException {
        if (value.length() > limit) throw new IOException("The app returned oversized text.");
        if (value.indexOf((char)0) >= 0) throw new IOException("The app returned invalid text.");
        try {
            ByteBuffer encoded = StandardCharsets.UTF_8.newEncoder()
                .onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)
                .encode(CharBuffer.wrap(value));
            if (encoded.remaining() > limit) throw new IOException("The app returned oversized text.");
            byte[] out = new byte[encoded.remaining()];
            encoded.get(out);
            return out;
        } catch (CharacterCodingException invalid) {
            throw new IOException("The app returned invalid Unicode.", invalid);
        }
    }
}
