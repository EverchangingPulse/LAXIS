package org.nativelisp.studio;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.IOException;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Proxy;
import java.net.Socket;
import java.net.URI;
import java.net.URISyntaxException;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.CancellationException;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.Future;
import java.util.concurrent.RejectedExecutionException;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * One explicitly approved document on one user-launched IPv4 loopback LSP
 * server. Does not launch services, inspect files, share a workspace root,
 * apply edits, or handle server commands. Construction and requests block
 * with a timeout: call on a worker other than the diagnostics callback.
 */
final class EditorLspClient implements AutoCloseable {
    private static final int CONNECT_MS=2500, IO_MS=4000, CLOSE_MS=1200;
    private static final int MAX_SOURCE=65536,MAX_ITEM=4096,MAX_ITEMS=200,MAX_PENDING=8;

    interface Listener {
        /** Called on the socket reader thread. Compare version again on the UI thread. */
        void diagnostics(String uri,int version,JSONArray diagnostics);
        /** May be called on either the reader or the requesting worker, never with source content. */
        default void disconnected(IOException failure) {}
    }

    private static final class Snapshot {
        final String source;
        final int version;
        Snapshot(String source,int version){this.source=source;this.version=version;}
    }

    private final Socket socket;
    private final BufferedInputStream input;
    private final BufferedOutputStream output;
    private final String uri;
    private final Listener listener;
    private final Thread reader;
    private final ThreadPoolExecutor writer;
    private final ConcurrentHashMap<Integer,CompletableFuture<Object>> waiting=new ConcurrentHashMap<>();
    private final AtomicInteger nextId=new AtomicInteger(1);
    private final AtomicBoolean closed=new AtomicBoolean(),closing=new AtomicBoolean();
    private final Object operations=new Object();
    private volatile Snapshot current;
    // Set on the connecting worker before the new client can be shared.
    private boolean incremental,completionEnabled,definitionEnabled,referencesEnabled,closeNotifications;

    private EditorLspClient(Socket socket,String uri,Listener listener) throws IOException {
        this.socket=socket; this.uri=uri; this.listener=listener;
        input=new BufferedInputStream(socket.getInputStream());
        output=new BufferedOutputStream(socket.getOutputStream());
        writer=new ThreadPoolExecutor(1,1,0,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<>(MAX_PENDING),
            task->{Thread thread=new Thread(task,"laxis-lsp-write");thread.setDaemon(true);return thread;});
        reader=new Thread(this::readMessages,"laxis-lsp-read");
        reader.setDaemon(true);
        reader.start();
    }

    static EditorLspClient connect(int port,String uri,Listener listener) throws IOException {
        requireUri(uri);
        if(port<1||port>65535||listener==null)throw new IOException("A loopback port and diagnostics listener are required");
        Socket socket=new Socket(Proxy.NO_PROXY);
        EditorLspClient client=null;
        try{
            // No hostname, resolver, caller-supplied address or ProxySelector.
            InetAddress loopback=InetAddress.getByAddress(new byte[]{127,0,0,1});
            socket.connect(new InetSocketAddress(loopback,port),CONNECT_MS);
            socket.setTcpNoDelay(true);
            client=new EditorLspClient(socket,uri,listener);
            client.initialize();
            return client;
        }catch(IOException|RuntimeException failure){
            if(client!=null)client.disconnect();
            else try{socket.close();}catch(IOException ignored){}
            if(failure instanceof IOException)throw (IOException)failure;
            throw new IOException("Unable to open the local LSP connection",failure);
        }
    }

    private static void requireUri(String value) throws IOException {
        if(value==null||value.length()>2048||EditorLspWire.utf8(value).length>2048)
            throw new IOException("The LSP document URI is missing or too long");
        try{
            URI uri=new URI(value);
            String scheme=uri.getScheme(),authority=uri.getAuthority();
            if(uri.getRawFragment()!=null||uri.getRawQuery()!=null||
               (!"file".equals(scheme)&&!"untitled".equals(scheme))||
               ("file".equals(scheme)&&(uri.getPath()==null||!uri.getPath().startsWith("/")||
                authority!=null&&!"localhost".equals(authority)))||
               ("untitled".equals(scheme)&&(authority!=null||uri.getRawSchemeSpecificPart().isEmpty())))
                throw new IOException("Choose a local file: or untitled: document URI");
        }catch(URISyntaxException error){throw new IOException("Invalid document URI",error);}
    }

