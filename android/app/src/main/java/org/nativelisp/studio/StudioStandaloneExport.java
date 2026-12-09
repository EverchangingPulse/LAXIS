package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import org.json.JSONArray;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.security.KeyPairGenerator;
import java.security.KeyStore;
import java.security.PrivateKey;
import java.security.cert.Certificate;
import java.security.interfaces.RSAPrivateKey;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutorService;

/** Studio's Android picker and signer bridge for the independent app shell. */
final class StudioStandaloneExport {
    private static final int SAVE_APK=932, CHOOSE_KEY=933;
    private static final String POLICY="docs/standalone-app-plan.lxs";
    private static final String TEMPLATE="apk-template/laxis-runtime.apk";
    private static final String COUNTER="apk-template/counter.lxs";
    private static final String COUNTER_TEST="apk-template/counter-tests.lxs";
    private static final java.util.concurrent.locks.ReentrantLock FILES_GATE=new java.util.concurrent.locks.ReentrantLock();

    private static native byte[] nativeCompile(byte[] source);
    private static native byte[] nativePrepare(byte[] policy);
    private static native byte[] nativeNewProject(byte[] policy,byte[] name,byte[] descriptor,byte[] source,byte[] tests,byte[] previous);

    interface Host {
        String activeText();
        boolean beginProjectCreate();
        void finishProjectCreate(JSONArray model,String issue);
        void report(String text);
    }
    private final Activity activity;
    private final ExecutorService worker;
    private final Host host;
    private boolean running;
    private Plan pendingExternal;
    private boolean pendingExternalNative;
    private File pendingFile;
    private String pendingLabel;

    StudioStandaloneExport(Activity activity,ExecutorService worker,Host host){
        this.activity=activity;this.worker=worker;this.host=host;
    }

    private static final class Plan {
        final StandaloneApkPackager.Spec spec;
        final String prefix, icon;
        final List<String> assets;
        final byte[] program;
        Plan(JSONArray data)throws Exception {
            spec=new StandaloneApkPackager.Spec(data.getString(1),data.getString(2),data.getInt(3),data.getString(4));
            icon=data.getString(5);
            JSONArray paths=data.getJSONArray(6);
            assets=new ArrayList<>(paths.length());
            for(int i=0;i<paths.length();i++)assets.add(paths.getString(i));
            prefix=data.getString(7);program=utf(data.getString(8));
            if(!prefix.matches("projects/[a-z][a-z0-9-]{0,39}/")||program.length>256*1024)
                throw new IOException("Invalid standalone project bundle");
        }
    }

    private static byte[] utf(String text){return text.getBytes(StandardCharsets.UTF_8);}
    private static JSONArray response(byte[] bytes)throws Exception{
        if(bytes==null)throw new IOException("No verified standalone APK result");
        JSONArray response=new JSONArray(new String(bytes,StandardCharsets.UTF_8));
        if(!response.getBoolean(0))throw new IOException(response.getString(1));
        return response.getJSONArray(1);
    }
    private static String detail(Throwable failure){
        String message=failure.getMessage();
        return message==null?"Standalone APK operation failed":message;
    }

    private byte[] asset(String name,int limit)throws IOException{
        try(InputStream in=activity.getAssets().open(name);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            copy(in,out,limit);return out.toByteArray();
        }
    }
    private static void copy(InputStream in,OutputStream out,long max)throws IOException{
        if(in==null||out==null)throw new IOException("Could not open the selected Android document");
        byte[] chunk=new byte[16384];
        long total=0;
        for(int n;(n=in.read(chunk))!=-1;){
            total+=n;
            if(total>max)throw new IOException("Selected content exceeds the standalone APK size limit");
            out.write(chunk,0,n);
        }
    }

