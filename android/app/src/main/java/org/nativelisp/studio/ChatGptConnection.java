package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import org.json.*;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;
import javax.net.ssl.HttpsURLConnection;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicLong;

final class ChatGptConnection implements AutoCloseable {
    private interface Job { void run() throws Exception; }
    private static final String AUTH="https://auth.openai.com";
    private static final String API="https://api.openai.com/v1";
    private static final String TOKEN=AUTH+"/api/accounts/oauth/token";
    private static final String SCOPES="openid profile email offline_access resource.invoke chatgpt.tokens.use.direct";
    private static final String ALIAS="native-lisp-chatgpt-credential-v1";
    private static final int LIMIT=2*1024*1024;
    private final Activity activity;
    interface GitOperation { String run(String project,String repository,String form) throws Exception; }
    private final GitOperation gitOperation;
    interface ReloadOperation { String run(String operation) throws Exception; }
    private final ReloadOperation reloadOperation;
    private final TerminalSessions terminals;
    private final ChatEvents events = new ChatEvents();
    private String conversationScope = "";
    private final SharedPreferences journals;
    private final ChatJournalStore archive;
    static final int ARCHIVE_EXPORT_REQUEST=908;
    private String pendingArchiveScope="";
    private final SharedPreferences prefs;
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private final ScheduledExecutorService deadlines=Executors.newSingleThreadScheduledExecutor();
    private String mailboxKey="";
    private boolean mailboxOpen=false;
    private JSONArray mailbox=new JSONArray();
    private volatile ServerSocket listener;
    private volatile boolean closed=false;
    private volatile boolean cancelled=false;
    private volatile HttpsURLConnection activeResponse;
    private boolean inferActive=false;
    private boolean running=false;
    private long backgroundToken;
    private Set<String> offered=new HashSet<>();
    ChatGptConnection(Activity activity,ChatEvents.Observer observer,TerminalSessions terminals,GitOperation gitOperation,ReloadOperation reloadOperation) {
        this.activity=activity;this.terminals=terminals;this.gitOperation=gitOperation;this.reloadOperation=reloadOperation;events.subscribe(observer);
        prefs=activity.getSharedPreferences("chatgpt-private",Context.MODE_PRIVATE);
        journals=activity.getSharedPreferences("chatgpt-agent-memory",Context.MODE_PRIVATE);
        archive=new ChatJournalStore(activity.getNoBackupFilesDir());
    }
    boolean action(JSONArray action,List<Uri> selectedAttachments) throws JSONException {
        switch(action.getString(0)) {
            case "chat-status":
                if(!prefs.contains("credentials")){post("chat-status-result","Not connected. Sign in with your ChatGPT account.");offerLogin();}
                else {String memoryProject=action.optString(1, "");boolean memoryShell=action.optBoolean(2,false);start(()->{restoreMemory(memoryProject,memoryShell);models();});}break;
            case "chat-connect":offerLogin();break;
            case "chat-models":start(this::models);break;
            case "chat-goal-view":
                if(!running&&prefs.contains("credentials")){String p=action.optString(1,"");boolean sh=action.optBoolean(2,false);start(()->showGoal(conversationKey(p,sh,"current","")));}break;
            case "chat-fork":
                if(!running&&prefs.contains("credentials")){String p=action.optString(1,"");boolean sh=action.optBoolean(2,false);start(()->forkConversation(p,sh));}break;
            case "chat-diagnostics-view":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);start(()->showDiagnostics(conversationKey(selectedProject,selectedShell,"current","")));}break;
            case "chat-archive-export":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);start(()->offerArchiveExport(conversationKey(selectedProject,selectedShell,"current","")));}break;
            case "chat-stop":
                if(inferActive){cancelInference();post("chat-progress","Cancellation requested; assistant-owned shell interrupted. Detached child processes may survive.");}break;
            case "chat-clear":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);start(()->newConversation(selectedProject,selectedShell));}break;
            case "chat-history":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);start(()->conversationHistory(selectedProject,selectedShell));}break;
            case "chat-history-open":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);String id=action.getString(3);start(()->{
                    openConversation(selectedProject,selectedShell,id);
                });}break;
            case "chat-steer":
                String suggestion=action.getString(1);
                if(!offerMailbox(suggestion)){post("chat-steer-rejected","Steering not accepted: task is ending, not ready, or the suggestion exceeds the queue limit.");return false;}
                post("chat-steer-accepted",suggestion);return true;
            case "chat-memory-load":
                if(!running&&prefs.contains("credentials")){String selectedProject=action.optString(1,"");boolean selectedShell=action.optBoolean(2,false);start(()->restoreMemory(selectedProject,selectedShell));}break;
            case "chat-logout":
                if(running){post("chat-status-result","Wait for the current request or sign-in to finish.");return false;}
                prefs.edit().remove("credentials").apply();offered.clear();conversationScope="";historyPin=null;post("chat-status-result","Signed out locally. Manage or revoke the authorization from ChatGPT account settings.");break;
            case "chat-diagnostic":
                String diagnosticModel=action.getString(1), diagnosticProject=action.getString(2);
                if(running){post("chat-error","An account request is already in progress.");return false;}
                cancelled=false;inferActive=true;
                final boolean modelAvailable=offered.contains(diagnosticModel);
                start(()->{try{diagnose(diagnosticModel,diagnosticProject,modelAvailable);}finally{activity.runOnUiThread(()->inferActive=false);}});break;
            case "chat-send":
                String model=action.getString(1),question=action.getString(2),project=action.getString(3),path=action.getString(4);
                boolean shell=action.getBoolean(5);
                if(!(offered.contains(model)||("auto".equals(model)&&!offered.isEmpty()))){post("chat-error","Refresh and choose a model from your account catalog.");return false;}
                if(running){post("chat-error","An account request is already in progress. Try again when it finishes.");return false;}
                int budget=action.optInt(6,0);
                if(budget!=0&&(budget<10000||budget>500000)){post("chat-error","Invalid local task token budget.");return false;}
                String agentConfig=action.optString(7,""),agentId=action.optString(8,"assistant");
                if(agentConfig.getBytes(StandardCharsets.UTF_8).length>1024*1024){post("chat-error","Agent configuration too large");return false;}
                startInference(model,question,project,path,shell,budget,selectedAttachments,agentConfig,agentId,action.optString(9,""),action.optString(10,"balanced"));return true;
            default:throw new JSONException("Unknown ChatGPT action");
        }
        return true;
    }
    private static native byte[] nativeSavedGoal(byte[] checkpoint);
    private void showGoal(String scope)throws Exception {
        byte[] checkpoint=archive.readGoalCheckpoint(scope,journals.getString(scope,""));
        byte[] response=nativeSavedGoal(checkpoint);
        if(response==null)throw new IOException("Unable to read the saved goal. It may exceed this build's goal size limit, use an unsupported checkpoint version, or be damaged. Saved conversation data was not changed.");
        String goal=new String(response,StandardCharsets.UTF_8);
        activity.runOnUiThread(()->{if(!closed&&!activity.isDestroyed())new AlertDialog.Builder(activity).setTitle("Saved task goal").setMessage(goal).setPositiveButton("Close",null).show();});
    }
    private void showDiagnostics(String scope)throws IOException {
        String report=archive.diagnostic(scope);
        activity.runOnUiThread(()->{
            if(closed||activity.isDestroyed())return;
            new AlertDialog.Builder(activity).setTitle("Assistant diagnostics").setMessage(report)
                .setPositiveButton("Share",(dialog,which)->{
                    Intent share=new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT,report);
                    activity.startActivity(Intent.createChooser(share,"Share diagnostics"));
                }).setNegativeButton("Close",null).show();
        });
    }
    private void offerArchiveExport(String scope)throws IOException {
        if(archive.empty(scope))throw new SafeError("No archive recorded for this conversation");
        activity.runOnUiThread(()->{
            if(closed||activity.isDestroyed())return;
            new AlertDialog.Builder(activity).setTitle("Export conversation archive")
                .setMessage("The full archive may contain private messages, source files and tool results. Export only to a trusted destination.")
                .setNegativeButton("Cancel",null).setPositiveButton("Choose file",(dialog,which)->{
                    pendingArchiveScope=scope;
                    Intent save=new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                        .setType("text/plain").putExtra(Intent.EXTRA_TITLE,"LAXIS-conversation.lisp");
                    try{activity.startActivityForResult(save,ARCHIVE_EXPORT_REQUEST);}
                    catch(android.content.ActivityNotFoundException e){pendingArchiveScope="";post("chat-status-result","No document picker available.");}
                }).show();
        });
    }
    void archiveExportResult(int resultCode,Intent data){
        String scope=pendingArchiveScope;pendingArchiveScope="";
        if(resultCode!=Activity.RESULT_OK||data==null||data.getData()==null||scope.isEmpty())return;
        Uri destination=data.getData();
        start(()->{
            try(OutputStream out=activity.getContentResolver().openOutputStream(destination,"wt")){
                if(out==null)throw new IOException("Unable to open export destination");
                archive.exportArchive(scope,out);
            }
            post("chat-status-result","Conversation archive exported.");
        });
    }
    private void cancelInference() {
        cancelled=true;
        terminals.cancelOwner(this);
        HttpsURLConnection active=activeResponse;
        if(active!=null)new Thread(active::disconnect,"chat-cancel").start();
    }
    private String inferenceFailure(Exception error) {
        if(cancelled)return "Request cancelled. Existing edits remain applied.";
        if(error instanceof SafeError)return error.getMessage();
        if(error instanceof LispServices.RuntimeFailure){
            String detail=error.getMessage();
            if(detail!=null&&(detail.contains("Tool round limit reached")||detail.contains("Tool call limit reached")))
                return "Agent tool limit reached. Existing edits remain applied. Send a continuation to review and continue the task.";
            if(detail!=null&&detail.contains("Project context limit reached"))
                return "Agent context limit reached. Existing edits remain applied. Continue with a narrower task.";
            return "Local Lisp agent execution failed. This is not a confirmed network failure.";
        }
        if(error instanceof java.net.SocketTimeoutException)return "Network response timed out. Existing edits remain applied; continue when connected.";
        if(error instanceof javax.net.ssl.SSLException)return "Secure connection failed. Check connectivity before continuing.";
        if(error instanceof IOException)return "Network or local I/O interrupted the request. Existing edits remain applied; verify and continue.";
        return "Agent request failed ("+error.getClass().getSimpleName()+"). Existing edits may remain applied.";
    }
    private void startInference(String model,String question,String project,String path,boolean shell,int budget,List<Uri> selectedAttachments,String agentConfig,String agentId,String gitTarget,String profile) {
        if(closed)return;
        cancelled=false;inferActive=true;running=true;
        closeMailbox();
        backgroundToken=ChatBackgroundService.begin(activity,this::cancelInference,
            ()->post("chat-progress","Android background protection unavailable. Keep Studio visible for this request."));
        worker.execute(()->{
            String event="chat-answer",message;
            try{message=infer(model,question,project,path,shell,budget,selectedAttachments,agentConfig,agentId,gitTarget,profile);}
            catch(Exception e){((LaxisApplication)activity.getApplication()).recordException("chat inference",Thread.currentThread(),e);event="chat-error";message=inferenceFailure(e);}
            final String resultEvent=event,resultMessage=message;
            activity.runOnUiThread(()->{
                ChatBackgroundService.end(activity,backgroundToken);backgroundToken=0;
                closeMailbox();
                inferActive=false;running=false;
                if(!closed&&!activity.isDestroyed())events.publish(resultEvent,resultMessage);
            });
        });
    }
    private void offerLogin() {
        if(running){post("chat-status-result","A ChatGPT request is already in progress.");return;}
        new AlertDialog.Builder(activity).setTitle("Connect ChatGPT")
            .setMessage("Sign in using the official OpenAI authorization page in your browser. This IDE uses your eligible ChatGPT plan for requests; it does not read your existing conversations or ask for your password.")
            .setNegativeButton("Cancel",null).setPositiveButton("Continue with ChatGPT",(d,w)->start(this::signIn)).show();
    }
    private void post(String event,String message) {
        activity.runOnUiThread(()->{if(!closed&&!activity.isDestroyed())events.publish(event,message);});
    }
    private void start(Job job) {
        if(closed)return;
        if(running){post("chat-status-result","A ChatGPT request is already in progress.");return;}
        running=true;worker.execute(()->{
            try{job.run();}
            catch(Exception e){((LaxisApplication)activity.getApplication()).recordException("chat operation",Thread.currentThread(),e);post("chat-status-result",e instanceof SafeError?e.getMessage():"ChatGPT connection failed ("+e.getClass().getSimpleName()+"). Reconnect or retry.");}
            finally{activity.runOnUiThread(()->running=false);}
        });
    }
    private static final class SafeError extends IOException { SafeError(String m){super(m);} }
    private static void require(boolean value,String reason)throws SafeError {if(!value)throw new SafeError(reason);}
    private static String nowHostId(SharedPreferences prefs) {
        String id=prefs.getString("host-id",null);
        if(id==null){id="urn:uuid:"+UUID.randomUUID();prefs.edit().putString("host-id",id).commit();}return id;
    }
    private SecretKey key() throws Exception {
        KeyStore ks=KeyStore.getInstance("AndroidKeyStore");ks.load(null);
        if(!ks.containsAlias(ALIAS)){
            KeyGenerator gen=KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES,"AndroidKeyStore");
            gen.init(new KeyGenParameterSpec.Builder(ALIAS,KeyProperties.PURPOSE_ENCRYPT|KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).setKeySize(256).build());gen.generateKey();
        }
        return (SecretKey)ks.getKey(ALIAS,null);
    }
    private void save(JSONObject record)throws Exception {
        Cipher cipher=Cipher.getInstance("AES/GCM/NoPadding");cipher.init(Cipher.ENCRYPT_MODE,key());
        byte[] ciphertext=cipher.doFinal(record.toString().getBytes(StandardCharsets.UTF_8));
        require(prefs.edit().putString("credentials",ChatAuthCrypto.encode(cipher.getIV())+"."+ChatAuthCrypto.encode(ciphertext)).commit(),"Unable to save secure account connection");
    }
    private JSONObject readRecord()throws Exception {
        String data=prefs.getString("credentials",null);require(data!=null,"Not connected. Continue with ChatGPT first.");
        String[] parts=data.split("\\.",-1);require(parts.length==2,"Invalid local credential record");
        Cipher cipher=Cipher.getInstance("AES/GCM/NoPadding");cipher.init(Cipher.DECRYPT_MODE,key(),new GCMParameterSpec(128,ChatAuthCrypto.decode(parts[0])));
        return new JSONObject(new String(cipher.doFinal(ChatAuthCrypto.decode(parts[1])),StandardCharsets.UTF_8));
    }
    private static String form(String... args)throws Exception {
        StringBuilder b=new StringBuilder();for(int i=0;i<args.length;i+=2){if(i>0)b.append('&');b.append(URLEncoder.encode(args[i],"UTF-8")).append('=').append(URLEncoder.encode(args[i+1],"UTF-8"));}return b.toString();
    }
    private static HttpsURLConnection connection(String url,String method,String type,String body,String token)throws Exception {
        return connection(url,method,type,body,token,300000);
    }
    private static HttpsURLConnection connection(String url,String method,String type,String body,String token,int timeout)throws Exception {
        require(url.startsWith(AUTH+"/")||url.startsWith(API+"/"),"Unexpected authentication endpoint");
        HttpsURLConnection c=(HttpsURLConnection)new URL(url).openConnection();
        c.setRequestMethod(method);c.setInstanceFollowRedirects(false);c.setConnectTimeout(20000);c.setReadTimeout(timeout);
        c.setRequestProperty("User-Agent","native_lisp_studio/0.14");
        if(token!=null){require(token.length()<65536&&!token.contains("\n")&&!token.contains("\r"),"Invalid credential");c.setRequestProperty("Authorization","Bearer "+token);}
        if(body!=null){byte[] b=body.getBytes(StandardCharsets.UTF_8);c.setDoOutput(true);c.setRequestProperty("Content-Type",type);c.setFixedLengthStreamingMode(b.length);try(OutputStream out=c.getOutputStream()){out.write(b);}}
        return c;
    }
    private static void checkHttp(HttpsURLConnection c)throws Exception {int code=c.getResponseCode();require(code>=200&&code<300,"OpenAI request failed (HTTP "+code+"). Check account permissions or reconnect.");}
    private static String read(InputStream input,int limit)throws IOException {
        try(InputStream in=input;ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[8192];int n;while((n=in.read(buf))!=-1){if(out.size()+n>limit)throw new SafeError("OpenAI response exceeds limit");out.write(buf,0,n);}return new String(out.toByteArray(),StandardCharsets.UTF_8);
        }
    }
    private static JSONObject jsonRequest(String url,String method,String type,String body,String token)throws Exception {
        HttpsURLConnection c=connection(url,method,type,body,token);try{checkHttp(c);return new JSONObject(read(c.getInputStream(),LIMIT));}finally{c.disconnect();}
    }
    private static Map<String,String> query(String raw)throws Exception {
        Map<String,String> values=new HashMap<>();if(raw==null)return values;
        for(String pair:raw.split("&")){int i=pair.indexOf('=');if(i<1)continue;String k=URLDecoder.decode(pair.substring(0,i),"UTF-8"),v=URLDecoder.decode(pair.substring(i+1),"UTF-8");require(!values.containsKey(k),"Duplicate callback parameter");values.put(k,v);}return values;
    }
    private static String headerLine(InputStream in,int max)throws IOException {
        ByteArrayOutputStream b=new ByteArrayOutputStream();int ch;while((ch=in.read())!=-1&&ch!='\n'){if(b.size()>=max)throw new SafeError("Callback header too long");if(ch!='\r')b.write(ch);}if(ch==-1&&b.size()==0)return null;return b.toString("UTF-8");
    }
    private static void reply(Socket socket,boolean ok)throws IOException {
        byte[] body=(ok?"Authorization received. Return to LAXIS.":"Invalid or expired authorization request.").getBytes(StandardCharsets.UTF_8);
        OutputStream out=socket.getOutputStream();out.write(("HTTP/1.1 "+(ok?"200 OK":"400 Bad Request")+"\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: "+body.length+"\r\n\r\n").getBytes(StandardCharsets.US_ASCII));out.write(body);out.flush();
    }
    private Map<String,String> awaitCallback(ServerSocket server,String state)throws Exception {
        long deadline=System.currentTimeMillis()+180000;
        while(!closed&&System.currentTimeMillis()<deadline){
            server.setSoTimeout((int)Math.min(2000,Math.max(1,deadline-System.currentTimeMillis())));
            try(Socket socket=server.accept()){
                socket.setSoTimeout(2000);try{
                    InputStream in=new BufferedInputStream(socket.getInputStream());String line=headerLine(in,16384);
                    if(line==null||!line.startsWith("GET /auth/callback?")||!line.endsWith(" HTTP/1.1")){reply(socket,false);continue;}
                    String target=line.substring(4,line.length()-9);Map<String,String> values=query(new URI(target).getRawQuery());
                    if(!ChatAuthCrypto.same(state,values.get("state"))){reply(socket,false);continue;}
                    reply(socket,true);return values;
                }catch(IOException|URISyntaxException invalid){try{reply(socket,false);}catch(IOException ignored){}}
            }catch(SocketTimeoutException ignored){}
        }throw new SafeError("Sign-in expired. Start a new connection.");
    }
    private static JSONObject claims(String jwt,String client,String nonce,String priorSubject)throws Exception {
        require(jwt.length()<65536,"Invalid identity token");String[] t=jwt.split("\\.",-1);require(t.length==3,"Invalid identity token");
        JSONObject h=new JSONObject(new String(ChatAuthCrypto.decode(t[0]),StandardCharsets.UTF_8));
        require("RS256".equals(h.optString("alg")),"Unsupported identity signature algorithm");
        String kid=h.getString("kid");JSONArray keys=jsonRequest(AUTH+"/.well-known/jwks.json","GET",null,null,null).getJSONArray("keys");boolean verified=false;
        for(int i=0;i<keys.length();i++){JSONObject k=keys.getJSONObject(i);if(kid.equals(k.optString("kid"))&&"RSA".equals(k.optString("kty"))){verified=ChatAuthCrypto.verifyRsa(t[0]+"."+t[1],t[2],k.getString("n"),k.getString("e"));break;}}
        require(verified,"Identity token signature invalid");
        JSONObject p=new JSONObject(new String(ChatAuthCrypto.decode(t[1]),StandardCharsets.UTF_8));
        require(AUTH.equals(p.optString("iss")),"Identity issuer mismatch");
        Object aud=p.opt("aud");boolean matches=client.equals(aud);
        if(aud instanceof JSONArray){JSONArray a=(JSONArray)aud;for(int i=0;i<a.length();i++)if(client.equals(a.getString(i)))matches=true;if(a.length()>1&&!client.equals(p.optString("azp")))matches=false;}
        require(matches,"Identity audience mismatch");require(p.optLong("exp",0)>System.currentTimeMillis()/1000,"Identity token expired");
        if(nonce!=null)require(ChatAuthCrypto.same(nonce,p.optString("nonce")),"Identity nonce mismatch");
        require(!p.optString("sub").isEmpty(),"Missing account identity");if(priorSubject!=null)require(priorSubject.equals(p.getString("sub")),"Account changed during authorization");return p;
    }
    private JSONObject record(JSONObject tokens,String client,JSONObject identity,JSONObject prior)throws Exception {
        String scope=tokens.optString("scope",prior==null?"":prior.optString("scope"));
        Set<String> granted=new HashSet<>(Arrays.asList(scope.split("\\s+")));
        require(granted.contains("chatgpt.tokens.use.direct")&&granted.contains("resource.invoke"),"ChatGPT plan usage was not authorized.");
        require("Bearer".equalsIgnoreCase(tokens.getString("token_type")),"Invalid access token type");
        long ttl=tokens.getLong("expires_in");require(ttl>0&&ttl<=604800,"Invalid access token lifetime");
        String refresh=tokens.optString("refresh_token",prior==null?"":prior.optString("refresh_token"));require(!refresh.isEmpty(),"No refresh credential returned");
        JSONObject r=new JSONObject();r.put("client_id",client);r.put("subject",identity.getString("sub"));r.put("scope",scope);r.put("access_token",tokens.getString("access_token"));r.put("refresh_token",refresh);r.put("expires",System.currentTimeMillis()+ttl*1000);r.put("id_token",tokens.optString("id_token",prior==null?"":prior.optString("id_token")));return r;
    }
    private void signIn()throws Exception {
        String state=ChatAuthCrypto.random(),nonce=ChatAuthCrypto.random(),verifier=ChatAuthCrypto.random(),host=nowHostId(prefs);
        JSONObject prior=null;if(prefs.contains("credentials")){try{prior=readRecord();}catch(Exception ignored){}}
        String client=prior==null?"dynamic_agent_client":prior.getString("client_id");
        try(ServerSocket server=new ServerSocket()){
            listener=server;server.bind(new InetSocketAddress(InetAddress.getByName("127.0.0.1"),0));
            String redirect="http://127.0.0.1:"+server.getLocalPort()+"/auth/callback";
            String url=AUTH+"/api/accounts/authorize?"+form("client_id",client,"ext_agent_host_id",host,"response_type","code","redirect_uri",redirect,"scope",SCOPES,"resource",API,"state",state,"nonce",nonce,"code_challenge_method","S256","code_challenge",ChatAuthCrypto.challenge(verifier));
            if(prior==null)url+="&"+form("agent_name_hint","LAXIS");else if(!prior.optString("id_token").isEmpty())url+="&"+form("id_token_hint",prior.getString("id_token"));
            final String address=url;activity.runOnUiThread(()->{if(!closed&&!activity.isDestroyed())try{activity.startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(address)));}catch(Exception ex){post("chat-status-result","No browser available for sign-in.");try{server.close();}catch(IOException ignored){}}});
            post("chat-status-result","Waiting for browser authorization…");Map<String,String> response=awaitCallback(server,state);
            require(!response.containsKey("error"),"Authorization declined or unavailable");String code=response.get("code");require(code!=null&&!code.isEmpty(),"Authorization code missing");
            String issued=response.get("client_id");if(prior==null){require(issued!=null&&!issued.isEmpty()&&!issued.equals("dynamic_agent_client"),"Registration client ID missing");client=issued;}else require(issued==null||issued.equals(client),"Registration client ID mismatch");
            JSONObject tokens=jsonRequest(TOKEN,"POST","application/x-www-form-urlencoded",form("grant_type","authorization_code","client_id",client,"code",code,"code_verifier",verifier,"redirect_uri",redirect,"resource",API),null);
            JSONObject identity=claims(tokens.getString("id_token"),client,nonce,prior==null?null:prior.getString("subject"));
            save(record(tokens,client,identity,prior));
        }finally{listener=null;}
        models();
    }
    private JSONObject current()throws Exception {
        JSONObject old=readRecord();if(old.getLong("expires")>System.currentTimeMillis()+60000)return old;
        JSONObject tokens=jsonRequest(TOKEN,"POST","application/x-www-form-urlencoded",form("grant_type","refresh_token","client_id",old.getString("client_id"),"refresh_token",old.getString("refresh_token"),"resource",API),null);
        JSONObject identity=tokens.has("id_token")?claims(tokens.getString("id_token"),old.getString("client_id"),null,old.getString("subject")):new JSONObject().put("sub",old.getString("subject"));
        JSONObject next=record(tokens,old.getString("client_id"),identity,old);save(next);return next;
    }
    private void models()throws Exception {
        JSONArray catalog=jsonRequest(API+"/models","GET",null,null,current().getString("access_token")).getJSONArray("models");
        Set<String> ids=new HashSet<>();StringBuilder choices=new StringBuilder("(");
        for(int i=0;i<catalog.length()&&ids.size()<100;i++){
            JSONObject item=catalog.getJSONObject(i);if(!"list".equals(item.optString("visibility")))continue;
            String slug=item.getString("slug"),name=item.optString("display_name",slug);if(slug.isEmpty()||slug.length()>200||!ids.add(slug))continue;
            choices.append('(').append(ChatAuthCrypto.lispString(name)).append(' ').append(ChatAuthCrypto.lispString(slug)).append(") ");
        }choices.append(')');activity.runOnUiThread(()->{if(!closed){offered=ids;events.publish("chat-models-result",choices.toString());}});
    }
    private static JSONObject tool(String name,String description,JSONObject properties,JSONArray required)throws JSONException {
        return new JSONObject().put("type","function").put("name",name).put("description",description).put("strict",true)
            .put("parameters",new JSONObject().put("type","object").put("properties",properties).put("required",required).put("additionalProperties",false));
    }
    private static JSONObject type(String t)throws JSONException{return new JSONObject().put("type",t);}
    private static final List<String> DOCUMENTS=Arrays.asList("agent-guide.txt","device-guide.txt","device.lxs","collections-guide.txt","collections.lxs","meta-guide.txt","meta.lxs","control.lxs","optimizer.lxs","ui.lxs","metaprogramming-roadmap.lxd","README-v09.md","README-v10.md","README-v13.md","README.md","README-v15.1.md","math.lxs","lazy.lxs","sequence.lxs","linalg.lxs","bytecode.lxs","http.lxs","ftp.lxs","git.lxs","git-guide.txt","assistant.lxs","build-kit.lxs","editor.lxs","build-guide.txt");
    private String document(String name)throws IOException {
        if(!DOCUMENTS.contains(name))throw new IOException("Unknown document; call get_development_context for the catalog");
        try(InputStream in=activity.getAssets().open("docs/"+name);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[4096];int n;while((n=in.read(buf))!=-1){if(out.size()+n>1024*1024)throw new IOException("Documentation too large");out.write(buf,0,n);}return new String(out.toByteArray(),StandardCharsets.UTF_8);
        }
    }
    private byte[] assistantImage() throws IOException {
        final boolean nativeOnly=StudioActivity.requiresNativeStartup();
        final String path=nativeOnly?"compiled/assistant.lxc":"compiled/assistant.nlir";
        final int limit=nativeOnly?1024*1024:16*1024*1024;
        try(InputStream in=activity.getAssets().open(path);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[4096];
            int n;
            while((n=in.read(buf))!=-1){
                if(n>limit-out.size())throw new IOException("Oversized assistant module");
                out.write(buf,0,n);
            }
            return out.toByteArray();
        }catch(IOException unavailable){
            if(nativeOnly)throw unavailable;
            return null;
        }
    }
    private ProjectTools ideSource()throws IOException {return ProjectTools.ide(new File(activity.getFilesDir(),"workspace"));}
    private String context(ProjectTools project,String name,boolean shell,String gitTarget)throws Exception {
        return "LAXIS v0.23.9\nDefault Git repository target: "+(gitTarget.isEmpty()?"selected project":gitTarget)+"\nGit target may be overridden with an exact authorized repository path.\nSelected project: "+(name.isEmpty()?"Workspace (legacy)":name)+"\nProject root: "+project.rootPath()+"\nEditable IDE source root: "+new File(activity.getFilesDir(),"workspace/ide").getAbsolutePath()+" (list_ide_files/read_ide_file; independent of selected project).\nShared storage: "+android.os.Environment.getExternalStorageDirectory()+"; Downloads: "+android.os.Environment.getExternalStoragePublicDirectory(android.os.Environment.DIRECTORY_DOWNLOADS)+". Complete extracted toolchain location must be discovered and verified.\nAccess: "+(shell?"development + Android shell":"read-only")+"\nDocuments: "+String.join(", ",DOCUMENTS)+"\n"+document("agent-guide.txt");
    }
    private String ideTask(String project,String action,String target,String profile)throws Exception {
        java.nio.file.Path workspace=new File(activity.getFilesDir(),"workspace").toPath();
        java.nio.file.Path cli=new File(activity.getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so").toPath();
        java.nio.file.Path program=java.nio.file.Files.createTempFile(activity.getCacheDir().toPath(),"agent-program-",".lxs");
        try{
            try(InputStream in=activity.getAssets().open("studio.lxs")){java.nio.file.Files.copy(in,program,java.nio.file.StandardCopyOption.REPLACE_EXISTING);}
            String result=terminals.executeOwned(project,DevelopmentTools.taskCommand(cli,workspace,program,project,action,target,profile),120,PersistentShell.DEFAULT_CAPTURE_LIMIT,partial->post("terminal-replace",project+"\n"+partial),this,()->cancelled||closed);
            post("terminal-replace",project+"\n"+terminals.display(project));return result;
        }finally{java.nio.file.Files.deleteIfExists(program);}
    }
    private void publishChanges(ProjectSnapshot before,ProjectTools project){
        for(String diff:before.differences(ProjectSnapshot.capture(project)))post(diff.startsWith("EDIT DIFF ")?"chat-diff":"chat-progress",diff);
    }
    private String invoke(ProjectTools project,JSONObject call,boolean shell,String projectName,String gitTarget)throws JSONException {
        try{JSONObject args=new JSONObject(call.getString("arguments"));switch(call.getString("name")){
            case "list_project_files":return project.list(args.getString("path"),args.getInt("offset"));
            case "read_project_file":return new DevelopmentTools(project).read(args.getString("path"),args.getInt("start_line"),args.getInt("line_count"));
            case "list_ide_files":return ideSource().list(args.getString("path"),args.getInt("offset"));
            case "read_ide_file":return new DevelopmentTools(ideSource()).readChunk(args.getString("path"),args.getInt("offset"),args.getInt("count"));
            case "write_ide_file":if(shell)return new DevelopmentTools(ideSource()).write(args.getString("path"),args.getString("expected_sha256"),args.getString("content"));break;
            case "replace_ide_text":if(shell)return new DevelopmentTools(ideSource()).replace(args.getString("path"),args.getString("expected_sha256"),args.getString("old_text"),args.getString("new_text"));break;
            case "reload_ide":if(shell){String operation=args.getString("operation");if(!operation.equals("apply")&&!operation.equals("rollback"))return "Tool error: invalid reload operation";return reloadOperation.run(operation);}break;
            case "get_development_context":return context(project,projectName,shell,gitTarget);
            case "read_documentation":return DevelopmentTools.page(document(args.getString("name")),args.getInt("start_line"),args.getInt("line_count"));
            case "write_project_file":if(shell)return new DevelopmentTools(project).write(args.getString("path"),args.getString("expected_sha256"),args.getString("content"));break;
            case "replace_project_text":if(shell)return new DevelopmentTools(project).replace(args.getString("path"),args.getString("expected_sha256"),args.getString("old_text"),args.getString("new_text"));break;
            case "git_task":if(shell){ProjectSnapshot before=ProjectSnapshot.capture(project);try{String requested=args.optString("repository","");String result=gitOperation.run(projectName,requested.isEmpty()?gitTarget:requested,args.getString("form"));post("git-result",result);return result;}finally{publishChanges(before,project);}}break;
            case "ide_task":if(shell)return ideTask(projectName,args.getString("action"),args.getString("target"),args.getString("profile"));break;
            case "list_shared_directory":if(shell&&android.os.Environment.isExternalStorageManager())return ProjectTools.listShared(android.os.Environment.getExternalStorageDirectory().toPath(),args.getString("path"),args.getInt("offset"));break;
            case "run_terminal":if(shell){ProjectSnapshot before=ProjectSnapshot.capture(project);try{String result=terminals.executeOwned(projectName,args.getString("command"),args.getString("command").trim().startsWith("lbuild ")?120:30,PersistentShell.DEFAULT_CAPTURE_LIMIT,partial->post("terminal-replace",projectName+"\n"+partial),this,()->cancelled||closed);post("terminal-replace",projectName+"\n"+terminals.display(projectName));return result;}finally{publishChanges(before,project);}}break;
        }return "Tool unavailable in this access mode";}catch(Exception e){return "Tool error: "+e.getClass().getSimpleName()+": "+String.valueOf(e.getMessage());}
    }
    private void diagnose(String model,String name,boolean modelAvailable) {
        java.nio.file.Path downloads=android.os.Environment.getExternalStoragePublicDirectory(android.os.Environment.DIRECTORY_DOWNLOADS).toPath();
        StringBuilder report=new StringBuilder("Native Lisp v0.17.1 device diagnostic\n");
        String stage="TERMINAL"; boolean passed=false;
        try {
            require(android.os.Environment.isExternalStorageManager(),"All files access is not granted. Enable Android shared storage first.");
            ProjectTools project=new ProjectTools(new File(activity.getFilesDir(),"workspace"),name);
            FilesystemDiagnostic local=new FilesystemDiagnostic(downloads);
            post("chat-progress","Stage 1: IDE terminal filesystem lifecycle (no API request). Directory: "+local.directory);
            String result;
            try(PersistentShell diagnostic=new PersistentShell("/system/bin/sh",project.rootPath(),new File(activity.getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so").toPath())){
                String first=diagnostic.execute("cd /; export NL_DIAGNOSTIC=retained",10);
                String second=diagnostic.execute("pwd; printf '%s\\n' \"$NL_DIAGNOSTIC\"",10);
                require(first.endsWith("[exit 0]")&&second.contains("\n/\nretained\n")&&second.endsWith("[exit 0]"),"Persistent shell directory or environment verification failed");
                report.append("PERSISTENT SHELL PASS\n");
                String cli=diagnostic.execute("lisp eval '(+ 19 23)'",10);
                require(cli.contains("\n42\n")&&cli.endsWith("[exit 0]"),"Bundled Native Lisp executable failed: "+cli);
                report.append("LISP CLI PASS\n");
                result=diagnostic.execute(local.command(),30);
            }
            report.append("TERMINAL OUTPUT\n").append(result).append('\n');post("chat-progress",result);local.verify(result);
            report.append("TERMINAL PASS 11/11\n");post("chat-progress","TERMINAL PASS 11/11");
            stage="CHATGPT API";
            require(modelAvailable,"Connect and select an available model before the live API test.");
            require(!cancelled&&!closed,"Request cancelled");
            FilesystemDiagnostic remote=new FilesystemDiagnostic(downloads);
            String command=remote.command();
            post("chat-progress","Stage 2: Live ChatGPT API, forced run_terminal call, fresh directory: "+remote.directory);
            JSONObject schema=new JSONObject().put("command",type("string").put("enum",new JSONArray().put(command)));
            JSONArray restrictedTools=new JSONArray().put(tool("run_terminal","Execute exactly the supplied filesystem diagnostic command once.",schema,new JSONArray().put("command")));
            JSONArray input=new JSONArray().put(new JSONObject().put("role","developer").put("content","Run the single supplied diagnostic tool. Do not execute any other command. After receiving the result, reply with the exact strings from the READ and TOOL_RECEIPT lines."))
                .put(new JSONObject().put("role","user").put("content","Execute the filesystem lifecycle test now."));
            JSONObject body=new JSONObject().put("model",model).put("store",false).put("stream",true).put("include",new JSONArray().put("reasoning.encrypted_content")).put("input",input).put("tools",restrictedTools).put("tool_choice",new JSONObject().put("type","function").put("name","run_terminal")).put("parallel_tool_calls",false);
            JSONArray output=response(body).getJSONArray("output");JSONObject call=null;
            for(int i=0;i<output.length();i++){JSONObject item=output.getJSONObject(i);input.put(item);if("function_call".equals(item.optString("type"))){require(call==null,"Unexpected multiple tool calls");call=item;}}
            require(call!=null&&"run_terminal".equals(call.optString("name")),"Model did not return the required terminal call");
            JSONObject args=new JSONObject(call.getString("arguments"));FilesystemDiagnostic.validateCall(command,call.optString("name"),args.optString("command"),args.length());
            require(!cancelled&&!closed,"Request cancelled");post("chat-progress","Live API tool call received and validated.");
            try(PersistentShell diagnostic=new PersistentShell("/system/bin/sh",project.rootPath())){result=diagnostic.execute(args.getString("command"),30);}report.append("API TOOL OUTPUT\n").append(result).append('\n');post("chat-progress",result);remote.verify(result);
            report.append("API TOOL PASS 11/11\n");
            String receipt=FilesystemDiagnostic.receipt();
            input.put(new JSONObject().put("type","function_call_output").put("call_id",call.getString("call_id")).put("output",result+"\nTOOL_RECEIPT "+receipt));
            body.put("input",input).put("tools",restrictedTools).put("tool_choice","none");
            JSONArray finalOutput=response(body).getJSONArray("output");StringBuilder answer=new StringBuilder();
            for(int i=0;i<finalOutput.length();i++){JSONObject item=finalOutput.getJSONObject(i);require(!"function_call".equals(item.optString("type")),"Unexpected additional tool call");JSONArray parts=item.optJSONArray("content");if(parts!=null)for(int j=0;j<parts.length();j++){JSONObject part=parts.getJSONObject(j);if("output_text".equals(part.optString("type")))answer.append(part.optString("text"));}}
            FilesystemDiagnostic.verifyReply(answer.toString(),remote.payload,receipt);
            report.append("API RESPONSE PASS (read-back string and tool receipt received)\n");passed=true;
        }catch(Exception e){report.append(stage).append(" FAIL: ").append(e instanceof SafeError?e.getMessage():e instanceof IOException?e.getClass().getSimpleName()+": "+e.getMessage():e.getClass().getSimpleName()).append('\n');}
        report.append(passed?"RESULT PASS\n":"RESULT FAIL\n");
        String destination="";try{if(android.os.Environment.isExternalStorageManager())destination="\nReport: "+FilesystemDiagnostic.writeReport(downloads,report.toString());}catch(Exception e){destination="\nReport could not be saved: "+e.getClass().getSimpleName();}
        post(passed?"chat-answer":"chat-error",report.toString()+destination);
    }
    private ChatEvents streamEvents(){ChatEvents bus=new ChatEvents();bus.subscribe(this::post);return bus;}
    private static final class ResponseStalled extends IOException {}
    private JSONObject response(JSONObject body)throws Exception {return response(body,false,false,0);}
    private JSONObject response(JSONObject body,boolean quiet,boolean metered,int idleMs)throws Exception {
        require(!closed&&!cancelled,"Request cancelled");
        HttpsURLConnection c=connection(API+"/responses","POST","application/json",body.toString(),current().getString("access_token"),idleMs>0?idleMs:300000);
        activeResponse=c;ChatStream stream = new ChatStream(quiet?new ChatEvents():streamEvents());
        AtomicLong activityNanos=new AtomicLong(System.nanoTime());AtomicBoolean stalled=new AtomicBoolean(false);
        ScheduledFuture<?> deadline=idleMs>0?deadlines.scheduleWithFixedDelay(()->{
            if(System.nanoTime()-activityNanos.get()>=TimeUnit.MILLISECONDS.toNanos(idleMs)&&stalled.compareAndSet(false,true))c.disconnect();
        },250,250,TimeUnit.MILLISECONDS):null;
        try{require(!closed&&!cancelled,"Request cancelled");
            int status=c.getResponseCode();
            if(status<200||status>=300){
                if(!metered)throw new SafeError("OpenAI request failed (HTTP "+status+"). Check account permissions or reconnect.");
                JSONObject failed=new JSONObject().put("status","failed").put("http_status",status);
                InputStream errorStream=c.getErrorStream();
                if(errorStream!=null)try{
                    JSONObject errorBody=new JSONObject(read(errorStream,LIMIT));
                    JSONObject error=errorBody.optJSONObject("error");
                    if(error!=null)failed.put("error",error);
                }catch(IOException|JSONException ignored){}
                return failed;
            }
            StringBuilder data=new StringBuilder();int consumed=0;
            try(InputStream in=new BufferedInputStream(c.getInputStream())){
                String line;while((line=headerLine(in,LIMIT))!=null){if(closed||cancelled)throw new SafeError("Request cancelled");consumed+=line.length();require(consumed<=8*LIMIT,"Response exceeds limit");
                    if(line.startsWith("data:")){if(data.length()>0)data.append('\n');data.append(line.substring(5).trim());}
                    else if(line.isEmpty()&&data.length()>0){String event=data.toString();data.setLength(0);if(event.equals("[DONE]"))break;
                        JSONObject e=new JSONObject(event);String kind=e.optString("type");
                        if((kind.endsWith(".delta")&&!e.optString("delta").isEmpty())||kind.equals("response.output_item.done")||kind.equals("response.reasoning_summary_text.done"))activityNanos.set(System.nanoTime());
                        if(kind.equals("response.failed")||kind.equals("response.incomplete")||kind.equals("error")){
                            if(metered){
                                JSONObject failed=e.optJSONObject("response");
                                if(failed!=null)return failed;
                                JSONObject error=e.optJSONObject("error");
                                return new JSONObject().put("status","failed").put("error",error==null?e:error);
                            }
                            throw new SafeError("OpenAI response failed or was incomplete. Check your account limits and try again.");
                        }
                        if(kind.equals("response.output_text.delta"))stream.delta(e.optString("delta"));
                        if(kind.equals("response.reasoning_summary_text.delta"))stream.summary(e.optString("delta"));
                        if(kind.equals("response.reasoning_summary_text.done"))stream.flushSummary();
                        if(kind.equals("response.completed"))return e.getJSONObject("response");
                    }
                }
            }throw new SafeError("Response ended without completion");
        }catch(Exception error){if(!closed&&!cancelled&&idleMs>0&&(stalled.get()||error instanceof java.net.SocketTimeoutException))throw new ResponseStalled();throw error;}
        finally{if(deadline!=null)deadline.cancel(false);stream.flush();stream.flushSummary();activeResponse=null;c.disconnect();}
    }
    private List<List<String>> responseRows(JSONObject result)throws Exception {
        JSONArray output=result.optJSONArray("output");if(output==null)output=new JSONArray();
        List<List<String>> rows=new ArrayList<>();
        for(int i=0;i<output.length();i++){
            JSONObject item=output.getJSONObject(i);String kind=item.optString("type");StringBuilder text=new StringBuilder();
            if(kind.equals("message")){JSONArray parts=item.optJSONArray("content");if(parts!=null)for(int j=0;j<parts.length();j++){JSONObject part=parts.getJSONObject(j);if(part.optString("type").equals("output_text"))text.append(part.optString("text"));}}
            rows.add(Arrays.asList(item.toString(),kind,text.toString(),item.optString("name"),item.optString("arguments"),item.optString("call_id")));
        }
        return rows;
    }
    private String journalKey(String project,boolean shell,boolean storage)throws Exception {
        String subject=readRecord().getString("subject");
        byte[] key=(subject+"\n"+project+"\n"+shell+"\n"+storage).getBytes(StandardCharsets.UTF_8);
        return ChatAuthCrypto.encode(java.security.MessageDigest.getInstance("SHA-256").digest(key));
    }
    private String meterKey()throws Exception {
        return "meter-"+ChatAuthCrypto.encode(java.security.MessageDigest.getInstance("SHA-256").digest(readRecord().getString("subject").getBytes(StandardCharsets.UTF_8)));
    }
    private String journal(String key)throws IOException {
        return archive.readCheckpoint(key,journals.getString(key,""));
    }
    private void saveJournal(String key,String data,String meterKey,String meter)throws Exception {
        synchronized(CATALOG_WRITE_LOCK){
            require(meter.length()<=1024,"Local account meter exceeds its storage limit");
            String reference=archive.saveCheckpoint(key,data);
            require(journals.edit().putString(key,reference).putString(meterKey,meter).commit(),"Unable to save the local conversation checkpoint");
            try{archive.pruneCheckpoints(key,reference);}catch(IOException ignored){}
        }
    }
    private List<?> meteredResponse(String body,boolean quiet,int idleMs,String marker,JSONArray parts)throws Exception {
        JSONObject request=new JSONObject(body);
        materializeAttachments(request,marker,parts,quiet);
        require(offered.contains(request.getString("model")),"Requested model is not in the account catalog");
        require(idleMs>=1000&&idleMs<=300000,"Invalid response inactivity timeout");
        JSONObject result;
        try{result=response(request,quiet,true,idleMs);}catch(ResponseStalled stalled){return Arrays.asList(Collections.emptyList(),-1,-1,-1,"stalled");}
        JSONObject usage=result.optJSONObject("usage");
        JSONObject inputDetails=usage==null?null:usage.optJSONObject("input_tokens_details");
        JSONObject outputDetails=usage==null?null:usage.optJSONObject("output_tokens_details");
        JSONObject error=result.optJSONObject("error");
        return Arrays.asList(responseRows(result),usage==null?-1:usage.optLong("input_tokens",-1),usage==null?-1:usage.optLong("output_tokens",-1),usage==null?-1:usage.optLong("total_tokens",-1),result.optString("status","unknown"),
            inputDetails==null?-1:inputDetails.optLong("cached_tokens",-1),outputDetails==null?-1:outputDetails.optLong("reasoning_tokens",-1),
            inputDetails==null?-1:inputDetails.optLong("cache_write_tokens",-1),error==null?"":error.optString("code",""),result.optInt("http_status",0),error==null?"":error.optString("param",""));
    }
    // Catalog writers within this process share one pin/commit lock.
    private static final Object CATALOG_WRITE_LOCK=new Object();
    private JSONArray conversationCatalog(String project,boolean shell,String operation,String argument)throws Exception {
        synchronized(CATALOG_WRITE_LOCK){return legacyConversationCatalog(project,shell,operation,argument);}
    }
    private JSONArray legacyConversationCatalog(String project,boolean shell,String operation,String argument)throws Exception {
        String base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
        return LispServices.invoke(document("assistant.lxs"),assistantImage(),Arrays.asList("agent-conversations",operation,argument),args->{
            switch(args.getString(0)){
                case "catalog-read":return journal(base+"-catalog");
                case "legacy-exists":return journals.contains(base);
                case "catalog-write":{
                    String data=args.getString(1);
                    require(data.getBytes(StandardCharsets.UTF_8).length<=1024*1024,"Local conversation catalog exceeds storage limit");
                    require(journals.edit().putString(base+"-catalog",data).commit(),"Unable to save conversation catalog");return true;
                }
                default:throw new SafeError("Unexpected conversation storage operation");
            }
        });
    }
    private static native byte[] nativeForkConversation(byte[] catalog,boolean legacyCheckpoint);
    private void forkConversation(String project,boolean shell)throws Exception {
        String base,to;
        synchronized(CATALOG_WRITE_LOCK){
            base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
            String key=base+"-catalog";
            String pinned=journals.getString(key,null),stored=pinned==null?"":pinned;
            boolean legacy=stored.isEmpty()&&journals.contains(base);
            byte[] evidence=readHistorySnapshot(key,stored);
            byte[] active=nativeCurrentConversation(evidence);
            require(active!=null,"The saved catalog is not valid. No fork was written.");
            String parent=new String(active,StandardCharsets.US_ASCII);
            require(parent.matches("[0-9]{1,18}"),"Invalid source conversation identity. No fork was written.");
            String from=parent.equals("0")?base:base+"-chat-"+parent;
            String saved=journals.getString(from,null);
            require(saved!=null&&!saved.isEmpty(),"No conversation checkpoint to fork.");
            byte[] checkpoint;
            try{checkpoint=archive.readForkCheckpoint(from,saved);}
            catch(IOException invalid){throw new SafeError("Unable to read the source checkpoint. No fork was written.");}
            require(checkpoint.length>0&&nativeSavedMemory(checkpoint,new byte[0])!=null,
                "The source checkpoint cannot be restored by Studio. No fork was written.");
            byte[] candidate=nativeForkConversation(evidence,legacy);
            require(candidate!=null,"The catalog is damaged, full, or has no valid next ID. No fork was written.");
            byte[] allocated=nativeCurrentConversation(candidate);
            require(allocated!=null,"Unable to verify the fork's new conversation ID. No fork was written.");
            String child=new String(allocated,StandardCharsets.US_ASCII);
            require(child.matches("[1-9][0-9]{0,17}")&&!child.equals(parent),"Invalid fork conversation identity. No fork was written.");
            to=base+"-chat-"+child;
            String replacement=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(candidate)).toString();
            require(archive.canStartConversation(to,journals.contains(to)),
                "An existing checkpoint already uses the fork's new conversation ID. No fork was written.");
            try{
                require(archive.commitFork(to,checkpoint,()->!closed
                    &&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager()))
                    &&Objects.equals(pinned,journals.getString(key,null))
                    &&(!stored.isEmpty()||legacy==journals.contains(base))
                    &&!journals.contains(to)&&Objects.equals(saved,journals.getString(from,null))
                    &&Arrays.equals(evidence,readHistorySnapshot(key,stored))
                    &&Arrays.equals(checkpoint,archive.readForkCheckpoint(from,saved)),reference->{
                        historyPin=null;
                        return journals.edit().putString(to,reference).putString(key,replacement).commit();
                    }),"The account, saved conversation, or catalog changed. No fork was published; retry.");
            }catch(ChatJournalStore.ForkPublicationUncertain uncertain){
                throw new SafeError("Could not confirm the fork was saved. Restart Studio and check the active conversation before retrying.");
            }
        }
        if(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager()))
            &&restoreMemory(project,shell,to,false))
            post("chat-status-result","Conversation forked from saved checkpoint. Project files are shared; no file changes were made.");
    }
    private static native byte[] nativeNewConversation(byte[] catalog,boolean legacyCheckpoint);
    private void newConversation(String project,boolean shell)throws Exception {
        String base,to;
        synchronized(CATALOG_WRITE_LOCK){
            base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
            String key=base+"-catalog";
            String pinned=journals.getString(key,null),stored=pinned==null?"":pinned;
            boolean legacy=stored.isEmpty()&&journals.contains(base);
            byte[] evidence=readHistorySnapshot(key,stored);
            byte[] candidate=nativeNewConversation(evidence,legacy);
            require(candidate!=null,"Unable to start a new chat. The saved catalog is damaged, full, or has no valid next ID. No catalog was written.");
            byte[] active=nativeCurrentConversation(candidate);
            require(active!=null,"Unable to verify the new conversation ID. No catalog was written.");
            String id=new String(active,StandardCharsets.US_ASCII);
            require(id.matches("[1-9][0-9]{0,17}"),"Invalid new conversation ID. No catalog was written.");
            to=base+"-chat-"+id;
            String replacement=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(candidate)).toString();
            require(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager()))
                &&Objects.equals(pinned,journals.getString(key,null))
                &&(!stored.isEmpty()||legacy==journals.contains(base))
                &&Arrays.equals(evidence,readHistorySnapshot(key,stored)),
                "The account or conversation catalog changed. No catalog was written; retry.");
            require(archive.canStartConversation(to,journals.contains(to)),
                "An existing checkpoint already uses the new conversation ID. No catalog was written.");
            historyPin=null;
            require(journals.edit().putString(key,replacement).commit(),
                "Could not confirm the new conversation was saved. Restart Studio and check the active conversation before retrying.");
        }
        if(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager())))
            restoreMemory(project,shell,to,true);
    }
    private static native byte[] nativeOpenConversation(byte[] catalog,long id,boolean legacyCheckpoint);
    private static native byte[] nativeConversationHistory(byte[] catalog,long generation,boolean legacyCheckpoint);
    private static final AtomicLong HISTORY_GENERATION=new AtomicLong();
    private volatile ChatJournalStore.HistoryPin historyPin;
    private void conversationHistory(String project,boolean shell)throws Exception {
        final String choices;
        final ChatJournalStore.HistoryPin pin;
        synchronized(CATALOG_WRITE_LOCK){
            historyPin=null;
            String base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
            String key=base+"-catalog";
            String pinned=journals.getString(key,null),stored=pinned==null?"":pinned;
            boolean legacy=stored.isEmpty()&&journals.contains(base);
            byte[] evidence=readHistorySnapshot(key,stored);
            long generation=HISTORY_GENERATION.incrementAndGet();
            byte[] response=nativeConversationHistory(evidence,generation,legacy);
            require(response!=null,"Unable to open History. The saved catalog may be damaged, from an unsupported version, or too large for the History picker. No saved data was changed.");
            choices=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(response)).toString();
            require(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager()))
                &&Objects.equals(pinned,journals.getString(key,null))
                &&(!stored.isEmpty()||legacy==journals.contains(base))
                &&Arrays.equals(evidence,readHistorySnapshot(key,stored)),
                "The account or conversation catalog changed. No catalog was written; retry.");
            pin=new ChatJournalStore.HistoryPin(generation,base,pinned,legacy,evidence);
            historyPin=pin;
        }
        activity.runOnUiThread(()->{
            if(!closed&&!activity.isDestroyed()&&historyPin==pin&&prefs.contains("credentials"))
                events.publish("chat-history-result",choices);
        });
    }
    private byte[] readHistorySnapshot(String key,String reference)throws SafeError {
        try{return archive.readConversationCatalog(key,reference);}
        catch(IOException invalid){throw new SafeError("Unable to read saved History: "+invalid.getMessage()+". No saved data was changed.");}
    }
    private void openConversation(String project,boolean shell,String choice)throws Exception {
        require(choice.matches("[0-9]{1,19}:[0-9]{1,18}"),"Invalid or stale conversation choice. Open History again.");
        int separator=choice.indexOf(':');
        long target=Long.parseLong(choice.substring(separator+1));
        String base;
        synchronized(CATALOG_WRITE_LOCK){
            base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
            String key=base+"-catalog";
            String pinned=journals.getString(key,null);
            String stored=pinned==null?"":pinned;
            boolean legacy=stored.isEmpty()&&journals.contains(base);
            ChatJournalStore.HistoryPin pin=historyPin;
            require(pin!=null&&pin.matches(choice.substring(0,separator),base,pinned,legacy),
                "This History list is no longer current. Open History again; nothing was changed.");
            byte[] evidence=archive.readConversationCatalog(key,stored);
            require(pin.matchesBytes(evidence),
                "The saved History changed. Open History again; nothing was changed.");
            byte[] candidate=nativeOpenConversation(evidence,target,legacy);
            require(candidate!=null,"Unable to open the conversation. The ID is unknown or the saved catalog is damaged, oversized, or unsupported. No catalog was written.");
            String replacement=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(candidate)).toString();
            require(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager()))
                &&Objects.equals(pinned,journals.getString(key,null))
                &&(!stored.isEmpty()||legacy==journals.contains(base))
                &&Arrays.equals(evidence,archive.readConversationCatalog(key,stored)),
                "The account or conversation catalog changed. No catalog was written; retry.");
            historyPin=null;
            require(journals.edit().putString(key,replacement).commit(),
                "Could not confirm the conversation was saved. Restart Studio and check the active conversation before retrying.");
        }
        if(!closed&&base.equals(journalKey(project,shell,android.os.Environment.isExternalStorageManager())))
            restoreMemory(project,shell,target==0?base:base+"-chat-"+target);
    }
    private static native byte[] nativeCurrentConversation(byte[] catalog);
    private String currentConversation(String base)throws IOException {
        String catalogScope=base+"-catalog";
        byte[] catalog=archive.readGoalCheckpoint(catalogScope,journals.getString(catalogScope,""));
        byte[] response=nativeCurrentConversation(catalog);
        if(response==null)throw new IOException("Unable to read the current conversation. The saved catalog may be damaged, oversized, or from an unsupported version. No saved data was changed.");
        return new String(response,StandardCharsets.US_ASCII);
    }
    private String conversationKey(String project,boolean shell,String operation,String argument)throws Exception {
        String base=journalKey(project,shell,android.os.Environment.isExternalStorageManager());
        String id=operation.equals("current")?currentConversation(base):
            conversationCatalog(project,shell,operation,argument).getString(0);
        require(id.matches("[0-9]{1,18}"),"Invalid conversation identifier");
        return id.equals("0")?base:base+"-chat-"+id;
    }
    private synchronized void loadMailbox(String scope)throws JSONException {
        mailboxOpen=false;mailboxKey=scope+"-steering";
        mailbox=new JSONArray(journals.getString(mailboxKey,"[]"));
    }
    private synchronized void closeMailbox(){mailboxOpen=false;}
    private synchronized boolean offerMailbox(String message)throws JSONException {
        if(!mailboxOpen||cancelled||closed||message.trim().isEmpty()||message.length()>4000||mailbox.length()>=16)return false;
        JSONArray next=new JSONArray(mailbox.toString());
        next.put(new JSONArray().put(UUID.randomUUID().toString()).put(message));
        if(!journals.edit().putString(mailboxKey,next.toString()).commit())return false;
        mailbox=next;return true;
    }
    private synchronized boolean openMailbox(){mailboxOpen=true;return true;}
    private synchronized boolean mailboxPending(){return mailbox.length()>0;}
    private synchronized List<List<String>> peekMailbox(String mode)throws JSONException {
        if(mode.equals("close")||(mode.equals("finish")&&mailbox.length()==0))mailboxOpen=false;
        List<List<String>> result=new ArrayList<>();
        for(int i=0;i<mailbox.length();i++){JSONArray item=mailbox.getJSONArray(i);result.add(Arrays.asList(item.getString(0),item.getString(1)));}
        return result;
    }
    private synchronized boolean acknowledgeMailbox(JSONArray ids)throws Exception {
        Set<String> accepted=new HashSet<>();
        for(int i=0;i<ids.length();i++)accepted.add(ids.getString(i));
        JSONArray next=new JSONArray();
        for(int i=0;i<mailbox.length();i++){JSONArray item=mailbox.getJSONArray(i);if(!accepted.contains(item.getString(0)))next.put(item);}
        require(journals.edit().putString(mailboxKey,next.toString()).commit(),"Unable to save steering acknowledgement");
        mailbox=next;return true;
    }
    private static native byte[] nativeSavedMemory(byte[] checkpoint,byte[] accountMeter);
    private void restoreMemory(String project,boolean shell)throws Exception {
        restoreMemory(project,shell,null);
    }
    private void restoreMemory(String project,boolean shell,String expectedScope)throws Exception {
        restoreMemory(project,shell,expectedScope,false);
    }
    private boolean restoreMemory(String project,boolean shell,String expectedScope,boolean clearInput)throws Exception {
        String account=meterKey();
        String key=conversationKey(project,shell,"current","");
        if((expectedScope!=null&&!expectedScope.equals(key))||!account.equals(meterKey()))return false;
        byte[] response=nativeSavedMemory(
            archive.readGoalCheckpoint(key,journals.getString(key,"")),
            archive.readMemoryMeter(account,journals.getString(account,"")));
        if(response==null)throw new IOException("Unable to read saved memory or usage. The checkpoint may be damaged, oversized, or from an unsupported version. Saved data was not changed.");
        if(!account.equals(meterKey())||!key.equals(conversationKey(project,shell,"current","")))return false;
        JSONArray result=new JSONArray(new String(response,StandardCharsets.UTF_8));
        StringBuilder entries=new StringBuilder("(");JSONArray history=result.getJSONArray(0);
        for(int i=0;i<history.length();i++){JSONArray item=history.getJSONArray(i);entries.append('(').append(ChatAuthCrypto.lispString(item.getString(0))).append(' ').append(ChatAuthCrypto.lispString(item.getString(1))).append(") ");}
        post("chat-memory-result","("+ChatAuthCrypto.lispString(project)+" "+shell+" "+entries.append(')')+" "+ChatAuthCrypto.lispString(result.getString(1))+(clearInput?" true":"")+")");conversationScope=key;return true;
    }
    static String attachmentName(Activity activity,Uri uri){
        String name=null;
        try(android.database.Cursor cursor=activity.getContentResolver().query(uri,new String[]{android.provider.OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(cursor!=null&&cursor.moveToFirst())name=cursor.getString(0);
        }catch(Exception ignored){}
        if(name==null||name.isEmpty())name="attachment";
        name=name.replaceAll("[\\p{Cntrl}/\\\\]","_");
        int count=name.codePointCount(0,name.length());if(count>160)name=name.substring(0,name.offsetByCodePoints(0,160));return name;
    }
    private static String attachmentMime(String name,String offered){
        String lower=name.toLowerCase(Locale.ROOT),mime=offered==null?"":offered.toLowerCase(Locale.ROOT).split(";",2)[0];
        if(lower.endsWith(".png"))return "image/png";
        if(lower.endsWith(".jpg")||lower.endsWith(".jpeg"))return "image/jpeg";
        if(lower.endsWith(".webp"))return "image/webp";
        if(lower.endsWith(".pdf"))return "application/pdf";
        if(lower.endsWith(".docx"))return "application/vnd.openxmlformats-officedocument.wordprocessingml.document";
        if(lower.endsWith(".xlsx"))return "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet";
        if(lower.endsWith(".pptx"))return "application/vnd.openxmlformats-officedocument.presentationml.presentation";
        return mime;
    }
    private JSONArray readAttachments(List<Uri> selected,List<List<?>> metadata)throws Exception {
        final int maxFile=5*1024*1024,maxTotal=12*1024*1024;
        require(selected.size()<=4,"Too many attachments (maximum four)");JSONArray parts=new JSONArray();int total=0;
        for(Uri uri:selected){
            require(!cancelled&&!closed,"Request cancelled");require("content".equals(uri.getScheme()),"Invalid attachment URI");
            String name=attachmentName(activity,uri),mime=attachmentMime(name,activity.getContentResolver().getType(uri));
            byte[] data;
            try(InputStream in=activity.getContentResolver().openInputStream(uri);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                require(in!=null,"Cannot open attachment: "+name);byte[] buffer=new byte[8192];int n;
                while((n=in.read(buffer))!=-1){require(!cancelled&&!closed,"Request cancelled");require(out.size()+n<=maxFile&&total+out.size()+n<=maxTotal,"Attachment size limit exceeded: "+name);out.write(buffer,0,n);}data=out.toByteArray();
            }
            total+=data.length;JSONObject part=new JSONObject();String kind;
            if(mime.equals("image/png")||mime.equals("image/jpeg")||mime.equals("image/webp")){
                android.graphics.BitmapFactory.Options options=new android.graphics.BitmapFactory.Options();options.inJustDecodeBounds=true;android.graphics.BitmapFactory.decodeByteArray(data,0,data.length,options);
                require(options.outWidth>0&&options.outHeight>0&&options.outWidth<=4096&&options.outHeight<=4096,"Invalid image or dimensions exceed 4096 pixels: "+name);
                require(mime.equals(options.outMimeType),"Image type does not match its content: "+name);
                kind="image";part.put("type","input_image").put("image_url","data:"+mime+";base64,"+Base64.getEncoder().encodeToString(data)).put("detail","auto");
            }else if(mime.equals("application/pdf")||mime.equals("application/vnd.openxmlformats-officedocument.wordprocessingml.document")||mime.equals("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet")||mime.equals("application/vnd.openxmlformats-officedocument.presentationml.presentation")){
                kind="document";part.put("type","input_file").put("filename",name).put("file_data","data:"+mime+";base64,"+Base64.getEncoder().encodeToString(data));
            }else{
                require(data.length<=256*1024,"Text attachment exceeds 256 KiB: "+name);String text;
                try{text=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(data)).toString();}catch(java.nio.charset.CharacterCodingException ex){throw new SafeError("Unsupported binary attachment: "+name+" (use PNG, JPEG, WebP, PDF, DOCX, XLSX, PPTX or UTF-8 text)");}
                require(text.indexOf('\0')<0,"Unsupported binary attachment: "+name);
                kind="text";part.put("type","input_text").put("text","Attachment: "+name+"\n"+text);
            }
            metadata.add(Arrays.asList(name,kind,data.length));parts.put(part);
        }
        return parts;
    }
    static void materializeAttachments(JSONObject request,String marker,JSONArray parts,boolean quiet)throws Exception {
        if(parts.length()==0||quiet)return;
        JSONArray input=request.getJSONArray("input");int replacements=0;
        for(int i=0;i<input.length();i++){
            JSONObject item=input.optJSONObject(i);if(item==null||!"user".equals(item.optString("role")))continue;
            JSONArray content=item.optJSONArray("content");if(content==null)continue;JSONArray rebuilt=new JSONArray();
            for(int j=0;j<content.length();j++){
                JSONObject segment=content.optJSONObject(j);
                if(segment!=null&&"input_text".equals(segment.optString("type"))&&marker.equals(segment.optString("text"))){for(int k=0;k<parts.length();k++)rebuilt.put(parts.get(k));replacements++;}
                else rebuilt.put(content.get(j));
            }
            item.put("content",rebuilt);
        }
        require(replacements==1,"Attachment reference missing or duplicated; request not sent");
    }
    private String infer(String model,String question,String name,String path,boolean shell,int budget,List<Uri> selectedAttachments,String agentConfig,String agentId,String gitTarget,String profile)throws Exception {
        require(question.length()<=10000,"Question too large");
        ProjectTools project=new ProjectTools(new File(activity.getFilesDir(),"workspace"),name);
        boolean storage=android.os.Environment.isExternalStorageManager();
        String scope=conversationKey(name,shell,"prepare",question),meterKey=meterKey();
        loadMailbox(scope);
        boolean restoreView=!scope.equals(conversationScope);
        String prefix=name.isEmpty()?"":"projects/"+name+"/";
        String relative=path.startsWith(prefix)?path.substring(prefix.length()):path;
        String input=question+"\nActive project: "+(name.isEmpty()?"Workspace":name)+"\nActive file (project-relative): "+relative;
        String marker="native-lisp-attachment:"+UUID.randomUUID();
        List<List<?>> attachmentMetadata=new ArrayList<>();JSONArray attachmentParts=readAttachments(selectedAttachments,attachmentMetadata);
        String[] answer={"Completed without text output."};
        List<String> catalog=new ArrayList<>(offered);Collections.sort(catalog);
        LispServices.invoke(document("assistant.lxs"),assistantImage(),Arrays.asList("assistant-develop-optimized",model,catalog,context(project,name,shell,gitTarget),journal(scope),journal(meterKey),input,shell,storage,budget,restoreView,marker,attachmentMetadata,agentConfig,agentId,profile),args->{
            String operation=args.getString(0);
            if(!Arrays.asList("journal-save","archive-append","diagnostic-save").contains(operation))require(!closed&&!cancelled,"Request cancelled");
            switch(operation){
                case "check":return true;
                case "steering-open":return openMailbox();
                case "steering-pending":return mailboxPending();
                case "steering-peek":return peekMailbox(args.getString(1));
                case "steering-ack":return acknowledgeMailbox(args.getJSONArray(1));
                case "json-string":return JSONObject.quote(args.getString(1));
                case "json-string-fields":{
                    JSONArray pair=args.getJSONArray(1);ArrayList<String> values=new ArrayList<>();
                    try{JSONObject object=new JSONObject(pair.getString(0));JSONArray keys=pair.getJSONArray(1);
                        for(int i=0;i<keys.length();i++){Object value=object.opt(keys.getString(i));if(!(value instanceof String))return Collections.emptyList();values.add((String)value);}
                    }catch(JSONException invalid){return Collections.emptyList();}return values;
                }
                case "source-directory":{
                    JSONArray values=args.getJSONArray(1);
                    try{
                        String sourceScope=values.getString(0);
                        require(sourceScope.equals("project")||sourceScope.equals("ide"),"Invalid source scope");
                        return (sourceScope.equals("ide")?ideSource():project).directoryPage(values.getString(1),values.getInt(2));
                    }catch(Exception e){return Arrays.asList(false,Collections.emptyList(),-1);}
                }
                case "source-snapshot":{
                    JSONArray values=args.getJSONArray(1);
                    try{
                        String sourceScope=values.getString(0);
                        require(sourceScope.equals("project")||sourceScope.equals("ide"),"Invalid source scope");
                        return new DevelopmentTools(sourceScope.equals("ide")?ideSource():project).sourceSnapshot(values.getString(1),values.getString(2));
                    }catch(Exception e){return Arrays.asList(false,"",false,e.getClass().getSimpleName()+": "+String.valueOf(e.getMessage()));}
                }
                case "archive-empty":return archive.empty(scope);
                case "archive-append":archive.append(scope,args.getString(1));return true;
                case "diagnostic-save":archive.diagnostic(scope,args.getString(1));return true;
                case "journal-save":{JSONArray pair=args.getJSONArray(1);saveJournal(scope,pair.getString(0),meterKey,pair.getString(1));return true;}
                case "metered-response":{JSONArray pair=args.getJSONArray(1);return meteredResponse(pair.getString(0),pair.getBoolean(1),pair.getInt(2),marker,attachmentParts);}
                case "event":{JSONArray event=args.getJSONArray(1);if(event.getString(0).equals("chat-answer"))answer[0]=event.getString(1);else post(event.getString(0),event.getString(1));return true;}
                case "tool":{JSONArray tool=args.getJSONArray(1);return invoke(project,new JSONObject().put("name",tool.getString(0)).put("arguments",tool.getString(1)),shell,name,gitTarget);}
                default:throw new SafeError("Unknown service primitive");
            }
        });
        conversationScope=scope;return answer[0];
    }
    @Override public void close(){ChatBackgroundService.end(activity,backgroundToken);backgroundToken=0;closed=true;cancelled=true;terminals.cancelOwner(this);HttpsURLConnection c=activeResponse;if(c!=null)c.disconnect();ServerSocket s=listener;if(s!=null)try{s.close();}catch(IOException ignored){}worker.shutdownNow();deadlines.shutdownNow();}
}
