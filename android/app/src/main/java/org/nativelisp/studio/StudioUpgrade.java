package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.net.Uri;
import android.os.Build;
import android.text.TextUtils;
import android.widget.EditText;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.function.Consumer;
import java.util.stream.Stream;

/** Android I/O for the fixed, installed LAXIS Studio upgrade script. */
final class StudioUpgrade {
    private static final String REPO="https://github.com/EverchangingPulse/LAXIS.git";
    private static final String BRANCH="feature/studio-native-full-compiler";
    private static final String ROOT="android/app/src/main/assets/";
    private static final String POLICY="docs/studio-upgrade.lxs", BASELINE="studio-upgrade-baseline";
    private static final String[] COMPANIONS={"alien-git","math","sequence","editor","ui","bytecode"};
    private static final Set<String> UPDATABLE=new HashSet<>(Arrays.asList(ROOT+"studio.lxs",ROOT+"layout.lxd","ide/layout.lxd"));
    private static final List<String> STAGES=Arrays.asList("fetch","compile","boot","package","ready");
    private static final int PICK_KEY=934, SAVE_APK=935, MIB=1024*1024;
    private static native String nativeBoot(byte[] source,byte[] image,byte[] root);

    private final Activity activity;
    private final ExecutorService worker;
    private final Consumer<String> log;
    private final Runnable openTerminal;
    private final File installed;
    private Path pending;
    private String revision;
    private boolean running,pendingSigned;
    StudioUpgrade(Activity activity,ExecutorService worker,Consumer<String> log,Runnable openTerminal){
        this.activity=activity;this.worker=worker;this.log=log;this.openTerminal=openTerminal;
        installed=new File(activity.getApplicationInfo().sourceDir);
    }