    void newCounter(){
        if(running){host.report("Wait for the current APK operation to finish.");return;}
        LinearLayout form=new LinearLayout(activity);
        form.setOrientation(LinearLayout.VERTICAL);
        int padding=(int)(16*activity.getResources().getDisplayMetrics().density);
        form.setPadding(padding,0,padding,padding);
        EditText project=field(form,"Project slug","counter");
        EditText name=field(form,"App name","LAXIS Counter");
        EditText id=field(form,"Android application ID","org.example.laxiscounter");
        new AlertDialog.Builder(activity).setTitle("New Android app · Counter").setView(form)
            .setNegativeButton("Cancel",null).setPositiveButton("Create",(d,w)->{
                String slug=project.getText().toString().trim(),label=name.getText().toString().trim(),
                    pkg=id.getText().toString().trim();
                if(!slug.matches("[a-z][a-z0-9-]{0,39}")){host.report("Use a lowercase project slug, for example counter.");return;}
                String model="(lxd (kind app) (name "+LispServices.form(slug)+")\n"+
                    "  (payload (standalone-app (id "+LispServices.form(pkg)+") (name "+LispServices.form(label)+
                    ") (version \"1.0.0\") (version-code 1) (assets ()) (permissions ()))))\n";
                String current=host.activeText();
                if(!host.beginProjectCreate())return;
                running=true;
                worker.execute(()->{
                    JSONArray created=null;String error=null;
                    try{
                        byte[] entry=asset(COUNTER,65536), test=asset(COUNTER_TEST,65536);
                        // The current project test prelude excludes its
                        // runnable entry, so the generated test suite loads it.
                        byte[] tests=utf("(load \"src/project-entry.lxs\")\n"+new String(test,StandardCharsets.UTF_8));
                        created=response(nativeNewProject(asset(POLICY,65536),utf(slug),utf(model),entry,tests,utf(current)));
                    }catch(Exception|LinkageError failure){error=detail(failure);}
                    JSONArray result=created;String trouble=error;
                    activity.runOnUiThread(()->{
                        running=false;
                        if(!activity.isDestroyed())host.finishProjectCreate(result,trouble);
                    });
                });
            }).show();
    }

    private EditText field(LinearLayout container,String hint,String value){
        TextView caption=new TextView(activity);caption.setText(hint);container.addView(caption);
        EditText editor=new EditText(activity);editor.setSingleLine(true);editor.setText(value);
        container.addView(editor);return editor;
    }

    void showBuild(){
        if(running){host.report("Wait for the current APK operation to finish.");return;}
        running=true;
        worker.execute(()->{
            try{
                // Read the template first so missing host tooling fails before
                // any signing key or destination is touched.
                try(InputStream in=activity.getAssets().open(TEMPLATE)){if(in.read()<0)throw new IOException("The standalone app template is empty");}
                Plan plan=new Plan(response(nativePrepare(asset(POLICY,65536))));
                activity.runOnUiThread(()->{
                    running=false;if(!activity.isDestroyed())chooseSigning(plan);
                });
            }catch(Exception|LinkageError failure){
                activity.runOnUiThread(()->{running=false;if(!activity.isDestroyed())host.report("APK preflight: "+detail(failure));});
            }
        });
    }

    private void chooseSigning(Plan plan){
        android.widget.CheckBox nativeMode=new android.widget.CheckBox(activity);
        nativeMode.setText("Native Release: compile and verify; never fall back to source");
        nativeMode.setChecked(false);
        new AlertDialog.Builder(activity).setTitle("Build standalone APK")
            .setMessage(plan.spec.label+"\n"+plan.spec.applicationId+"\nVersion "+plan.spec.versionName+
                " ("+plan.spec.versionCode+")\n\nTest signing keeps a key for this app in Studio on this device. To keep updates portable, use the same developer-controlled PKCS#12 key for every release.")
            .setView(nativeMode).setNegativeButton("Cancel",null)
            .setNeutralButton("Use my key…",(d,w)->{
                pendingExternal=plan;pendingExternalNative=nativeMode.isChecked();
                Intent file=new Intent(Intent.ACTION_OPEN_DOCUMENT);
                file.addCategory(Intent.CATEGORY_OPENABLE);
                file.setType("*/*");
                try{activity.startActivityForResult(file,CHOOSE_KEY);}
                catch(android.content.ActivityNotFoundException failure){pendingExternal=null;host.report("No Android document picker is installed.");}
            })
            .setPositiveButton("Test sign and build",(d,w)->build(plan,nativeMode.isChecked(),null,null)).show();
    }

    private static byte[] compileNative(byte[] source)throws IOException{
        byte[] response=nativeCompile(source);
        if(response==null||response.length<2)throw new IOException("No verified Native Release output");
        if(response[0]!=1)throw new IOException(new String(response,1,response.length-1,StandardCharsets.UTF_8));
        if(response.length>4*1024*1024+1)throw new IOException("Native Release image is too large");
        return Arrays.copyOfRange(response,1,response.length);
    }