    private void initialize() throws IOException {
        JSONObject features=object("general",object("positionEncodings",new JSONArray().put("utf-16")),
            "textDocument",object("publishDiagnostics",object("versionSupport",true)));
        Object value=request("initialize",object("processId",JSONObject.NULL,"rootUri",JSONObject.NULL,
            "clientInfo",object("name","LAXIS Studio"),"capabilities",features),IO_MS);
        if(!(value instanceof JSONObject))throw new IOException("Invalid LSP initialize result");
        JSONObject caps=((JSONObject)value).optJSONObject("capabilities");
        if(caps==null)throw new IOException("LSP server did not advertise capabilities");
        if(!"utf-16".equals(caps.optString("positionEncoding","utf-16")))
            throw new IOException("The LSP server does not use UTF-16 positions");
        Object sync=caps.opt("textDocumentSync");
        Integer kind=sync instanceof JSONObject?integer(((JSONObject)sync).opt("change")):integer(sync);
        if(kind==null||(kind!=1&&kind!=2))
            throw new IOException("The server does not support document changes");
        closeNotifications=!(sync instanceof JSONObject)||((JSONObject)sync).optBoolean("openClose",false);
        if(!closeNotifications)
            throw new IOException("The server does not support opening the approved document");
        incremental=kind==2;
        completionEnabled=provider(caps,"completionProvider");
        definitionEnabled=provider(caps,"definitionProvider");
        referencesEnabled=provider(caps,"referencesProvider");
        notification("initialized",object(),IO_MS);
    }

    private static boolean provider(JSONObject caps,String name) {
        Object value=caps.opt(name);
        return Boolean.TRUE.equals(value)||value instanceof JSONObject;
    }

    int currentVersion(){Snapshot snapshot=current;return snapshot==null?0:snapshot.version;}
    String documentUri(){return uri;}

    /** Explicitly send this approved snapshot, never a background file read. */
    int update(String source) throws IOException {
        if(source==null||source.length()>MAX_SOURCE||EditorLspWire.utf8(source).length>MAX_SOURCE)
            throw new IOException("Local LSP accepts a source buffer of at most 64 KiB UTF-8");
        requireWorker();
        synchronized(operations){
            requireOpen();
            Snapshot previous=current;
            if(previous!=null&&previous.source.equals(source))return previous.version;
            if(previous!=null&&previous.version==Integer.MAX_VALUE)
                throw new IOException("Reconnect before editing another LSP revision");
            Snapshot updated=new Snapshot(source,previous==null?1:previous.version+1);
            final String method;
            final JSONObject params;
            if(previous==null){
                method="textDocument/didOpen";
                params=object("textDocument",object("uri",uri,"languageId","laxis",
                    "version",updated.version,"text",source));
            }else{
                method="textDocument/didChange";
                JSONObject edit=object("text",source);
                if(incremental){
                    // One ranged replace of the entire previous snapshot.
                    // Incremental-only servers still get their promised shape.
                    EditorLspWire.Position end=EditorLspWire.position(previous.source,previous.source.length());
                    edit=object("text",source,"range",object("start",object("line",0,"character",0),
                        "end",position(end)));
                }
                params=object("textDocument",object("uri",uri,"version",updated.version),
                    "contentChanges",new JSONArray().put(edit));
            }
            if(closed.get())throw new IOException("Local LSP connection is closed");
            current=updated; // publish revision before the server may answer
            if(closed.get()){
                current=null;
                throw new IOException("Local LSP connection is closed");
            }
            try{notification(method,params,IO_MS);}
            catch(IOException failure){
                terminate(failure);
                throw failure;
            }
            return updated.version;
        }
    }

    JSONArray completion(int utf16Offset) throws IOException {
        if(!completionEnabled)throw new IOException("The server does not offer completion");
        return query("textDocument/completion",utf16Offset,false);
    }

    JSONArray definition(int utf16Offset) throws IOException {
        if(!definitionEnabled)throw new IOException("The server does not offer definitions");
        return query("textDocument/definition",utf16Offset,false);
    }

    JSONArray references(int utf16Offset,boolean includeDeclaration) throws IOException {
        if(!referencesEnabled)throw new IOException("The server does not offer references");
        return query("textDocument/references",utf16Offset,includeDeclaration);
    }

    private JSONArray query(String method,int offset,boolean includeDeclaration) throws IOException {
        requireWorker();
        synchronized(operations){
            requireOpen();
            Snapshot expected=current;
            if(expected==null)throw new IOException("Send the approved editor snapshot first");
            JSONObject pos=position(EditorLspWire.position(expected.source,offset));
            JSONObject params=method.endsWith("/references")
                ?object("textDocument",object("uri",uri),"position",pos,
                        "context",object("includeDeclaration",includeDeclaration))
                :object("textDocument",object("uri",uri),"position",pos);
            Object result=request(method,params,IO_MS);
            if(current!=expected||closed.get()||closing.get())
                throw new IOException("Editor revision or LSP session changed");
            return method.endsWith("/completion")?completions(result,expected,offset):locations(result,expected);
        }
    }

