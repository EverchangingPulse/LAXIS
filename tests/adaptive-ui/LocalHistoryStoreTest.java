package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.attribute.PosixFilePermissions;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.List;
import java.util.concurrent.locks.ReentrantLock;
import java.util.stream.Stream;

final class LocalHistoryStoreTest {
    private static final String FILE="projects/demo/src/core.lxs";
    private static final String BASE="; 🙂\r\n(defn say () \"π\")\r\n";
    private static final String DRAFT=BASE.replace("π","🐋");
    private static int checked;
    interface IoTest { void run() throws IOException; }
    private static final class Interrupted extends Error {}

    static void same(Object expected,Object actual) {
        if(!java.util.Objects.equals(expected,actual))throw new AssertionError("Expected "+expected+", got "+actual);
        ++checked;
    }

    static void rejects(String part,IoTest body) throws IOException {
        try { body.run(); }
        catch(IOException e) {
            if(e.getMessage().contains(part)){++checked;return;}
            throw new AssertionError("Expected "+part,e);
        }
        throw new AssertionError("Expected rejection: "+part);
    }

    static final class Fixture implements AutoCloseable {
        final Path sandbox=Files.createTempDirectory("laxis-history-test");
        final Path workspace=Files.createDirectory(sandbox.resolve("workspace"));
        final Path storage=Files.createDirectory(sandbox.resolve("private"));
        final Path source=workspace.resolve(FILE);
        final ReentrantLock gate=new ReentrantLock();

        Fixture() throws IOException {
            Files.createDirectories(source.getParent());
            Files.write(source,BASE.getBytes(StandardCharsets.UTF_8));
        }

        LocalHistoryStore open() throws IOException { return new LocalHistoryStore(storage,gate); }

        void gated(IoTest body) throws IOException {
            gate.lock();
            try { body.run(); }
            finally { gate.unlock(); }
        }

        @Override public void close() throws IOException {
            List<Path> paths=new ArrayList<>();
            try(Stream<Path> tree=Files.walk(sandbox)){tree.sorted(Comparator.reverseOrder()).forEach(paths::add);}
            for(Path path:paths)Files.delete(path);
        }
    }