    private KeyStore.PrivateKeyEntry testKey(String applicationId)throws Exception{
        KeyStore ks=KeyStore.getInstance("AndroidKeyStore");ks.load(null);
        String alias="laxis-app-test-v1:"+applicationId;
        if(!ks.containsAlias(alias)){
            KeyPairGenerator generator=KeyPairGenerator.getInstance(KeyProperties.KEY_ALGORITHM_RSA,"AndroidKeyStore");
            generator.initialize(new KeyGenParameterSpec.Builder(alias,KeyProperties.PURPOSE_SIGN|KeyProperties.PURPOSE_VERIFY)
                .setKeySize(2048).setDigests(KeyProperties.DIGEST_SHA256)
                .setSignaturePaddings(KeyProperties.SIGNATURE_PADDING_RSA_PKCS1).build());
            generator.generateKeyPair();
        }
        KeyStore.Entry value=ks.getEntry(alias,null);
        if(!(value instanceof KeyStore.PrivateKeyEntry))throw new IOException("The project's testing identity is unavailable");
        return (KeyStore.PrivateKeyEntry)value;
    }
    static KeyStore.PrivateKeyEntry externalKey(Activity activity,Uri uri,char[] password)throws Exception{
        byte[] encoded=null;
        try{
            try(InputStream in=activity.getContentResolver().openInputStream(uri);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                copy(in,out,1024*1024);encoded=out.toByteArray();
            }
            KeyStore store=KeyStore.getInstance("PKCS12");
            store.load(new ByteArrayInputStream(encoded),password);
            KeyStore.PrivateKeyEntry found=null;
            for(java.util.Enumeration<String> names=store.aliases();names.hasMoreElements();){
                String alias=names.nextElement();
                if(!store.isKeyEntry(alias))continue;
                java.security.Key value=store.getKey(alias,password);
                Certificate[] chain=store.getCertificateChain(alias);
                if(!(value instanceof RSAPrivateKey)||((RSAPrivateKey)value).getModulus().bitLength()<2048||
                   chain==null||chain.length==0)
                    throw new IOException("Choose a PKCS#12 with one RSA app-signing key of at least 2048 bits.");
                if(found!=null)throw new IOException("Choose a PKCS#12 containing just one private signing key.");
                found=new KeyStore.PrivateKeyEntry((PrivateKey)value,chain);
            }
            if(found==null)throw new IOException("No private signing key in that PKCS#12 file.");
            return found;
        }finally{
            if(encoded!=null)Arrays.fill(encoded,(byte)0);
            Arrays.fill(password,'\0');
        }
    }

    private Path safeAsset(Path workspace,String prefix,String relative)throws IOException{
        if(!relative.matches("assets/(?:[A-Za-z0-9_][A-Za-z0-9_.-]*/)*[A-Za-z0-9_][A-Za-z0-9_.-]*")||
           relative.length()>200)throw new IOException("Invalid APK asset path");
        Path cursor=workspace;
        for(Path component:java.nio.file.Paths.get(prefix+relative)){
            cursor=cursor.resolve(component);
            if(Files.isSymbolicLink(cursor))throw new IOException("APK assets may not use symbolic links");
        }
        if(!Files.isRegularFile(cursor,LinkOption.NOFOLLOW_LINKS))throw new IOException("An approved APK asset is missing: "+relative);
        return cursor;
    }

    private static byte[] readSmaller(Path path,int max)throws IOException{
        try(FileChannel input=FileChannel.open(path,StandardOpenOption.READ,LinkOption.NOFOLLOW_LINKS)){
            if(input.size()>max)throw new IOException("APK resource exceeds its file size limit");
            ByteBuffer data=ByteBuffer.allocate(max+1);
            while(data.hasRemaining()&&input.read(data)!=-1){}
            if(data.position()>max)throw new IOException("APK resource changed or exceeds its size limit");
            return Arrays.copyOf(data.array(),data.position());
        }
    }

    private static boolean same(Plan expected,Plan now){
        return expected.spec.applicationId.equals(now.spec.applicationId)&&expected.spec.label.equals(now.spec.label)&&
            expected.spec.versionCode==now.spec.versionCode&&expected.spec.versionName.equals(now.spec.versionName)&&
            expected.prefix.equals(now.prefix)&&expected.icon.equals(now.icon)&&expected.assets.equals(now.assets)&&
            Arrays.equals(expected.program,now.program);
    }

