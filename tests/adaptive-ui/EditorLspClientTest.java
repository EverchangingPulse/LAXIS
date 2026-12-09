package org.nativelisp.studio;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONObject;

/** Host-JVM fixture with Android-compatible org.json on the classpath. */
public final class EditorLspClientTest {
    private static final String URI="file:///laxis-workspace/project/src/main.lxs";
    private static final InetAddress LOOPBACK;
    private static int assertions;
    static {
        try{LOOPBACK=InetAddress.getByAddress(new byte[]{127,0,0,1});}
        catch(IOException failure){throw new AssertionError(failure);}
    }

    private static synchronized void check(boolean ok,String message){
        if(!ok)throw new AssertionError(message);
        ++assertions;
    }
    private static JSONObject obj(Object... fields)throws Exception{
        JSONObject obj=new JSONObject();
        for(int i=0;i<fields.length;i+=2)obj.put((String)fields[i],fields[i+1]);
        return obj;
    }
    private static JSONObject pos(int line,int character)throws Exception{
        return obj("line",line,"character",character);
    }
    private static JSONObject range(int line,int start,int end)throws Exception{
        return obj("start",pos(line,start),"end",pos(line,end));
    }
    private static JSONObject take(Socket socket)throws Exception{
        String raw=EditorLspWire.receive(socket.getInputStream());
        if(raw==null)throw new AssertionError("Unexpected client EOF");
        return new JSONObject(raw);
    }
    private static JSONObject method(Socket socket,String name)throws Exception{
        JSONObject message=take(socket);
        if(!name.equals(message.getString("method")))throw new AssertionError("Expected "+name);
        return message;
    }
    private static void send(Socket socket,JSONObject json)throws Exception{
        EditorLspWire.send(socket.getOutputStream(),json.toString());
    }
    private static void reply(Socket socket,JSONObject request,Object value)throws Exception{
        send(socket,obj("jsonrpc","2.0","id",request.get("id"),"result",value));
    }
    private static void handshake(Socket socket,String encoding,int sync)throws Exception{
        JSONObject init=method(socket,"initialize");
        JSONObject params=init.getJSONObject("params");
        check(params.isNull("rootUri")&&!params.has("workspaceFolders")&&!params.has("textDocument"),
            "handshake must share neither a document nor a workspace");
        reply(socket,init,obj("capabilities",obj("positionEncoding",encoding,
            "textDocumentSync",obj("change",sync,"openClose",true),
            "completionProvider",obj(),"definitionProvider",true,"referencesProvider",true)));
        if("utf-16".equals(encoding))method(socket,"initialized");
    }
    private static void diagnostic(Socket socket,String uri,Object version,String text)throws Exception{
        JSONObject params=obj("uri",uri,"diagnostics",new JSONArray().put(
            obj("range",range(1,1,3),"severity",2,"message",text)));
        if(version!=null)params.put("version",version);
        send(socket,obj("jsonrpc","2.0","method","textDocument/publishDiagnostics","params",params));
    }

    @FunctionalInterface interface Scenario {void run(Socket socket)throws Exception;}
    @FunctionalInterface interface Block {void run()throws Exception;}
    private static final class Peer implements AutoCloseable {
        final ServerSocket server;
        final Thread thread;
        final AtomicReference<Throwable> failed=new AtomicReference<>();
        Peer(Scenario body)throws Exception{
            server=new ServerSocket(0,1,LOOPBACK);
            thread=new Thread(()->{
                try(Socket socket=server.accept()){
                    socket.setSoTimeout(3500);
                    body.run(socket);
                }catch(Throwable failure){failed.set(failure);}
            },"laxis-local-test-fixture");
            thread.setDaemon(true);thread.start();
        }
        int port(){return server.getLocalPort();}
        @Override public void close()throws Exception{
            server.close();thread.join(5000);
            if(thread.isAlive())throw new AssertionError("Test peer did not stop");
            if(failed.get()!=null)throw new AssertionError("Test peer failed",failed.get());
        }
    }