    private JSONArray completions(Object value,Snapshot snapshot,int cursor) throws IOException {
        if(value==null||value==JSONObject.NULL)return new JSONArray();
        Object rows=value instanceof JSONObject?((JSONObject)value).opt("items"):value;
        if(!(rows instanceof JSONArray))throw new IOException("Invalid LSP completion result");
        // ItemDefaults can silently turn apparently plain suggestions into
        // snippets or a different replacement range. We do not advertise it.
        if(value instanceof JSONObject&&((JSONObject)value).has("itemDefaults"))return new JSONArray();
        JSONArray array=(JSONArray)rows,result=new JSONArray();
        for(int i=0;i<array.length()&&result.length()<MAX_ITEMS;i++){
            JSONObject row=array.optJSONObject(i);
            if(row==null||row.has("command")||row.has("additionalTextEdits")||
                row.has("textEditText")||row.has("insertTextMode"))continue;
            Integer format=integer(row.opt("insertTextFormat"));
            if(row.has("insertTextFormat")&&(format==null||format!=1))continue;
            String label=text(row.opt("label"),MAX_ITEM);
            if(label==null||label.isEmpty())continue;
            String detail=text(row.opt("detail"),MAX_ITEM);
            Integer kind=integer(row.opt("kind"));
            JSONObject cleanEdit=completionEdit(row,label,snapshot,cursor);
            if(cleanEdit==null)continue; // never fall back to label after rejecting a server edit
            JSONObject clean=object("label",label,"insertTextFormat",1,"textEdit",cleanEdit);
            try{
                if(detail!=null)clean.put("detail",detail);
                if(kind!=null&&kind>=1&&kind<=25)clean.put("kind",kind);
            }catch(JSONException error){throw new IOException("Invalid LSP completion item",error);}
            result.put(clean);
        }
        return result;
    }

    private JSONObject completionEdit(JSONObject row,String label,Snapshot snapshot,int cursor) throws IOException {
        String replacement;
        JSONObject range;
        if(row.has("textEdit")){
            JSONObject edit=row.optJSONObject("textEdit");
            if(edit==null||edit.has("insert")||edit.has("replace"))return null;
            replacement=text(edit.opt("newText"),MAX_ITEM);
            JSONObject raw=edit.optJSONObject("range");
            if(raw==null)return null;
            try{
                JSONObject rawStart=raw.optJSONObject("start"),rawEnd=raw.optJSONObject("end");
                int first=offset(rawStart,snapshot.source),last=offset(rawEnd,snapshot.source);
                EditorLspWire.Position a=EditorLspWire.position(snapshot.source,first);
                EditorLspWire.Position b=EditorLspWire.position(snapshot.source,last);
                if(first>cursor||last<cursor||a.line!=b.line||!samePosition(rawStart,a)||!samePosition(rawEnd,b))
                    return null;
                range=object("start",position(a),"end",position(b));
            }catch(IOException invalid){return null;}
        }else{
            replacement=row.has("insertText")?text(row.opt("insertText"),MAX_ITEM):label;
            int first=cursor;
            while(first>0&&!isWordDelimiter(snapshot.source.charAt(first-1)))--first;
            range=object("start",position(EditorLspWire.position(snapshot.source,first)),
                         "end",position(EditorLspWire.position(snapshot.source,cursor)));
        }
        if(replacement==null)return null;
        for(int i=0;i<replacement.length();i++){
            char ch=replacement.charAt(i);
            if(ch==127||ch<32&&ch!='\n'&&ch!='\r'&&ch!='\t')return null;
        }
        return object("range",range,"newText",replacement);
    }

    private static boolean samePosition(JSONObject raw,EditorLspWire.Position exact){
        return Integer.valueOf(exact.line).equals(integer(raw.opt("line")))&&
            Integer.valueOf(exact.character).equals(integer(raw.opt("character")));
    }

    private static boolean isWordDelimiter(char ch){
        return ch==' '||ch=='\t'||ch=='\r'||ch=='\n'||ch=='\f'||ch=='\u000b'||
            ch=='('||ch==')'||ch=='['||ch==']'||ch=='\''||ch=='`'||ch==','||ch=='"'||ch==';';
    }