    private void build(Plan plan,boolean nativeMode,Uri external,char[] password){
        if(running){if(password!=null)Arrays.fill(password,'\0');host.report("An APK is already being built.");return;}
        running=true;
        host.report((nativeMode?"Compiling Native Release: ":"Building standalone ")+plan.spec.label+"…");
        worker.execute(()->{
            FILES_GATE.lock();
            File template=null,out=null;
            try{
                // Use the named project still open in Studio and the exact
                // bundle the user approved at the signing prompt.
                Plan now=new Plan(response(nativePrepare(asset(POLICY,65536))));
                if(!same(plan,now))throw new IOException("The project changed after review. Open Build APK again.");
                Path workspace=new File(activity.getFilesDir(),"workspace").toPath().toRealPath();
                Map<String,byte[]> assets=new LinkedHashMap<>();
                long total=0;
                for(String path:plan.assets){
                    byte[] content=readSmaller(safeAsset(workspace,plan.prefix,path),1024*1024);
                    total+=content.length;
                    if(total>8*1024*1024)throw new IOException("APK assets exceed 8 MiB");
                    assets.put(path,content);
                }
                byte[] icon=plan.icon.isEmpty()?null:readSmaller(safeAsset(workspace,plan.prefix,plan.icon),1024*1024);
                byte[] nativeArtifact=nativeMode?compileNative(plan.program):null;
                KeyStore.PrivateKeyEntry identity=external==null?testKey(plan.spec.applicationId):externalKey(activity,external,password);
                File directory=new File(activity.getCacheDir(),"standalone-exports");
                if(!directory.isDirectory()&&!directory.mkdirs())throw new IOException("Cannot create the APK output cache");
                template=File.createTempFile("runtime-", ".apk",directory);
                out=new File(directory,"app-"+java.util.UUID.randomUUID()+".apk");
                try(InputStream src=activity.getAssets().open(TEMPLATE);OutputStream dst=Files.newOutputStream(template.toPath())){
                    copy(src,dst,48*1024*1024);
                }
                StandaloneApkPackager.export(template,out,plan.spec,plan.program,nativeArtifact,assets,icon,
                    identity.getPrivateKey(),identity.getCertificate());
                File done=out;out=null;
                activity.runOnUiThread(()->{
                    running=false;
                    if(activity.isDestroyed()){done.delete();return;}
                    if(pendingFile!=null)pendingFile.delete();
                    pendingFile=done;pendingLabel=plan.spec.label;
                    Intent save=new Intent(Intent.ACTION_CREATE_DOCUMENT);
                    save.addCategory(Intent.CATEGORY_OPENABLE);
                    save.setType("application/vnd.android.package-archive");
                    save.putExtra(Intent.EXTRA_TITLE,plan.spec.applicationId+"-v"+plan.spec.versionCode+".apk");
                    try{activity.startActivityForResult(save,SAVE_APK);}
                    catch(android.content.ActivityNotFoundException failure){
                        pendingFile=null;pendingLabel=null;done.delete();host.report("No Android picker is installed to save the APK.");
                    }
                });
            }catch(Exception|LinkageError failure){
                activity.runOnUiThread(()->{running=false;if(!activity.isDestroyed())host.report("APK build failed: "+detail(failure));});
            }finally{
                if(password!=null)Arrays.fill(password,'\0');
                if(template!=null)template.delete();if(out!=null)out.delete();
                FILES_GATE.unlock();
            }
        });
    }

    boolean result(int request,int status,Intent data){
        if(request==CHOOSE_KEY){
            Plan pending=pendingExternal;boolean nativeMode=pendingExternalNative;pendingExternal=null;pendingExternalNative=false;
            if(pending==null||status!=Activity.RESULT_OK||data==null||data.getData()==null)return true;
            Uri uri=data.getData();
            EditText password=new EditText(activity);
            password.setSingleLine(true);
            password.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
            new AlertDialog.Builder(activity).setTitle("PKCS#12 password").setView(password)
                .setNegativeButton("Cancel",(d,w)->password.getText().clear())
                .setPositiveButton("Sign and build",(d,w)->{
                    android.text.Editable editable=password.getText();
                    char[] saved=new char[editable.length()];
                    android.text.TextUtils.getChars(editable,0,editable.length(),saved,0);
                    editable.clear();build(pending,nativeMode,uri,saved);
                }).show();
            return true;
        }
        if(request!=SAVE_APK)return false;
        File file=pendingFile;String label=pendingLabel;
        pendingFile=null;pendingLabel=null;
        if(file==null)return true;
        if(status!=Activity.RESULT_OK||data==null||data.getData()==null){file.delete();return true;}
        Uri uri=data.getData();
        worker.execute(()->{
            String message;
            try(InputStream in=Files.newInputStream(file.toPath());OutputStream out=activity.getContentResolver().openOutputStream(uri,"wt")){
                copy(in,out,64*1024*1024);
                message=label+" APK saved. Install it separately using Android Files.";
            }catch(Exception failure){message="Could not save the APK: "+detail(failure);}
            finally{file.delete();}
            String report=message;
            activity.runOnUiThread(()->{if(!activity.isDestroyed())host.report(report);});
        });
        return true;
    }
}
