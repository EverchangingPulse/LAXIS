package org.nativelisp.studio;

import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

public final class NetworkTransport {
    private static final int LIMIT = 1024 * 1024;
    private static byte[] utf(String value) { return value.getBytes(StandardCharsets.UTF_8); }
    private static String text(byte[] value) { return new String(value, StandardCharsets.UTF_8); }
    public static byte[][] request(byte[][] args) throws IOException {
        if (args.length < 3 || (args.length - 3) % 2 != 0 || args.length > 67) throw new IOException("invalid request arguments");
        String method = text(args[0]);
        if (!Arrays.asList("GET", "POST", "PUT", "DELETE", "HEAD", "OPTIONS").contains(method)) throw new IOException("unsupported HTTP method");
        URL url = new URL(text(args[1]));
        if (!(url.getProtocol().equals("http") || url.getProtocol().equals("https")) || url.getUserInfo() != null || url.getHost().isEmpty()) throw new IOException("HTTP/HTTPS URL required; userinfo prohibited");
        if (args[2].length > LIMIT) throw new IOException("request too large");
        if (args[2].length > 0 && !Arrays.asList("POST", "PUT").contains(method)) throw new IOException("body requires POST or PUT");
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();
        try {
            conn.setInstanceFollowRedirects(false);
            conn.setConnectTimeout(10000); conn.setReadTimeout(10000); conn.setRequestMethod(method);
            for (int i = 3; i < args.length; i += 2) {
                String key = text(args[i]), value = text(args[i+1]);
                if (!key.matches("[A-Za-z0-9!#$%&'*+.^_`|~-]+") || value.contains("\r") || value.contains("\n") || Arrays.asList("host","content-length","transfer-encoding","connection").contains(key.toLowerCase(Locale.ROOT))) throw new IOException("invalid request header");
                conn.setRequestProperty(key, value);
            }
            if (method.equals("POST") || method.equals("PUT")) {
                conn.setDoOutput(true); conn.setFixedLengthStreamingMode(args[2].length);
                try (OutputStream out = conn.getOutputStream()) { out.write(args[2]); }
            }
            int status = conn.getResponseCode();
            InputStream response = status >= 400 ? conn.getErrorStream() : conn.getInputStream();
            ByteArrayOutputStream body = new ByteArrayOutputStream();
            if (response != null) try (InputStream in = response) { byte[] chunk = new byte[8192]; int n; while ((n = in.read(chunk)) != -1) { if (body.size()+n > LIMIT) throw new IOException("response too large"); body.write(chunk, 0, n); } }
            byte[] payload=body.toByteArray();
            StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(payload));
            return new byte[][]{utf(Integer.toString(status)), payload};
        } finally { conn.disconnect(); }
    }
}
