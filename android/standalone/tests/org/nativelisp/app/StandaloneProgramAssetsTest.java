package org.nativelisp.app;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.Comparator;
import java.util.stream.Stream;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/** Host-JVM gate for fail-closed executable selection from an installed APK. */
public final class StandaloneProgramAssetsTest {
    private static int assertions;
    private static final String SOURCE = "assets/app.lxs", IMAGE = "assets/app.lxc";
    private static final byte[] PROGRAM = utf("(defn dispatch (event argument state) state)");
    private static final byte[] COMPILED = utf("predicate-image-payload-for-routing-test");
    private static final byte[] EVENT = utf("increment"), ARGUMENT = utf("caffè 🦎");
    private static final byte[] STATE = utf("(42)");
    private static final byte[] SOURCED = utf("[true,\"interpreted\"]");
    private static final byte[] NATIVE = utf("[true,\"compiled\"]");
    private static final byte[] FAILURE = utf("[false,\"Verified image rejected\"]");

    private static byte[] utf(String value) { return value.getBytes(StandardCharsets.UTF_8); }
    private static void check(boolean passed, String why) {
        if (!passed) throw new AssertionError(why);
        ++assertions;
    }
    private static void same(byte[] actual, byte[] expected, String what) {
        check(Arrays.equals(actual,expected),what+" payload changed");
    }
    private interface Attempt { void run() throws Exception; }
    private static void reject(Attempt attempt,String message) throws Exception {
        try { attempt.run(); }
        catch (IOException expected) {
            check(message.isEmpty() || expected.getMessage().contains(message),"Unexpected exception: "+expected);
            return;
        }
        throw new AssertionError("Expected IOException: "+message);
    }

    private static final class Entry {
        final String path;
        final byte[] bytes;
        final boolean stored;
        Entry(String path, byte[] bytes, boolean stored) {
            this.path = path;
            this.bytes = bytes;
            this.stored = stored;
        }
    }

    private static void apk(Path path, Entry... entries) throws IOException {
        try (ZipOutputStream archive = new ZipOutputStream(Files.newOutputStream(path))) {
            for (Entry content : entries) {
                ZipEntry entry = new ZipEntry(content.path);
                if (content.stored) {
                    CRC32 checksum = new CRC32();
                    checksum.update(content.bytes);
                    entry.setMethod(ZipEntry.STORED);
                    entry.setSize(content.bytes.length);
                    entry.setCrc(checksum.getValue());
                }
                archive.putNextEntry(entry);
                archive.write(content.bytes);
                archive.closeEntry();
            }
        }
    }

    private static Entry src() { return new Entry(SOURCE,PROGRAM,false); }
    private static Entry image(byte[] bytes) { return new Entry(IMAGE,bytes,false); }

    private static StandaloneProgramAssets load(Path file) throws IOException {
        return StandaloneProgramAssets.load(file.toFile());
    }

    private static class Spy implements StandaloneProgramAssets.Renderer {
        int interpreted, compiled;
        byte[] response = NATIVE;
        boolean missingNativeEntry;
        public byte[] source(byte[] code, byte[] event, byte[] argument, byte[] state) {
            ++interpreted;
            same(code,PROGRAM,"Interpreted source");
            same(event,EVENT,"Interpreted event");
            same(argument,ARGUMENT,"Interpreted argument");
            same(state,STATE,"Interpreted state");
            return SOURCED;
        }
        public byte[] compiled(byte[] code, byte[] image, byte[] event, byte[] argument, byte[] state) {
            ++compiled;
            same(code,PROGRAM,"Verified source");
            check(image.length>0,"Empty image reached the compiled runtime");
            same(event,EVENT,"Compiled event");
            same(argument,ARGUMENT,"Compiled argument");
            same(state,STATE,"Compiled state");
            if (missingNativeEntry) throw new UnsatisfiedLinkError("simulated missing compiled JNI method");
            return response;
        }
    }

    private static byte[] dispatch(StandaloneProgramAssets program, Spy spy) {
        return program.render(spy,EVENT,ARGUMENT,STATE);
    }

    private static int count(byte[] bytes, byte[] needle, byte[] replacement) {
        int edits=0;
        for (int i=0;i+needle.length<=bytes.length;++i) {
            boolean matches=true;
            for (int k=0;k<needle.length;++k) if (bytes[i+k]!=needle[k]) {matches=false;break;}
            if (matches) {
                ++edits;
                System.arraycopy(replacement,0,bytes,i,replacement.length);
                i+=needle.length-1;
            }
        }
        return edits;
    }

