package org.nativelisp.app;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.Comparator;
import java.util.stream.Stream;

/** Host-JVM tests of the exact state store used by the exported Activity. */
public final class StandaloneStateStoreTest {
    private static int assertions;
    private static byte[] bytes(String value) { return value.getBytes(StandardCharsets.UTF_8); }
    private static void check(boolean passed, String why) {
        if (!passed) throw new AssertionError(why);
        ++assertions;
    }
    interface Attempt { void run() throws Exception; }
    private static void reject(Attempt attempt, String message) throws Exception {
        try { attempt.run(); }
        catch (IOException expected) {
            check(expected.getMessage().contains(message),"Unexpected exception: " + expected);
            return;
        }
        throw new AssertionError("Expected IOException: " + message);
    }
    private static void unchanged(Path state, byte[] expected) throws IOException {
        check(Arrays.equals(Files.readAllBytes(state),expected),"Persistent file changed unexpectedly");
    }

    public static void main(String[] args) throws Exception {
        Path scratch = Files.createTempDirectory("laxis-standalone-state-test-");
        try {
            Path first = Files.createDirectory(scratch.resolve("first-package"));
            Path second = Files.createDirectory(scratch.resolve("second-package"));
            Path state = first.resolve("laxis-app-state");
            StandaloneStateStore before = new StandaloneStateStore(first);
            check(before.read()==null,"Fresh launch should have no persisted state");
            byte[] zero=bytes("()"), count=bytes("(42 \"caffè 🦎\")"), next=bytes("(43)");
            check(before.save(null,zero)==StandaloneStateStore.Save.DURABLE,"Initial state not durable");
            check(before.save(zero,count)==StandaloneStateStore.Save.DURABLE,"Click not durable");
            check(before.save(count,count)==StandaloneStateStore.Save.DURABLE,"Repeat must keep the same state");

            // A new Activity (or new installed version of the same package)
            // sees the exact previous byte state, another package never does.
            StandaloneStateStore after = new StandaloneStateStore(first);
            check(Arrays.equals(after.read(),count),"Fresh Activity lost saved app data");
            check(new StandaloneStateStore(second).read()==null,"Package state leaked");
            reject(()->after.save(zero,next),"state changed");
            check(Arrays.equals(after.read(),count),"Stale action changed current app state");
            reject(()->after.save(count,new byte[0]),"Invalid app state size");
            reject(()->after.save(count,new byte[StandaloneStateStore.MAX_STATE_BYTES+1]),"Invalid app state size");
            byte[] previous=Files.readAllBytes(state);
            unchanged(state,previous);

            StandaloneStateStore preflightFail = new StandaloneStateStore(first,p->{
                throw new IOException("preflight sync failure");
            });
            reject(()->preflightFail.save(count,next),"preflight sync failure");
            unchanged(state,previous);
            check(preflightFail.save(count,count)==StandaloneStateStore.Save.RENAMED_NOT_SYNCED,
                "Failed directory sync must not be reported durable, even for an already-current state");

            StandaloneStateStore beforeRename = new StandaloneStateStore(first,new StandaloneStateStore.Checks() {
                public void beforeReplace() throws IOException { throw new IOException("injected pre-replace failure"); }
                public void afterReplace() { throw new AssertionError("Must never replace"); }
            });
            reject(()->beforeRename.save(count,next),"pre-replace failure");
            unchanged(state,previous);

            StandaloneStateStore differentWindow = new StandaloneStateStore(first,new StandaloneStateStore.Checks() {
                public void beforeReplace() throws IOException { after.save(count,bytes("(55)")); }
                public void afterReplace() { throw new AssertionError("Must not clobber new state"); }
            });
            reject(()->differentWindow.save(count,next),"state changed");
            check(Arrays.equals(after.read(),bytes("(55)")),"Compare at rename did not preserve the intervening state");

            StandaloneStateStore afterRename = new StandaloneStateStore(first,new StandaloneStateStore.Checks() {
                public void beforeReplace() {}
                public void afterReplace() throws IOException { throw new IOException("injected post-rename sync failure"); }
            });
            check(afterRename.save(bytes("(55)"),next)==StandaloneStateStore.Save.RENAMED_NOT_SYNCED,
                "Uncertain disk sync must not be reported as a failed command or durable");
            check(Arrays.equals(after.read(),next),"Successful rename did not preserve the new state");
            try (Stream<Path> files = Files.list(first)) {
                check(files.count()==1,"Unsuccessful action left private temp artifacts");
            }

            byte[] sound=Files.readAllBytes(state), truncated=Arrays.copyOf(sound,sound.length-1),
                invalidHash=sound.clone(), future=sound.clone();
            invalidHash[invalidHash.length-1]^=1;
            future[7]^=1;
            Files.write(state,truncated);
            reject(after::read,"damaged");
            reject(()->after.save(null,zero),"damaged");
            unchanged(state,truncated);
            Files.write(state,invalidHash);
            reject(after::read,"damaged");
            unchanged(state,invalidHash);
            Files.write(state,future);
            reject(after::read,"Unrecognized");
            unchanged(state,future);

            Files.write(state,sound);
            byte[] max=new byte[StandaloneStateStore.MAX_STATE_BYTES];
            Arrays.fill(max,(byte)'x');
            check(after.save(next,max)==StandaloneStateStore.Save.DURABLE,"Maximum useful state was rejected");
            check(Arrays.equals(after.read(),max),"Maximum state did not round-trip");

            Files.delete(state);
            Path privateFile = second.resolve("existing-data");
            Files.write(privateFile,bytes("not app state"));
            Files.createSymbolicLink(state,privateFile);
            reject(after::read,"not a regular file");
            reject(()->after.save(null,zero),"not a regular file");
            unchanged(privateFile,bytes("not app state"));
            check(Files.isSymbolicLink(state),"Saved state symlink was followed or replaced");
            Path fakeDirectory = scratch.resolve("fake-app-data");
            Files.createSymbolicLink(fakeDirectory,second);
            reject(()->new StandaloneStateStore(fakeDirectory).read(),"data directory is unavailable");

            Files.delete(state);
            Files.createDirectory(state);
            reject(after::read,"not a regular file");
            check(Files.isDirectory(state,LinkOption.NOFOLLOW_LINKS),"Unexpected directory state was altered");
            System.out.println("PASS: "+assertions+" standalone state durability, stale-write and corruption checks");
        } finally {
            try (Stream<Path> files=Files.walk(scratch)) {
                for (Path path:(Iterable<Path>)files.sorted(Comparator.reverseOrder())::iterator)
                    Files.deleteIfExists(path);
            }
        }
    }
}