    private JSONArray locations(Object value,Snapshot snapshot) throws IOException {
        if(value==null||value==JSONObject.NULL)return new JSONArray();
        JSONArray rows;
        if(value instanceof JSONObject)rows=new JSONArray().put(value);
        else if(value instanceof JSONArray)rows=(JSONArray)value;
        else throw new IOException("Invalid LSP location result");
        JSONArray result=new JSONArray();
        for(int i=0;i<rows.length()&&result.length()<MAX_ITEMS;i++){
            JSONObject row=rows.optJSONObject(i);
            if(row==null)continue;
            Object target=row.has("uri")?row.opt("uri"):row.opt("targetUri");
            if(!uri.equals(target))continue; // do not follow a filesystem or remote location
            JSONObject range=safeRange(row.optJSONObject(row.has("uri")?"range":"targetSelectionRange"),snapshot);
            if(range!=null)result.put(object("uri",uri,"range",range));
        }
        return result;
    }

    private JSONObject safeRange(JSONObject input,Snapshot snapshot) {
        if(input==null)return null;
        try{
            int start=offset(input.optJSONObject("start"),snapshot.source);
            int end=offset(input.optJSONObject("end"),snapshot.source);
            if(start>end)return null;
            return object("start",position(EditorLspWire.position(snapshot.source,start)),
                          "end",position(EditorLspWire.position(snapshot.source,end)));
        }catch(IOException invalid){return null;}
    }

    private void diagnostics(JSONObject params) throws IOException {
        Snapshot snapshot=current;
        if(snapshot==null||closed.get()||closing.get()||params==null||!uri.equals(params.opt("uri")))return;
        final Integer version=integer(params.opt("version"));
        if(version==null?(params.has("version")||snapshot.version!=1):version!=snapshot.version)return;
        JSONArray array=params.optJSONArray("diagnostics");
        if(array==null)return;
        JSONArray result=new JSONArray();
        for(int i=0;i<array.length()&&result.length()<MAX_ITEMS;i++){
            JSONObject row=array.optJSONObject(i);
            if(row==null)continue;
            String message=text(row.opt("message"),MAX_ITEM);
            JSONObject range=safeRange(row.optJSONObject("range"),snapshot);
            Integer severity=integer(row.opt("severity"));
            if(message!=null&&!message.isEmpty()&&range!=null)
                result.put(object("range",range,"message",message,"severity",
                    severity!=null&&severity>=1&&severity<=4?severity:3));
        }
        if(current==snapshot&&!closing.get()&&!closed.get()){
            try{listener.diagnostics(uri,snapshot.version,result);}
            catch(RuntimeException ignored){} // callback is not the transport
        }
    }

    private static int offset(JSONObject pos,String source) throws IOException {
        if(pos==null)throw new IOException("Missing LSP range position");
        Integer line=integer(pos.opt("line")),character=integer(pos.opt("character"));
        if(line==null||character==null)throw new IOException("Invalid LSP range position");
        return EditorLspWire.offset(source,line,character);
    }

    private static JSONObject position(EditorLspWire.Position pos) throws IOException {
        return object("line",pos.line,"character",pos.character);
    }

    private void readMessages() {
        try{
            while(!closed.get()){
                String frame=EditorLspWire.receive(input);
                if(frame==null)throw new IOException("The local LSP service disconnected");
                JSONObject message=new JSONObject(frame);
                if(!"2.0".equals(message.opt("jsonrpc")))throw new IOException("Invalid local LSP message");
                Object method=message.opt("method");
                if(method instanceof String){
                    if(message.has("id")) {
                        // Never accept server requests for files, edits, commands or settings.
                        Object id=message.opt("id");
                        if(integer(id)!=null||text(id,128)!=null)
                            write(object("jsonrpc","2.0","id",id,
                                "error",object("code",-32601,"message","Method not supported by this client")),IO_MS);
                    }else if("textDocument/publishDiagnostics".equals(method))
                        diagnostics(message.optJSONObject("params"));
                    continue;
                }
                Integer id=integer(message.opt("id"));
                if(id==null)continue;
                CompletableFuture<Object> future=waiting.remove(id);
                if(future==null)continue;
                if(message.has("error"))future.completeExceptionally(new IOException("The LSP server rejected the request"));
                else if(message.has("result"))future.complete(message.opt("result"));
                else future.completeExceptionally(new IOException("The LSP reply has no result"));
            }
        }catch(IOException|JSONException|RuntimeException failure){
            if(!closed.get())terminate(new IOException("Local LSP connection ended or returned malformed data"));
        }
    }