    void open(){
        if(running){show("An upgrade task is already running.");return;}
        if(pending!=null){finished();return;}
        EditText branches=new EditText(activity);
        branches.setHint("Optional implementation branches, one per line");
        branches.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE);
        branches.setMaxLines(5);
        new AlertDialog.Builder(activity).setTitle("Studio updates")
            .setMessage(BRANCH+"\n\nLeave blank for the development branch only. With extra branches, Alien Git resolves dependencies in a private checkout and shows the pinned plan before composing. No merge or push reaches GitHub.")
            .setView(branches).setNegativeButton("Cancel",null).setPositiveButton("Prepare",(d,w)->{
                try{
                    List<String> selected=new ArrayList<>();
                    for(String line:branches.getText().toString().split("\\r?\\n")){
                        String name=line.trim();if(name.isEmpty()||name.equals(BRANCH)||selected.contains(name))continue;
                        requireBranch(name);
                        if(selected.size()>=8)throw new IOException("Select at most eight implementation branches.");
                        selected.add(name);
                    }
                    start(selected);
                }catch(IOException failure){show(detail(failure));}
            }).show();
    }

    private void start(List<String> selected){
        if(running)return;running=true;openTerminal.run();
        worker.execute(()->{
            Path work=null;Path output=null;
            try{
                if(activity.getApplicationInfo().splitSourceDirs!=null&&activity.getApplicationInfo().splitSourceDirs.length!=0)
                    throw new IOException("An installed split APK cannot be used as an upgrade template.");
                String baseline=new String(asset(BASELINE,192),StandardCharsets.US_ASCII);
                if(!baseline.matches("LAXIS-UPGRADE-1\\n[0-9a-f]{64}\\n(?:[0-9a-f]{40}|[0-9a-f]{64})\\n"))
                    throw new IOException("Install a Studio build with an upgrade baseline first.");
                String[] provenance=baseline.split("\n");
                String expected=provenance[1],state="start",actual=expected,changed="no",commit="",targetTree="";
                work=Files.createTempDirectory(activity.getCacheDir().toPath(),"studio-upgrade-");
                Files.write(work.resolve("upgrade.lxs"),asset(POLICY,64*1024),StandardOpenOption.CREATE_NEW);
                Path nativeCli=Paths.get(activity.getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so");
                Path inputs=work.resolve("candidate");
                Map<String,String> environment=upgradeGit(work,nativeCli);
                if(!selected.isEmpty()){
                    Files.write(work.resolve("alien.lxs"),asset("native-startup/src/lib/alien-git.lxs",256*1024),StandardOpenOption.CREATE_NEW);
                    Files.write(work.resolve("upgrade-alien.lxs"),asset("docs/studio-upgrade-alien.lxs",64*1024),StandardOpenOption.CREATE_NEW);
                }
                byte[] source=null,layout=null,image=null;
                try(PersistentShell shell=PersistentShell.studioUpgrade("/system/bin/sh",work,nativeCli,environment)){
                    for(String allowed:STAGES){
                        String next=step(shell,state,expected,actual,changed);
                        if(!allowed.equals(next))throw new IOException("Unexpected LAXIS upgrade stage.");
                        switch(next){
                            case "fetch":
                                phase("Checking the development branch in a fresh checkout");
                                checked(shell,"git -c core.hooksPath=/dev/null -c core.autocrlf=false clone --quiet --single-branch --no-tags --branch "+quote(BRANCH)+" "+quote(REPO)+" checkout"
                                    +" && git -C checkout rev-parse --verify HEAD > revision && git -C checkout ls-tree -rz --full-tree HEAD > tree && git -C checkout log --format=%T HEAD > ancestors",120);
                                commit=new String(read(work.resolve("revision"),100),StandardCharsets.US_ASCII).trim();
                                if(!commit.matches("(?:[0-9a-f]{40}|[0-9a-f]{64})"))throw new IOException("Unexpected Git commit ID.");
                                String[] ancestors=new String(read(work.resolve("ancestors"),2*MIB),StandardCharsets.US_ASCII).split("\n");
                                targetTree=ancestors[0];
                                if(!targetTree.matches("(?:[0-9a-f]{40}|[0-9a-f]{64})")||!Arrays.asList(ancestors).contains(provenance[2]))
                                    throw new IOException("The installed Studio tree is not in this branch's history. Refusing a rollback or unrelated source.");
                                phase("Fetched "+commit.substring(0,12));
                                if(!selected.isEmpty()){
                                    commit=compose(shell,work,commit,selected);
                                    checked(shell,"git -C checkout ls-tree -rz --full-tree HEAD > tree",60);
                                }
                                actual=protectedFingerprint(read(work.resolve("tree"),2*MIB));
                                if(actual.equals(expected)){
                                    source=read(work.resolve("checkout").resolve(ROOT+"studio.lxs"),MIB);
                                    layout=read(work.resolve("checkout").resolve(ROOT+"layout.lxd"),128*1024);
                                    if(!Arrays.equals(layout,read(work.resolve("checkout/ide/layout.lxd"),128*1024)))
                                        throw new IOException("The two Studio layout sources differ.");
                                    changed=Arrays.equals(source,asset("studio.lxs",MIB))&&Arrays.equals(layout,asset("layout.lxd",128*1024))?"no":"yes";
                                }
                                break;
                            case "compile":
                                phase("Compiling the exact Studio source with the bundled LAXIS compiler");
                                Files.createDirectories(inputs.resolve("src/lib"));
                                Files.write(inputs.resolve("studio.lxs"),source,StandardOpenOption.CREATE_NEW);
                                for(String name:COMPANIONS){
                                    String path="src/lib/"+name+".lxs";
                                    Files.write(inputs.resolve(path),asset("native-startup/"+path,256*1024),StandardOpenOption.CREATE_NEW);
                                }
                                checked(shell,"cd candidate && lisp eval '(compile-file \"studio.lxs\")'",1800);
                                image=read(inputs.resolve("studio.lxc"),4*MIB);
                                String magic=new String(image,0,Math.min(image.length,8),StandardCharsets.US_ASCII);
                                if(!magic.equals("LAXAOT2\n")&&!(magic.equals("LAXAOT1\n")&&image.length<=MIB))
                                    throw new IOException("The compiler did not produce an authenticated native image.");
                                break;
                            case "boot":
                                phase("Cold-starting the candidate in a disposable workspace");
                                Files.createDirectories(inputs.resolve("boot-check/ide"));
                                Files.write(inputs.resolve("boot-check/ide/layout.lxd"),layout,StandardOpenOption.CREATE_NEW);
                                Files.write(inputs.resolve("boot-check/ide/layout-active.lxd"),layout,StandardOpenOption.CREATE_NEW);
                                String boot=nativeBoot(source,image,utf(inputs.toString()));
                                if(boot==null||!boot.isEmpty())throw new IOException("Candidate could not start: "+boot);
                                break;
                            case "package":
                                phase("Rebuilding the unsigned APK without changing its Android code or identity");
                                output=Files.createTempFile(activity.getCacheDir().toPath(),"studio-update-slot-",".apk");
                                Files.delete(output);
                                Map<String,byte[]> assets=new LinkedHashMap<>();
                                assets.put("assets/studio.lxs",source);assets.put("assets/layout.lxd",layout);
                                assets.put("assets/native-startup/studio.lxc",image);
                                assets.put("assets/studio-upgrade-baseline",utf("LAXIS-UPGRADE-1\n"+expected+"\n"+targetTree+"\n"));
                                ApkPackager.upgradeStudio(installed,output.toFile(),assets);
                                requireIdentity(output,false);
                                break;
                            case "ready": break;
                            default: throw new IOException("Unrecognized upgrade stage");
                        }
                        state=next;
                    }
                }
                final Path artifact=output;output=null;
                final String shortSha=commit.substring(0,12);
                activity.runOnUiThread(()->{
                    running=false;if(activity.isDestroyed()){delete(artifact);return;}
                    delete(pending);pending=artifact;pendingSigned=false;revision=shortSha;
                    phase("Verified Studio update from "+shortSha+". Choose whether to sign.");
                    finished();
                });
            }catch(Exception|LinkageError failure){
                final String message=detail(failure);
                activity.runOnUiThread(()->{running=false;if(!activity.isDestroyed())show(message);});
            }finally{delete(output);deleteTree(work);}
        });
    }

    private Map<String,String> upgradeGit(Path work,Path nativeCli)throws IOException{
        Path tools=Files.createDirectory(work.resolve("git-tools")),libs=nativeCli.getParent();
        Path git=libs.resolve("libnativelisp_git.so"),https=libs.resolve("libnativelisp_git_https.so");
        if(!Files.isExecutable(git)||!Files.isExecutable(https))throw new IOException("This APK does not contain bundled Git.");
        Files.createSymbolicLink(tools.resolve("git"),git);
        Files.createSymbolicLink(tools.resolve("git-remote-https"),https);
        Path cert=tools.resolve("ca.pem");
        Files.write(cert,asset("git-ca.pem",512*1024),StandardOpenOption.CREATE_NEW);
        Path tmp=Files.createDirectory(work.resolve("tmp"));
        Map<String,String> config=new HashMap<>();
        config.put("PATH",tools+":/system/bin:/system/xbin");
        config.put("NATIVE_GIT",git.toString());config.put("GIT_EXEC_PATH",tools.toString());
        config.put("GIT_SSL_CAINFO",cert.toString());config.put("GIT_TERMINAL_PROMPT","0");
        config.put("GIT_CONFIG_NOSYSTEM","1");config.put("GIT_CONFIG_GLOBAL","/dev/null");
        config.put("GIT_ATTR_NOSYSTEM","1");config.put("GIT_CONFIG_COUNT","0");
        config.put("GIT_AUTHOR_NAME","Studio upgrade");config.put("GIT_COMMITTER_NAME","Studio upgrade");
        config.put("GIT_AUTHOR_EMAIL","upgrade@laxis.invalid");config.put("GIT_COMMITTER_EMAIL","upgrade@laxis.invalid");
        config.put("TMPDIR",tmp.toString());return config;
    }

    static void requireBranch(String name)throws IOException{
        if(!name.matches("[A-Za-z0-9][A-Za-z0-9._/-]{0,119}")||name.contains("..")||name.contains("//")
            ||name.endsWith("/")||name.endsWith(".")||name.endsWith(".lock")||name.contains("/."))
            throw new IOException("Invalid implementation branch name.");
    }
    private static String sexpStrings(Collection<String> values){
        StringBuilder text=new StringBuilder("(");
        for(String value:values)text.append('"').append(value).append('"').append(' ');
        return text.append(')').toString();
    }
    private static String alienTask(PersistentShell shell,String task,String... values)throws Exception{
        String command="lisp call-task upgrade-alien.lxs "+task;
        for(String value:values)command+=" "+quote(value);
        return checked(shell,command,60);
    }
    private String compose(PersistentShell shell,Path work,String base,List<String> extra)throws Exception{
        List<String> requested=new ArrayList<>();requested.add(BRANCH);requested.addAll(extra);
        Map<String,String> pins=new LinkedHashMap<>();
        ArrayDeque<String> queue=new ArrayDeque<>(requested);
        StringBuilder graph=new StringBuilder("(");
        while(!queue.isEmpty()){
            String branch=queue.removeFirst();if(pins.containsKey(branch))continue;
            requireBranch(branch);
            if(pins.size()>=16)throw new IOException("Too many Alien Git branch dependencies.");
            String ref="refs/heads/"+branch,qref=quote(ref);
            if(!branch.equals(BRANCH))checked(shell,"git -C checkout fetch --quiet --no-tags origin "+quote(ref+":"+ref),120);
            String lines=checked(shell,"git -C checkout show -s --format=%H%n%ct "+qref,60);
            String[] pair=lines.split("\n");
            if(pair.length!=2||!pair[0].matches("(?:[0-9a-f]{40}|[0-9a-f]{64})")||!pair[1].matches("[0-9]{1,14}"))
                throw new IOException("Invalid implementation branch snapshot.");
            if(branch.equals(BRANCH)&&!base.equals(pair[0]))throw new IOException("The upgrade base moved during preparation.");
            pins.put(branch,pair[0]);
            checked(shell,"if git -C checkout cat-file -e "+quote(pair[0]+":.gitdep")+" 2>/dev/null; then git -C checkout cat-file blob "
                +quote(pair[0]+":.gitdep")+" > manifest; else printf '(depends)\n' > manifest; fi",60);
            String manifest=new String(read(work.resolve("manifest"),4096),StandardCharsets.UTF_8);
            String resolved=alienTask(shell,"upgrade-alien-deps",manifest);
            List<String> dependencies=new ArrayList<>();
            if(!resolved.equals("none"))for(String dependency:resolved.split("\n")){
                requireBranch(dependency);
                if(dependencies.size()>=16)throw new IOException("Too many .gitdep entries.");
                dependencies.add(dependency);queue.addLast(dependency);
            }
            graph.append("(\"").append(branch).append("\" ").append(sexpStrings(dependencies))
                .append(" \"").append(pair[0]).append("\" ").append(pair[1]).append(") ");
        }
        String ordered=alienTask(shell,"upgrade-alien-preview",sexpStrings(requested),graph.append(')').toString());
        List<String> order=Arrays.asList(ordered.split("\n"));
        Set<String> seen=new HashSet<>();
        StringBuilder review=new StringBuilder("Alien Git will compose these pinned commits, in this order:\n");
        for(String name:order){
            if(!seen.add(name)||!pins.containsKey(name))throw new IOException("Invalid Alien Git plan.");
            review.append("\n").append(name).append(" · ").append(pins.get(name).substring(0,12));
        }
        if(!seen.containsAll(requested)||seen.size()!=pins.size())throw new IOException("Incomplete Alien Git plan.");
        if(!approve(review.toString()))throw new IOException("Alien Git composition cancelled; no APK was built.");
        String command=alienTask(shell,"upgrade-alien-compose",base,sexpStrings(order),graph.toString());
        phase("Applying the approved Alien Git plan in the private checkout");
        checked(shell,"cd checkout && "+command,120);
        checked(shell,"git -C checkout checkout --quiet --detach refs/alien/workspaces/studio-upgrade/current",60);
        String commit=checked(shell,"git -C checkout rev-parse --verify HEAD",60);
        if(!commit.matches("(?:[0-9a-f]{40}|[0-9a-f]{64})"))throw new IOException("Invalid composed commit ID.");
        return commit;
    }
    private boolean approve(String text)throws Exception{
        java.util.concurrent.CompletableFuture<Boolean> answer=new java.util.concurrent.CompletableFuture<>();
        activity.runOnUiThread(()->{
            if(activity.isDestroyed()||activity.isFinishing()){answer.complete(false);return;}
            new AlertDialog.Builder(activity).setTitle("Review Alien Git composition")
                .setMessage(text+"\n\nNothing is pushed or merged on GitHub.")
                .setNegativeButton("Cancel",(d,w)->answer.complete(false))
                .setPositiveButton("Compose and build",(d,w)->answer.complete(true))
                .setOnCancelListener(d->answer.complete(false)).show();
        });
        try{return answer.get(180,java.util.concurrent.TimeUnit.SECONDS);}
        catch(java.util.concurrent.TimeoutException timeout){answer.complete(false);return false;}
    }

    private static String quote(String value){return "'"+value.replace("'","'\\''")+"'";}
    private static byte[] utf(String value){return value.getBytes(StandardCharsets.UTF_8);}
    private static String detail(Throwable t){return t.getMessage()==null?"Studio upgrade failed":t.getMessage();}
    private static String checked(PersistentShell shell,String cmd,int seconds)throws Exception{
        String result=shell.execute("("+cmd+")",seconds,cmd.length()>7900?131072:16384,null);
        int start=result.indexOf('\n'),end=result.lastIndexOf('\n');
        if(start<0||end<=start||!result.endsWith("[exit 0]"))
            throw new IOException(start>=0?result.substring(start+1).trim():result);
        return result.substring(start+1,end).trim();
    }
    private static String step(PersistentShell shell,String state,String expected,String actual,String changed)throws Exception{
        return checked(shell,"lisp call-task upgrade.lxs studio-upgrade-plan "+quote(state)+" "+quote(expected)+" "+quote(actual)+" "+quote(changed),30);
    }
    private void phase(String line){activity.runOnUiThread(()->{if(!activity.isDestroyed())log.accept(line);});}
    private void show(String line){phase(line);if(!activity.isDestroyed())new AlertDialog.Builder(activity)
        .setTitle("Studio upgrade").setMessage(line).setPositiveButton("OK",null).show();}
    private byte[] asset(String name,int limit)throws IOException{
        try(InputStream in=activity.getAssets().open(name)){return bounded(in,limit);}
    }
    private static byte[] read(Path path,int limit)throws IOException{
        if(!Files.isRegularFile(path,LinkOption.NOFOLLOW_LINKS)||Files.size(path)>limit)
            throw new IOException("Invalid upgrade input: "+path.getFileName());
        try(InputStream in=Files.newInputStream(path)){return bounded(in,limit);}
    }
    private static byte[] bounded(InputStream in,int max)throws IOException{
        ByteArrayOutputStream data=new ByteArrayOutputStream();byte[] buffer=new byte[16384];
        for(int n;(n=in.read(buffer))!=-1;){if(n>max-data.size())throw new IOException("Upgrade input exceeds its size limit");data.write(buffer,0,n);}
        return data.toByteArray();
    }
    static String protectedFingerprint(byte[] records)throws Exception{
        MessageDigest sha=MessageDigest.getInstance("SHA-256");
        Set<String> seen=new HashSet<>();
        if(records.length==0||records[records.length-1]!=0)throw new IOException("Invalid Git tree");
        for(int start=0,end=0,tab=-1;end<records.length;end++){
            if(records[end]=='\t'&&tab<0)tab=end;
            else if(records[end]==0){
                if(tab<=start||tab+1>=end)throw new IOException("Malformed Git tree entry");
                String name=new String(records,tab+1,end-tab-1,StandardCharsets.UTF_8);
                if(UPDATABLE.contains(name)){
                    String meta=new String(records,start,tab-start,StandardCharsets.US_ASCII);
                    if(!meta.matches("100644 blob (?:[0-9a-f]{40}|[0-9a-f]{64})")||!seen.add(name))
                        throw new IOException("Invalid Studio source or layout in the branch.");
                }else if(!".gitdep".equals(name))sha.update(records,start,end-start+1);
                start=end+1;tab=-1;
            }
        }
        if(!seen.equals(UPDATABLE))throw new IOException("Missing Studio source or layout.");
        StringBuilder text=new StringBuilder();for(byte digit:sha.digest())text.append(String.format(Locale.ROOT,"%02x",digit&255));
        return text.toString();
    }

    private void finished(){
        if(pendingSigned){
            new AlertDialog.Builder(activity).setTitle("Signed Studio update · "+revision)
                .setMessage("The APK matches the installed signing certificate.")
                .setNegativeButton("Cancel",null).setPositiveButton("Save signed APK",(d,w)->save(true)).show();return;
        }
        new AlertDialog.Builder(activity).setTitle("Studio update · "+revision)
            .setMessage("Native startup verified. To install over the current Studio, sign using the original PKCS#12 key. You can also save an unsigned copy.")
            .setNegativeButton("Cancel",null).setNeutralButton("Save unsigned",(d,w)->save(false))
            .setPositiveButton("Select original key…",(d,w)->picker(Intent.ACTION_OPEN_DOCUMENT,PICK_KEY,"*/*",null)).show();
    }
    private void picker(String action,int request,String type,String name){
        Intent intent=new Intent(action).addCategory(Intent.CATEGORY_OPENABLE).setType(type);
        if(name!=null)intent.putExtra(Intent.EXTRA_TITLE,name);
        try{activity.startActivityForResult(intent,request);}catch(android.content.ActivityNotFoundException failure){show("Android document picker is unavailable.");}
    }
    private void save(boolean signed){
        picker(Intent.ACTION_CREATE_DOCUMENT,SAVE_APK,"application/vnd.android.package-archive",
            "LAXIS-Studio-"+revision+(signed?"-signed.apk":"-unsigned.apk"));
    }

    boolean result(int request,int status,Intent data){
        if(request!=PICK_KEY&&request!=SAVE_APK)return false;
        if(pending==null||status!=Activity.RESULT_OK||data==null||data.getData()==null)return true;
        Uri uri=data.getData();
        if(request==PICK_KEY){
            EditText password=new EditText(activity);
            password.setSingleLine(true);password.setSaveEnabled(false);
            password.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
            new AlertDialog.Builder(activity).setTitle("Original PKCS#12 password").setView(password)
                .setNegativeButton("Cancel",(d,w)->password.getText().clear()).setPositiveButton("Sign",(d,w)->{
                    char[] secret=new char[password.length()];TextUtils.getChars(password.getText(),0,secret.length,secret,0);
                    password.getText().clear();sign(uri,secret);
                }).setOnCancelListener(d->password.getText().clear()).show();
        }else{
            final Path export=pending;pending=null;running=true;
            worker.execute(()->{
                String message;
                try(InputStream in=Files.newInputStream(export);OutputStream out=activity.getContentResolver().openOutputStream(uri,"wt")){
                    if(out==null)throw new IOException("Android could not open the selected destination.");
                    byte[] buf=new byte[16384];for(int n;(n=in.read(buf))!=-1;)out.write(buf,0,n);
                    message="Studio APK saved. No installation was started.";
                }catch(Exception failure){message=detail(failure);}
                finally{delete(export);}
                String result=message;activity.runOnUiThread(()->{running=false;if(!activity.isDestroyed())show(result);});
            });
        }
        return true;
    }
    private void sign(Uri uri,char[] password){
        if(running||pending==null){Arrays.fill(password,'\0');return;}
        running=true;final Path unsigned=pending;
        worker.execute(()->{
            Path signed=null;
            try{
                KeyStore.PrivateKeyEntry key=StudioStandaloneExport.externalKey(activity,uri,password);
                Signature active=onlySigner(activity.getPackageManager().getPackageInfo(activity.getPackageName(),signingFlags()));
                if(!MessageDigest.isEqual(active.toByteArray(),key.getCertificate().getEncoded()))
                    throw new IOException("This key does not match the installed Studio. No signed APK was saved.");
                StandaloneApkPackager.checkSigner(key.getPrivateKey(),key.getCertificate());
                signed=Files.createTempFile(activity.getCacheDir().toPath(),"studio-update-signed-",".apk");
                ApkPackager.sign(unsigned.toFile(),signed.toFile(),key.getPrivateKey(),key.getCertificate());
                requireIdentity(signed,true);
                final Path complete=signed;signed=null;
                activity.runOnUiThread(()->{
                    running=false;if(activity.isDestroyed()){delete(complete);delete(unsigned);return;}
                    delete(unsigned);pending=complete;pendingSigned=true;save(true);
                });
            }catch(Exception failure){
                String message=detail(failure);activity.runOnUiThread(()->{running=false;if(!activity.isDestroyed())show(message);});
            }finally{Arrays.fill(password,'\0');delete(signed);}
        });
    }

    private void requireIdentity(Path apk,boolean signature)throws Exception{
        PackageManager manager=activity.getPackageManager();
        PackageInfo running=manager.getPackageInfo(activity.getPackageName(),signature?signingFlags():0);
        PackageInfo candidate=manager.getPackageArchiveInfo(apk.toString(),signature?signingFlags():0);
        if(candidate==null||!running.packageName.equals(candidate.packageName)||version(running)!=version(candidate))
            throw new IOException("Candidate Android package identity or version differs from installed Studio.");
        if(signature&&!MessageDigest.isEqual(onlySigner(running).toByteArray(),onlySigner(candidate).toByteArray()))
            throw new IOException("Signed APK did not verify as an update to installed Studio.");
    }
    private static long version(PackageInfo info){return Build.VERSION.SDK_INT>=28?info.getLongVersionCode():info.versionCode;}
    private static int signingFlags(){return Build.VERSION.SDK_INT>=28?PackageManager.GET_SIGNING_CERTIFICATES:PackageManager.GET_SIGNATURES;}
    private static Signature onlySigner(PackageInfo info)throws IOException{
        Signature[] values=Build.VERSION.SDK_INT>=28&&info.signingInfo!=null?info.signingInfo.getApkContentsSigners():info.signatures;
        if(values==null||values.length!=1)throw new IOException("Expected one APK signing certificate.");
        return values[0];
    }
    private static void delete(Path p){if(p!=null)try{Files.deleteIfExists(p);}catch(IOException ignored){}}
    private static void deleteTree(Path p){
        if(p!=null)try(Stream<Path> files=Files.walk(p)){files.sorted(Comparator.reverseOrder()).forEach(StudioUpgrade::delete);}catch(IOException ignored){}
    }
}