    private static void reject(Block call)throws Exception{
        try{call.run();}
        catch(IOException expected){++assertions;return;}
        throw new AssertionError("Unsafe LSP input was accepted");
    }

    private static void wireChecks()throws Exception{
        ByteArrayOutputStream wire=new ByteArrayOutputStream();
        EditorLspWire.send(wire,"{\"value\":\"😀字\"}");
        EditorLspWire.send(wire,"{}");
        InputStream input=new ByteArrayInputStream(wire.toByteArray());
        check("{\"value\":\"😀字\"}".equals(EditorLspWire.receive(input)),"UTF-8 byte length was not used");
        check("{}".equals(EditorLspWire.receive(input))&&EditorLspWire.receive(input)==null,
            "Sequential messages were not framed independently");
        for(String invalid:Arrays.asList("Content-Length: 2\n\n{}",
            "Content-Length: 2\r\ncontent-length: 2\r\n\r\n{}",
            "Content-Length: 1048577\r\n\r\n","Content-Length: 3\r\n\r\n{}",
            "Content-Length: 2\r\nContent-Type: application/json; charset=utf16\r\n\r\n{}",
            "Content-Length: 4\r\n\r\n{}{}","Content-Length: 2\r\n\r\n[]"))
            reject(()->EditorLspWire.receive(new ByteArrayInputStream(invalid.getBytes(StandardCharsets.US_ASCII))));
        byte[] head="Content-Length: 9\r\n\r\n{\"k\":\"".getBytes(StandardCharsets.US_ASCII);
        ByteArrayOutputStream broken=new ByteArrayOutputStream();broken.write(head);
        broken.write(255);broken.write('"');broken.write('}');
        reject(()->EditorLspWire.receive(new ByteArrayInputStream(broken.toByteArray())));
        char[] nested=new char[130];Arrays.fill(nested,0,65,'[');Arrays.fill(nested,65,130,']');
        ByteArrayOutputStream tooDeep=new ByteArrayOutputStream();
        EditorLspWire.send(tooDeep,"{\"x\":"+new String(nested)+"}");
        reject(()->EditorLspWire.receive(new ByteArrayInputStream(tooDeep.toByteArray())));

        String source="😀\r\n(su)";
        check(EditorLspWire.position(source,2).line==0&&EditorLspWire.position(source,3).character==2,
            "CRLF positions should normalize to the original line end");
        check(EditorLspWire.position(source,7).line==1&&EditorLspWire.position(source,7).character==3,
            "UTF-16 request position is wrong");
        check(EditorLspWire.offset(source,1,3)==7&&EditorLspWire.offset(source,0,99)==2,
            "UTF-16 received coordinate or end-of-line saturation is wrong");
        reject(()->EditorLspWire.position(source,1));
        reject(()->EditorLspWire.offset(source,0,1));
    }