    private Object request(String method,JSONObject params,int timeout) throws IOException {
        requireWorker();
        if(closed.get()||waiting.size()>=MAX_PENDING)
            throw new IOException("The local LSP request cannot be queued");
        int id=nextId.getAndIncrement();
        if(id<=0)throw new IOException("Too many LSP requests; reconnect");
        CompletableFuture<Object> future=new CompletableFuture<>();
        waiting.put(id,future);
        try{
            JSONObject request=params==null?object("jsonrpc","2.0","id",id,"method",method):
                object("jsonrpc","2.0","id",id,"method",method,"params",params);
            write(request,timeout);
            return future.get(timeout,TimeUnit.MILLISECONDS);
        }catch(TimeoutException failure){
            IOException error=new IOException("The local LSP server did not answer in time");
            terminate(error);throw error;
        }catch(InterruptedException failure){
            Thread.currentThread().interrupt();
            IOException error=new IOException("The local LSP request was interrupted");
            terminate(error);throw error;
        }catch(ExecutionException failure){
            Throwable cause=failure.getCause();
            if(cause instanceof IOException)throw (IOException)cause;
            throw new IOException("The local LSP request failed",cause);
        }finally{waiting.remove(id);}
    }

    private void notification(String method,JSONObject params,int timeout) throws IOException {
        JSONObject message=params==null?object("jsonrpc","2.0","method",method):
            object("jsonrpc","2.0","method",method,"params",params);
        write(message,timeout);
    }

    private void write(JSONObject message,int timeout) throws IOException {
        if(closed.get())throw new IOException("The local LSP connection is closed");
        Future<?> sent;
        final String body=message.toString();
        try{sent=writer.submit(()->{EditorLspWire.send(output,body);return null;});}
        catch(RejectedExecutionException ended){throw new IOException("The local LSP connection is unavailable");}
        try{sent.get(timeout,TimeUnit.MILLISECONDS);}
        catch(InterruptedException failure){
            Thread.currentThread().interrupt();
            IOException error=new IOException("Local LSP write was interrupted");
            terminate(error);throw error;
        }catch(TimeoutException|ExecutionException|CancellationException failure){
            IOException error=new IOException("Local LSP message could not be sent");
            terminate(error);throw error;
        }
    }

    private void requireWorker() throws IOException {
        if(Thread.currentThread()==reader)throw new IOException("LSP callbacks cannot run blocking requests");
    }

    private void requireOpen() throws IOException {
        if(closed.get()||closing.get())throw new IOException("The local LSP connection is closed");
    }

    /** Graceful close on a worker. For synchronous UI teardown use disconnect(). */
    @Override public void close() {
        if(!closing.compareAndSet(false,true))return;
        if(Thread.currentThread()==reader){terminate(null);return;}
        synchronized(operations){
            try{
                if(closed.get())return;
                if(current!=null&&closeNotifications)
                    notification("textDocument/didClose",object("textDocument",object("uri",uri)),CLOSE_MS);
                if(!closed.get())request("shutdown",null,CLOSE_MS);
                if(!closed.get())notification("exit",null,CLOSE_MS);
            }catch(IOException ignored){}
            finally{terminate(null);}
        }
    }

    /** Immediately cancel I/O, forget the working snapshot, and never retry automatically. */
    void disconnect(){closing.set(true);terminate(null);}

    private void terminate(IOException failure) {
        if(!closed.compareAndSet(false,true))return;
        current=null;
        try{socket.close();}catch(IOException ignored){}
        for(Runnable queued:writer.shutdownNow())
            if(queued instanceof Future<?>)((Future<?>)queued).cancel(false);
        IOException signal=failure==null?new IOException("The local LSP connection is closed"):failure;
        for(CompletableFuture<Object> future:waiting.values())future.completeExceptionally(signal);
        waiting.clear();
        if(failure!=null&&!closing.get()){
            try{listener.disconnected(failure);}catch(RuntimeException ignored){}
        }
    }

    private static Integer integer(Object value) {
        if(value instanceof Integer)return (Integer)value;
        if(value instanceof Long&&((Long)value)>=Integer.MIN_VALUE&&((Long)value)<=Integer.MAX_VALUE)
            return ((Long)value).intValue();
        return null;
    }

    private static String text(Object value,int limit) {
        if(!(value instanceof String)||((String)value).length()>limit)return null;
        String text=(String)value;
        try{return EditorLspWire.utf8(text).length<=limit?text:null;}
        catch(IOException invalid){return null;}
    }

    private static JSONObject object(Object... fields) throws IOException {
        JSONObject result=new JSONObject();
        try{
            for(int i=0;i<fields.length;i+=2)result.put((String)fields[i],fields[i+1]);
        }catch(JSONException invalid){throw new IOException("Invalid local LSP JSON value",invalid);}
        return result;
    }
}
