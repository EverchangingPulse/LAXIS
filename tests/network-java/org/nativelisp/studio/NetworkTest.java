package org.nativelisp.studio;
import com.sun.net.httpserver.*;
import javax.net.ssl.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.KeyStore;

public final class NetworkTest {
    static byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
    static String text(byte[] b){return new String(b,StandardCharsets.UTF_8);}
    static byte[][] request(String url)throws Exception{return NetworkTransport.request(new byte[][]{utf("GET"),utf(url),utf("")});}
    public static void main(String[] args)throws Exception{
        KeyStore ks=KeyStore.getInstance("PKCS12");try(java.io.InputStream in=Files.newInputStream(Paths.get(args[0]))){ks.load(in,"testpass".toCharArray());}
        KeyManagerFactory km=KeyManagerFactory.getInstance(KeyManagerFactory.getDefaultAlgorithm());km.init(ks,"testpass".toCharArray());
        TrustManagerFactory tm=TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm());tm.init(ks);
        SSLContext context=SSLContext.getInstance("TLS");context.init(km.getKeyManagers(),tm.getTrustManagers(),null);
        HttpsServer server=HttpsServer.create(new InetSocketAddress("127.0.0.1",0),0);server.setHttpsConfigurator(new HttpsConfigurator(context));
        server.createContext("/api",exchange->{byte[] payload=utf("secure fixture");exchange.sendResponseHeaders(200,payload.length);exchange.getResponseBody().write(payload);exchange.close();});server.start();int checks=0;
        try{
            int port=server.getAddress().getPort();String base="https://127.0.0.1:"+port+"/api";
            try{request(base);throw new AssertionError("untrusted TLS certificate accepted");}catch(SSLHandshakeException expected){checks++;}
            HttpsURLConnection.setDefaultSSLSocketFactory(context.getSocketFactory());
            byte[][] result=request(base);if(!text(result[0]).equals("200"))throw new AssertionError("HTTPS status");checks++;
            if(!text(result[1]).equals("secure fixture"))throw new AssertionError("HTTPS body");checks++;
            try{request("https://localhost:"+port+"/api");throw new AssertionError("wrong hostname accepted");}catch(SSLHandshakeException expected){checks++;}
            System.out.println(checks+" HTTPS trust and hostname checks passed");
        }finally{server.stop(0);}
    }
}