    private static void roundTrip()throws Exception{
        final List<String> notices=Collections.synchronizedList(new ArrayList<>());
        final CountDownLatch sentInit=new CountDownLatch(1),noticesReady=new CountDownLatch(2);
        try(Peer server=new Peer(socket->{
            handshake(socket,"utf-16",2);sentInit.countDown();
            JSONObject open=method(socket,"textDocument/didOpen").getJSONObject("params").getJSONObject("textDocument");
            check(open.getInt("version")==1&&URI.equals(open.getString("uri"))&&"😀\r\n(su)".equals(open.getString("text")),
                "First approved snapshot was not sent exactly once");
            diagnostic(socket,"file:///not-approved.lxs",1,"foreign document");
            diagnostic(socket,URI,0,"obsolete version");
            diagnostic(socket,URI,1,"first");
            JSONObject completions=method(socket,"textDocument/completion");
            check(completions.getJSONObject("params").getJSONObject("position").getInt("character")==3,
                "Request omitted the proper LSP position");
            JSONArray proposals=new JSONArray()
                .put(obj("label","sum","kind",3))
                .put(obj("label","alias","insertText","sum-number","insertTextFormat",1))
                .put(obj("label","replacement","textEdit",obj("range",range(1,1,3),"newText","sum-all")))
                .put(obj("label","snippet","insertTextFormat",2))
                .put(obj("label","command", "command",obj("command","run")))
                .put(obj("label","extra", "additionalTextEdits",new JSONArray().put(obj())))
                .put(obj("label","invalid range", "textEdit",obj("range",range(1,1,99),"newText","bad")))
                .put(obj("label","insert-replace", "textEdit",obj("insert",range(1,1,3),
                         "replace",range(1,1,4),"newText","bad")));
            reply(socket,completions,obj("isIncomplete",false,"items",proposals));
            JSONObject definition=method(socket,"textDocument/definition");
            send(socket,obj("jsonrpc","2.0","id","evil-server","method","workspace/applyEdit",
                "params",obj("edit",obj())));
            JSONObject rejected=take(socket);
            check("evil-server".equals(rejected.getString("id"))&&rejected.getJSONObject("error").getInt("code")==-32601,
                "A server-originated mutation request was accepted");
            reply(socket,definition,new JSONArray()
                .put(obj("uri","file:///different.lxs","range",range(1,1,3)))
                .put(obj("targetUri",URI,"targetSelectionRange",range(1,1,3))));
            JSONObject references=method(socket,"textDocument/references");
            check(references.getJSONObject("params").getJSONObject("context").getBoolean("includeDeclaration"),
                "Reference-declaration context was lost");
            reply(socket,references,new JSONArray().put(obj("uri",URI,"range",range(1,1,3))));
            JSONObject change=method(socket,"textDocument/didChange").getJSONObject("params");
            JSONObject edit=change.getJSONArray("contentChanges").getJSONObject(0);
            check(change.getJSONObject("textDocument").getInt("version")==2&&
                "(sum)".equals(edit.getString("text"))&&edit.getJSONObject("range")
                .getJSONObject("end").getInt("character")==4,"Wrong full-span incremental replacement");
            diagnostic(socket,URI,1,"obsolete version");
            diagnostic(socket,URI,null,"ambiguous version");
            send(socket,obj("jsonrpc","2.0","method","textDocument/publishDiagnostics","params",
                obj("uri",URI,"version",2,"diagnostics",new JSONArray().put(
                    obj("range",range(0,1,4),"severity",1,"message","second")))));
            method(socket,"textDocument/didClose");
            reply(socket,method(socket,"shutdown"),JSONObject.NULL);
            method(socket,"exit");
        })){
            EditorLspClient client=EditorLspClient.connect(server.port(),URI,(uri,version,rows)->{
                JSONObject first=rows.optJSONObject(0);
                if(first!=null){notices.add(version+":"+first.optString("message"));noticesReady.countDown();}
            });
            try{
                check(sentInit.await(2,TimeUnit.SECONDS)&&client.currentVersion()==0,
                    "Connection must not publish unsupplied source");
                check(client.update("😀\r\n(su)")==1&&client.update("😀\r\n(su)")==1,
                    "Full document versions must be independent of duplicate updates");
                JSONArray completion=client.completion(7);
                check(completion.length()==3,"Unsafe completion escaped filtering");
                JSONObject standard=completion.getJSONObject(0).getJSONObject("textEdit");
                check("sum".equals(standard.getString("newText"))&&standard.getJSONObject("range")
                    .getJSONObject("start").getInt("character")==1,
                    "Label-only completion did not replace the ordinary word prefix");
                check("sum-number".equals(completion.getJSONObject(1).getJSONObject("textEdit").getString("newText")),
                    "Valid plain insertText was not preserved");
                check("sum-all".equals(completion.getJSONObject(2).getJSONObject("textEdit").getString("newText")),
                    "Exact server textEdit was not preserved");
                final JSONArray found=client.definition(7);
                check(found.length()==1&&URI.equals(found.getJSONObject(0).getString("uri")),
                    "Foreign location was accepted or LocationLink unsupported");
                check(client.references(7,true).length()==1,"Pinned references were lost");
                check(client.update("(sum)")==2,"The second edited revision did not advance");
                check(noticesReady.await(2,TimeUnit.SECONDS)&&notices.equals(Arrays.asList("1:first","2:second")),
                    "Diagnostics with wrong source or stale/ambiguous version escaped filtering");
            }finally{client.close();}
            check(client.currentVersion()==0,"Closing did not forget the snapshot");
        }
    }

