package org.nativelisp.studio;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.concurrent.atomic.AtomicInteger;

public final class LispServices {
    interface Callback { byte[] call(byte[] arguments) throws Exception; }
    private static native byte[] nativeInvoke(byte[] source, byte[] image, byte[] arguments, Callback callback);
    private static byte[] utf(String value){return value.getBytes(StandardCharsets.UTF_8);}
    private static String text(byte[] value){return new String(value,StandardCharsets.UTF_8);}
    private static void check(boolean value){if(!value)throw new AssertionError();}
    private static String quote(String value){return "\""+value.replace("\\","\\\\").replace("\"","\\\"")+"\"";}
    private static String ui(String root,String source,String event,String arg,String buffer){
        return text(StudioActivity.nativeRequest(utf(root),utf(source),utf(event),utf(arg),utf(buffer)));
    }
    private static void reloadDuringConversation(String[] args,String library)throws Exception {
        Path root=Files.createTempDirectory("lisp-agent-live");
        java.util.concurrent.ExecutorService uiWorker=java.util.concurrent.Executors.newSingleThreadExecutor();
        try {
            String program=Files.readString(Path.of(args[2]));
            String init=uiWorker.submit(()->ui(root.toString(),program,"init","(360 780 \"APK test\")","")).get();
            check(init.contains("IDE 0.23.9"));
            String buffer=Files.readString(root.resolve("src/main.lisp"));
            uiWorker.submit(()->ui("","","chat-models-result","((\"Model\" \"mock-model\"))",buffer)).get();
            uiWorker.submit(()->ui("","","chat-model-selected","mock-model",buffer)).get();
            uiWorker.submit(()->ui("","","chat-access-selected","shell",buffer)).get();
            uiWorker.submit(()->ui("","","chat-focus","",buffer)).get();
            uiWorker.submit(()->ui("","","chat-prompt","Change the IDE now",buffer)).get();
            uiWorker.submit(()->ui("","","chat-delta","Partial streaming reply",buffer)).get();
            Path candidate=root.resolve("ide/studio-live.lisp");
            Files.writeString(candidate,Files.readString(candidate).replace("(def ide-release \"0.23.9\")","(def ide-release \"Live JNI fixture\")"));
            AtomicInteger rounds=new AtomicInteger(),tools=new AtomicInteger(),usageEvents=new AtomicInteger(),journalWrites=new AtomicInteger();
            String prior="(1 ((\"user\" \"earlier request\") (\"assistant\" \"previous conversation receipt\")) 70 30 100 0 \"\" () \"\")";
            String command="(\"assistant-develop-budgeted\" \"mock-model\" (\"mock-model\") \"context\" "+quote(prior)+" "+quote("(1 100 70 30 0)")+" \"Change the IDE now\" true false 100000 false)";
            String history=text(nativeInvoke(utf(library),Files.readAllBytes(Paths.get(args[1])),utf(command),raw->{
                String req=text(raw);
                if(req.startsWith("[\"json-string\","))return utf(quote(req.substring(15,req.length()-1)));
                if(req.startsWith("[\"check\","))return utf("true");
                if(req.startsWith("[\"steering-peek\","))return utf("()");
                if(req.startsWith("[\"steering-pending\","))return utf("false");
                if(req.startsWith("[\"steering-open\",")||req.startsWith("[\"steering-ack\","))return utf("true");
                if(req.startsWith("[\"journal-save\",")){check(req.contains("previous conversation receipt"));journalWrites.incrementAndGet();return utf("true");}
                if(req.startsWith("[\"event\",")){if(req.contains("chat-usage"))usageEvents.incrementAndGet();return utf("true");}
                if(req.startsWith("[\"tool\",")){
                    check(req.contains("reload_ide"));tools.incrementAndGet();
                    String reloaded=uiWorker.submit(()->ui("","","chat-ide-agent-reload","apply",buffer)).get();
                    if(!(reloaded.contains("PASS Live IDE activated")&&reloaded.contains("Live JNI fixture")&&reloaded.contains("Partial streaming reply")&&reloaded.contains("Change the IDE now")))throw new AssertionError(reloaded);
                    return utf(quote("PASS Live IDE activated; existing chat and workspace retained"));
                }
                if(req.startsWith("[\"metered-response\",")){
                    check(req.contains("previous conversation receipt")&&req.contains("max_output_tokens"));
                    if(rounds.incrementAndGet()==1)return utf("(((\"{}\" \"function_call\" \"\" \"reload_ide\" \"{}\" \"call-reload\")) 70 30 100 \"completed\")");
                    check(req.contains("function_call_output")&&req.contains("call-reload")&&req.contains("PASS Live IDE activated"));
                    return utf("(((\"{}\" \"message\" \"Completed on same request\" \"\" \"\" \"\")) 80 20 100 \"completed\")");
                }
                throw new AssertionError(req);
            }));
            check(history.startsWith("[true,"));
            check(rounds.get()==2&&tools.get()==1&&usageEvents.get()>=2&&journalWrites.get()>=7);
            String finalView=uiWorker.submit(()->ui("","","chat-answer","Completed on same request",buffer)).get();
            check(finalView.contains("Live JNI fixture")&&finalView.contains("Change the IDE now")&&finalView.contains("Completed on same request"));
            System.out.println("Metered JNI agent survives live IDE reload with conversation history, journal and usage events (mock transport)");
        }finally{
            uiWorker.shutdownNow();
            try(var stream=Files.walk(root)){for(Path p:stream.sorted(java.util.Comparator.reverseOrder()).toList())Files.delete(p);}
        }
    }
    public static void main(String[] args)throws Exception {
        System.loadLibrary("lisp_studio_ide");
        String source="(defn service (gateway value) (gateway \"echo\" value))";
        AtomicInteger calls=new AtomicInteger();
        String result=text(nativeInvoke(utf(source),null,utf("(\"service\" \"éλ\")"),raw->{
            check(text(raw).equals("[\"echo\",\"éλ\"]"));calls.incrementAndGet();return utf("(\"success\" \"λ\" 42 true)");}));
        check(result.equals("[true,[\"success\",\"λ\",42,true]]"));check(calls.get()==1);
        result=text(nativeInvoke(utf(source),null,utf("(\"service\" \"x\")"),raw->utf("(error \"never evaluated\")")));
        check(result.equals("[true,[\"error\",\"never evaluated\"]]"));
        result=text(nativeInvoke(utf(source),null,utf("(\"service\" \"x\")"),raw->utf("(bad")));
        check(result.startsWith("[false,"));
        boolean exception=false;try{nativeInvoke(utf(source),null,utf("(\"service\" \"x\")"),raw->{throw new java.io.IOException("callback failed");});}catch(Exception e){exception=e.getMessage().equals("callback failed");}check(exception);
        System.out.println("6 generic Lisp service JNI checks passed");
        String library=new String(Files.readAllBytes(Paths.get(args[0])),StandardCharsets.UTF_8);
        AtomicInteger rounds=new AtomicInteger(), tools=new AtomicInteger(), diffs=new AtomicInteger();
        String history=text(nativeInvoke(utf(library),Files.readAllBytes(Paths.get(args[1])),utf("(\"assistant-develop\" \"mock-model\" \"context\" () \"question\" true false)"),raw->{
            String req=text(raw);
            if(req.startsWith("[\"json-string\","))return utf(quote(req.substring(15,req.length()-1)));
            if(req.startsWith("[\"check\","))return utf("true");
            if(req.startsWith("[\"event\",")){if(req.contains("chat-diff"))diffs.incrementAndGet();return utf("true");}
            if(req.startsWith("[\"tool\",")){check(req.contains("write_project_file"));tools.incrementAndGet();return utf(quote("Saved\nEDIT DIFF src/main.lisp\n+ code"));}
            if(req.startsWith("[\"response\",")){
                if(rounds.incrementAndGet()==1){check(req.contains("write_project_file"));return utf("((\"{}\" \"function_call\" \"\" \"write_project_file\" \"{}\" \"call-1\"))");}
                check(req.contains("function_call_output")&&req.contains("call-1")&&req.contains("Saved"));return utf("((\"{}\" \"message\" \"Done\" \"\" \"\" \"\"))");
            }
            throw new AssertionError(req);
        }));
        check(history.startsWith("[true,")&&history.contains("Done"));check(rounds.get()==2&&tools.get()==1&&diffs.get()==1);
        System.out.println("Native Lisp assistant JNI tool round trip passed (mock transport)");
        if(args.length>2)reloadDuringConversation(args,library);
    }
}
