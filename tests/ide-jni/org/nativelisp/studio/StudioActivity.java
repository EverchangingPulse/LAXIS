package org.nativelisp.studio;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
public final class StudioActivity {
    static { System.loadLibrary("lisp_studio_ide"); }
    public static byte[][] networkRequest(byte[][] args)throws java.io.IOException{return NetworkTransport.request(args);}
    private static int deviceRequests;
    public static byte[] deviceRequest(byte[] args){
        deviceRequests++;
        String request=new String(args,StandardCharsets.UTF_8);
        if(request.equals("[\"capabilities\"]"))return utf("(true ((\"torch\" \"disabled\" \"mock\") (\"accelerometer\" \"available\" \"mock\")))");
        if(request.equals("[\"accelerometer\"]"))return utf("(true (1.0 2.0 3.0 1000))");
        if(request.startsWith("[\"torch\","))return utf("(false \"camera: disabled\")");
        return utf("(false \"Unsupported test device operation\")");
    }
    static native byte[] nativeRequest(byte[] root,byte[] program,byte[] event,byte[] arg,byte[] buffer);
    static byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
    public static void main(String[] args)throws Exception{
        Path root=Files.createTempDirectory("lisp-ide-jni");String program=Files.readString(Path.of(args[0]));int checks=0;
        String init=new String(nativeRequest(utf(root.toString()),utf(program),utf("init"),utf(""),utf("")),StandardCharsets.UTF_8);
        if(!init.startsWith("[true,[true,")||!init.contains("src/main.lisp"))throw new AssertionError(init);checks++;
        if(!init.contains("\"compact\"")||!init.contains("\"navigation\""))throw new AssertionError("Startup did not activate compact layout: "+init);checks++;
        if(!init.contains("IDE 0.23.9 | compact")||init.contains("\"lisp-keys\""))throw new AssertionError("Legacy protocol startup: "+init);checks++;
        String initialSource=Files.readString(root.resolve("src/main.lisp"));
        String resized=new String(nativeRequest(utf(""),utf(""),utf("window-layout"),utf("(900 600)"),utf(initialSource)),StandardCharsets.UTF_8);
        if(!resized.contains("\"expanded\"")||!resized.contains("activity-rail"))throw new AssertionError(resized);checks++;
        String code="(print \"héllo λ 😀\")";
        String run=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf(code)),StandardCharsets.UTF_8);
        if(!run.startsWith("[true,")||!run.contains("héllo λ 😀"))throw new AssertionError(run);checks++;
        if(!Files.readString(root.resolve("src/main.lisp")).equals(code))throw new AssertionError("UTF-8 persistence");checks++;
        String deviceCode="(load \"src/lib/device.lisp\") (assert-equal \"disabled\" (device-capability-status \"torch\")) (assert-equal true (device-available? \"accelerometer\")) (assert-equal (list 1.0 2.0 3.0 1000) (device-accelerometer))";
        String deviceRun=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf(deviceCode)),StandardCharsets.UTF_8);
        if(!deviceRun.contains("Run succeeded")||deviceRequests!=3)throw new AssertionError(deviceRun);checks+=3;
        String denied=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf("(device-call \"torch\" true)")),StandardCharsets.UTF_8);
        if(!denied.contains("camera: disabled")||deviceRequests!=4)throw new AssertionError(denied);checks++;
        String fail=new String(nativeRequest(utf(""),utf(""),utf("new"),utf("../out.lisp"),utf(code)),StandardCharsets.UTF_8);
        if(!fail.startsWith("[false,"))throw new AssertionError(fail);checks++;
        com.sun.net.httpserver.HttpServer server=com.sun.net.httpserver.HttpServer.create(new java.net.InetSocketAddress("127.0.0.1",0),0);
        server.createContext("/api",exchange->{byte[] payload=exchange.getRequestMethod().equals("POST")?exchange.getRequestBody().readAllBytes():utf("{\"ok\":true}");exchange.sendResponseHeaders(200,payload.length);exchange.getResponseBody().write(payload);exchange.close();});
        server.createContext("/missing",exchange->{byte[] payload=utf("missing");exchange.sendResponseHeaders(404,payload.length);exchange.getResponseBody().write(payload);exchange.close();});
        server.createContext("/redirect",exchange->{exchange.getResponseHeaders().add("Location","/api");exchange.sendResponseHeaders(302,-1);exchange.close();});
        server.start();try{
            String base="http://127.0.0.1:"+server.getAddress().getPort();
            String get="(load \"src/lib/http.lisp\") (assert-equal 200 (http-status (http-get \""+base+"/api\"))) (assert-equal \"{\\\"ok\\\":true}\" (http-body (http-get \""+base+"/api\")))";
            String reply=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf(get)),StandardCharsets.UTF_8);if(!reply.contains("Run succeeded"))throw new AssertionError(reply);checks+=2;
            String post="(load \"src/lib/http.lisp\") (assert-equal \"héllo 😀\" (http-body (http-post \""+base+"/api\" '((\"Content-Type\" \"text/plain\")) \"héllo 😀\")))";
            reply=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf(post)),StandardCharsets.UTF_8);if(!reply.contains("Run succeeded"))throw new AssertionError(reply);checks++;
            String status="(load \"src/lib/http.lisp\") (assert-equal 404 (http-status (http-get \""+base+"/missing\"))) (assert-equal 302 (http-status (http-get \""+base+"/redirect\")))";
            reply=new String(nativeRequest(utf(""),utf(""),utf("run"),utf(""),utf(status)),StandardCharsets.UTF_8);if(!reply.contains("Run succeeded"))throw new AssertionError(reply);checks+=2;
        }finally{server.stop(0);}
        try(var stream=Files.walk(root)){for(Path p:stream.sorted(java.util.Comparator.reverseOrder()).toList())Files.delete(p);}
        System.out.println(checks+" IDE JNI checks passed");
    }
}