    private static void unsupportedEncoding()throws Exception{
        try(Peer server=new Peer(socket->{
            handshake(socket,"utf-8",1);
            check(EditorLspWire.receive(socket.getInputStream())==null,
                "Unsupported negotiation should close before using the editor buffer");
        })){
            reject(()->EditorLspClient.connect(server.port(),URI,(u,v,d)->{}));
        }
        reject(()->EditorLspClient.connect(1,"http://127.0.0.1/source",(u,v,d)->{}));
        reject(()->EditorLspClient.connect(-1,URI,(u,v,d)->{}));
    }

    private static void disconnectPending()throws Exception{
        CountDownLatch waiting=new CountDownLatch(1);
        try(Peer server=new Peer(socket->{
            handshake(socket,"utf-16",1);
            method(socket,"textDocument/didOpen");
            method(socket,"textDocument/definition");
            waiting.countDown();
            check(EditorLspWire.receive(socket.getInputStream())==null,"Immediate disconnect kept a socket open");
        })){
            EditorLspClient client=EditorLspClient.connect(server.port(),URI,(u,v,d)->{});
            client.update("(hello)");
            AtomicReference<Exception> terminated=new AtomicReference<>();
            Thread work=new Thread(()->{
                try{client.definition(2);}catch(Exception failure){terminated.set(failure);}
            });
            work.start();
            check(waiting.await(2,TimeUnit.SECONDS),"No pending definition query");
            client.disconnect();
            work.join(1500);
            check(!work.isAlive()&&terminated.get() instanceof IOException,
                "Disconnect did not release a pending blocked request");
        }
    }

    /** Optional interoperability with a loopback bridge to the actual desktop server. */
    private static void actualServer(int port)throws Exception{
        CountDownLatch syntaxError=new CountDownLatch(1);
        EditorLspClient client=EditorLspClient.connect(port,URI,(u,version,rows)->{
            if(version!=2)return;
            for(int i=0;i<rows.length();i++){
                JSONObject row=rows.optJSONObject(i);
                if(row!=null&&row.optInt("severity")==1&&row.optString("message").contains("delimiter"))
                    syntaxError.countDown();
            }
        });
        String text="(defn double (x) (+ x x))\r\n(do \"😀\" (double 4))";
        try{
            check(client.update(text)==1,"Actual server did not receive the initial revision");
            int word=text.lastIndexOf("double")+3;
            JSONArray definitions=client.definition(word);
            check(definitions.length()==1&&definitions.getJSONObject(0).getJSONObject("range")
                .getJSONObject("start").getInt("character")==6,"Actual server definition was lost");
            check(client.references(word,true).length()==2,"Actual server references were lost");
            JSONArray completions=client.completion(word);
            boolean suggested=false;
            for(int i=0;i<completions.length();i++)
                suggested|="double".equals(completions.getJSONObject(i).getJSONObject("textEdit").getString("newText"));
            check(suggested,"Actual server completion lacked the plain prefix edit");
            check(client.update(text.substring(0,text.length()-1)+"]")==2&&
                syntaxError.await(2,TimeUnit.SECONDS),"Actual server did not push current syntax diagnostics");
        }finally{client.close();}
    }

    public static void main(String[] args)throws Exception{
        wireChecks();
        roundTrip();
        unsupportedEncoding();
        disconnectPending();
        if(args.length==1)actualServer(Integer.parseInt(args[0]));
        System.out.println("PASS: "+assertions+" checked loopback LSP client assertions");
    }
}