    public static void main(String[] args) throws Exception {
        Path scratch=Files.createTempDirectory("laxis-installed-profile-");
        try {
            Path artifact=scratch.resolve("candidate.apk");
            apk(artifact,src(),new Entry("assets/project/app.lxc",utf("other asset"),false));
            StandaloneProgramAssets interpreted=load(artifact);
            Spy onlySource=new Spy();
            same(dispatch(interpreted,onlySource),SOURCED,"Source route response");
            check(onlySource.interpreted==1&&onlySource.compiled==0,"Absent image must select the source route only");

            apk(artifact,src(),image(COMPILED));
            StandaloneProgramAssets nativeApp=load(artifact);
            Spy exactNative=new Spy() {
                public byte[] compiled(byte[] code,byte[] image,byte[] event,byte[] argument,byte[] state) {
                    same(image,COMPILED,"Bundled executable bytes");
                    return super.compiled(code,image,event,argument,state);
                }
            };
            same(dispatch(nativeApp,exactNative),NATIVE,"Compiled route response");
            check(exactNative.compiled==1&&exactNative.interpreted==0,"Present image must select only native");

            // A structurally readable ZIP entry with invalid executable
            // bytes is the native verifier's job. The UI adapter must not
            // try the source route after either a normal error or a link error.
            apk(artifact,src(),image(utf("not an executable")));
            StandaloneProgramAssets invalidExecutable=load(artifact);
            Spy failure=new Spy();
            failure.response=FAILURE;
            same(dispatch(invalidExecutable,failure),FAILURE,"Compiled diagnostic");
            check(failure.compiled==1&&failure.interpreted==0,"Rejected executable fell back to source");
            failure.response=null;
            check(dispatch(invalidExecutable,failure)==null,"Invalid native reply was not passed through for validation");
            check(failure.compiled==2&&failure.interpreted==0,"Malformed native reply fell back to source");
            failure.missingNativeEntry=true;
            try {
                dispatch(invalidExecutable,failure);
                throw new AssertionError("Expected missing compiled JNI symbol to fail");
            } catch (UnsatisfiedLinkError intended) {
                check(failure.compiled==3&&failure.interpreted==0,"Missing compiled JNI symbol fell back to source");
            }

            apk(artifact,src(),image(new byte[0]));
            reject(()->load(artifact),"compiled LAXIS image");
            apk(artifact,src(),image(new byte[StandaloneProgramAssets.MAX_COMPILED_BYTES+1]));
            reject(()->load(artifact),"compiled LAXIS image");
            apk(artifact,src(),image(new byte[StandaloneProgramAssets.MAX_COMPILED_BYTES]));
            Spy maximum=new Spy();
            dispatch(load(artifact),maximum);
            check(maximum.compiled==1&&maximum.interpreted==0,"Exact maximum image did not route natively");

            apk(artifact,src(),new Entry(IMAGE+"/",new byte[0],false));
            reject(()->load(artifact),"compiled LAXIS image");
            apk(artifact,src(),new Entry(IMAGE+"/child",utf("not a file"),false));
            reject(()->load(artifact),"compiled LAXIS image");

            apk(artifact,src(),new Entry(IMAGE,COMPILED,true));
            byte[] corrupt=Files.readAllBytes(artifact), edited=COMPILED.clone();
            edited[edited.length-1]^=1;
            check(count(corrupt,COMPILED,edited)==1,"Bad CRC fixture didn't corrupt exactly the image data");
            Files.write(artifact,corrupt);
            reject(()->load(artifact),"compiled LAXIS image");

            apk(artifact,src(),image(COMPILED),new Entry("assets/dup.lxc",utf("second image"),false));
            byte[] duplicate=Files.readAllBytes(artifact);
            check(count(duplicate,utf("assets/dup.lxc"),utf(IMAGE))==2,"Duplicate fixture didn't rename both headers");
            Files.write(artifact,duplicate);
            reject(()->load(artifact),"compiled LAXIS image");

            apk(artifact,image(COMPILED));
            reject(()->load(artifact),"no LAXIS source");
            apk(artifact,new Entry(SOURCE,new byte[0],false),image(COMPILED));
            reject(()->load(artifact),"source asset is unreadable");
            Files.write(artifact,utf("not an APK"));
            reject(()->load(artifact),"");

            // The profile is not encoded in the state-store directory or file
            // format, so replacing a signed app preserves its opaque value.
            Path privateFiles=Files.createDirectory(scratch.resolve("app-files"));
            StandaloneStateStore v1=new StandaloneStateStore(privateFiles);
            v1.save(null,STATE);
            StandaloneStateStore v2=new StandaloneStateStore(privateFiles);
            Spy afterUpgrade=new Spy();
            same(nativeApp.render(afterUpgrade,EVENT,ARGUMENT,v2.read()),NATIVE,"Updated package response");
            check(afterUpgrade.compiled==1&&afterUpgrade.interpreted==0,"Profile update should retain state on the compiled path");
            System.out.println("PASS: "+assertions+" executable-profile routing, no-fallback and state compatibility checks");
        } finally {
            try (Stream<Path> paths=Files.walk(scratch)) {
                for (Path path:(Iterable<Path>)paths.sorted(Comparator.reverseOrder())::iterator)
                    Files.deleteIfExists(path);
            }
        }
    }
}