    public static void main(String[] args) throws IOException {
        try(Fixture f=new Fixture()) {
            LocalHistoryStore store=f.open();
            rejects("requires the workspace gate",()->store.capture(FILE,BASE));
            rejects("requires the workspace gate",()->store.readWorkspaceText(f.workspace,FILE));
            f.gated(()->{
                same(BASE,store.readWorkspaceText(f.workspace,FILE));
                same(null,store.readWorkspaceText(f.workspace,"projects/demo/src/missing.lxs"));
                same(null,store.readWorkspaceText(f.workspace,"projects/absent/src/missing.lxs"));
                store.capture(FILE,BASE);
                store.capture(FILE,BASE);
                same(1,store.revisions(FILE).size());
                store.saveDraft(FILE,BASE,DRAFT);
                long id=store.draft(FILE).id;
                store.saveDraft(FILE,BASE,DRAFT);
                same(id,store.draft(FILE).id);
                same(BASE,store.draft(FILE).diskBase);
                same(DRAFT,store.draft(FILE).text);
                same(BASE,store.readWorkspaceText(f.workspace,FILE)); // Never writes source.
                LocalHistoryStore reopened=f.open();
                f.open().capture(FILE,DRAFT);
                same(DRAFT,reopened.revisions(FILE).get(0).text);
                same(BASE,reopened.revisions(FILE).get(1).text);
                LocalHistoryStore.Draft stale=store.draft(FILE);
                reopened.saveDraft(FILE,BASE,"new edit");
                same(false,store.clearDraft(stale));
                same(false,store.clearDraft(FILE,DRAFT));
                same(true,store.clearDraft(FILE,"new edit"));
                same(null,reopened.draft(FILE));
                same(0,reopened.drafts().size());
                store.saveDraft("new.lxs",null,"new unsaved file");
                same(null,store.drafts().get(0).diskBase);
                same(true,store.clearDraft(store.draft("new.lxs")));
                store.saveDraft(FILE,BASE,DRAFT);
                store.saveDraft(FILE,BASE,BASE);
                same(null,store.draft(FILE)); // Reverted to the saved base.
            });
            same("rw-------",PosixFilePermissions.toString(
                    Files.getPosixFilePermissions(f.storage.resolve("laxis-local-history.bin"))));
        }
        for(String point:Arrays.asList("staged","published")) {
            try(Fixture f=new Fixture()) {
                f.gated(()->f.open().saveDraft(FILE,BASE,DRAFT));
                LocalHistoryStore failing=new LocalHistoryStore(f.storage,f.gate,at->{
                    if(at.equals(point))throw new Interrupted();
                });
                try {
                    f.gated(()->failing.saveDraft(FILE,BASE,"edited again"));
                    throw new AssertionError("Crash was not injected");
                } catch(Interrupted expected) {++checked;}
                f.gated(()->{
                    LocalHistoryStore reopened=f.open();
                    same(point.equals("staged")?DRAFT:"edited again",reopened.draft(FILE).text);
                    same(false,Files.exists(f.storage.resolve("laxis-local-history.tmp")));
                    same(BASE,reopened.readWorkspaceText(f.workspace,FILE));
                });
            }
        }
        try(Fixture f=new Fixture()) {
            f.gated(()->{
                LocalHistoryStore store=f.open();
                for(int i=0;i<20;++i)store.capture(FILE,"version "+i);
                same(12,store.revisions(FILE).size());
                same("version 19",store.revisions(FILE).get(0).text);
                same("version 8",store.revisions(FILE).get(11).text);
                store.saveDraft(FILE,BASE,DRAFT);
                char[] large=new char[120_000];
                Arrays.fill(large,'π');
                String fill=new String(large);
                for(int i=0;i<23;++i)store.capture("projects/demo/src/large.lxs",fill+i);
                same(DRAFT,store.draft(FILE).text);
                for(int i=0;i<15;++i)store.saveDraft("d"+i+".lxs",null,"draft "+i);
                same(16,store.drafts().size());
                rejects("another draft",()->store.saveDraft("overflow.lxs",null,"draft too many"));
                same(DRAFT,store.draft(FILE).text);
                same("draft 14",store.drafts().get(0).text);
                char[] tooMuch=new char[140_000];
                Arrays.fill(tooMuch,'π');
                rejects("byte bound",()->store.capture(FILE,new String(tooMuch)));
                rejects("Input length",()->store.saveDraft(FILE,BASE,"\ud800"));
                for(String path:Arrays.asList("../x","/x","x//y","x/./y","x/.hidden","x\\y","c:x","a\u0000b"))
                    rejects("safe relative",()->store.capture(path,BASE));
            });
        }
        try(Fixture f=new Fixture()) {
            f.gated(()->{
                LocalHistoryStore store=f.open();
                Path victim=Files.write(f.sandbox.resolve("victim"),DRAFT.getBytes(StandardCharsets.UTF_8));
                Files.delete(f.source);
                Files.createSymbolicLink(f.source,victim);
                rejects("not a regular workspace file",()->store.readWorkspaceText(f.workspace,FILE));
                same(DRAFT,new String(Files.readAllBytes(victim),StandardCharsets.UTF_8));
                Files.createSymbolicLink(f.storage.resolve("laxis-local-history.bin"),victim);
                rejects("not a regular file",()->store.capture(FILE,BASE));
                same(DRAFT,new String(Files.readAllBytes(victim),StandardCharsets.UTF_8));
            });
        }
        try(Fixture f=new Fixture()) {
            f.gated(()->{
                LocalHistoryStore store=f.open();
                store.saveDraft(FILE,BASE,DRAFT);
                Path state=f.storage.resolve("laxis-local-history.bin");
                byte[] damaged=Files.readAllBytes(state);
                damaged[damaged.length-1]^=1;
                Files.write(state,damaged);
                rejects("checksum failed",store::drafts);
                rejects("checksum failed",()->store.capture(FILE,BASE));
                same(true,Arrays.equals(damaged,Files.readAllBytes(state)));
            });
        }
        System.out.println("Local history: "+checked+" assertions passed");
    }
}
