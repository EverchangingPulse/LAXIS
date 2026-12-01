package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.UUID;

final class FilesystemDiagnostic {
    static final String[] STEPS={"mkdir","directory-exists","create-file","write","read","content-match","metadata","delete-file","file-absent","rmdir","directory-absent"};
    final Path directory;
    final String payload;
    FilesystemDiagnostic(Path downloads) {
        directory=downloads.resolve("native-lisp-fs-test-"+UUID.randomUUID());
        payload=UUID.randomUUID().toString();
    }
    private static String quote(String s){return "'"+s.replace("'","'\\''")+"'";}
    private static String pass(String name){return "printf '%s\\n' 'PASS "+name+"'; ";}
    String command(){
        return "(set -eu; d="+quote(directory.toString())+"; f=\"$d/test.txt\"; p="+quote(payload)+"; mkdir \"$d\"; "+pass("mkdir")+
            "trap 'rm -f -- \"$f\"; rmdir -- \"$d\" 2>/dev/null || true' EXIT; test -d \"$d\"; "+pass("directory-exists")+
            "(set -C; : > \"$f\"); test -f \"$f\"; "+pass("create-file")+
            "printf '%s' \"$p\" > \"$f\"; "+pass("write")+
            "actual=$(cat \"$f\"); printf 'READ %s\\n' \"$actual\"; "+pass("read")+
            "test \"$actual\" = \"$p\"; printf '%s' \"$p\" | cmp -s - \"$f\"; "+pass("content-match")+
            "ls -l \"$f\"; "+pass("metadata")+
            "rm -- \"$f\"; "+pass("delete-file")+"test ! -e \"$f\"; "+pass("file-absent")+
            "rmdir -- \"$d\"; "+pass("rmdir")+"test ! -e \"$d\"; trap - EXIT; "+pass("directory-absent")+")";
    }
    void verify(String result)throws IOException {
        String[] lines=result.split("\n",-1);int next=0;boolean read=false;
        for(int i=1;i<lines.length;i++){
            String line=lines[i];
            if(line.equals("READ "+payload))read=true;
            if(next<STEPS.length&&line.equals("PASS "+STEPS[next]))next++;
        }
        if(!result.endsWith("\n[exit 0]")||next!=STEPS.length||!read||!Files.notExists(directory,LinkOption.NOFOLLOW_LINKS))
            throw new IOException("Filesystem lifecycle failed: "+next+"/"+STEPS.length+" ordered checks; exact read="+read+"; cleanup="+Files.notExists(directory,LinkOption.NOFOLLOW_LINKS));
    }
    static String run(ProjectTools project,String shell,String command)throws Exception {return run(project,shell,command,15);}
    static String run(ProjectTools project,String shell,String command,int timeout)throws Exception {return project.shell(shell,command,timeout);}
    static void validateCall(String expected,String name,String command,int argumentCount)throws IOException {
        if(!"run_terminal".equals(name)||argumentCount!=1||!expected.equals(command))throw new IOException("Diagnostic command mismatch; no command executed");
    }
    static String receipt(){return UUID.randomUUID().toString();}
    static void verifyReply(String text,String payload,String receipt)throws IOException {
        if(!text.contains(payload)||!text.contains(receipt))throw new IOException("Model response did not contain both the read-back string and the tool receipt");
    }
    static String writeReport(Path downloads,String report)throws IOException {
        Path temp=Files.createTempFile(downloads,"native-lisp-diagnostic-",".pending");
        Path target=temp.resolveSibling(temp.getFileName().toString().replace(".pending",".txt"));
        try{Files.write(temp,report.getBytes(StandardCharsets.UTF_8));Files.move(temp,target);return target.toString();}
        finally{Files.deleteIfExists(temp);}
    }
}
