package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.attribute.PosixFilePermissions;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;
import java.util.concurrent.locks.ReentrantLock;
import java.util.stream.Stream;

final class RefactorFileTransactionTest {
    private static final String ORIGIN = "projects/demo/src/core.lxs";
    private static final String MANIFEST = "projects/demo/demo.lxp";
    private static final String DEST = "projects/demo/src/moved.lxs";
    private static final String OTHER = "projects/demo/src/entry.lxs";
    private static final String OLD = "; preserve π\r\n(defn keep () 1)\n(defn moved () 42)\n";
    private static final String NEW = "; preserve π\r\n(defn keep () 1)";
    private static final String NEW_FILE = "(defn moved () 42)\n";
    private static final String OLD_MANIFEST = "(project (sources (\"src/core.lxs\" \"src/entry.lxs\")))\n";
    private static final String NEW_MANIFEST = "(project (sources (\"src/core.lxs\" \"src/moved.lxs\" \"src/entry.lxs\")))\n";
    private static final String ENTRY = "(moved)\n";
    private static int assertions;

    interface IoTest { void run() throws IOException; }
    static void same(Object expected, Object result) {
        ++assertions;
        if (!expected.equals(result)) throw new AssertionError("Expected " + expected + ", got " + result);
    }
    static void rejected(String message, IoTest test) throws IOException {
        ++assertions;
        try { test.run(); }
        catch (IOException expected) {
            if (!expected.getMessage().contains(message))
                throw new AssertionError("Expected IOException containing " + message, expected);
            return;
        }
        throw new AssertionError("Should have rejected: " + message);
    }

    private static final class Interrupted extends Error {}

    static final class Fixture implements AutoCloseable {
        final Path sandbox, root;
        final ReentrantLock gate = new ReentrantLock();
        final RefactorFileTransaction txn;
        Fixture() throws IOException { this(point -> {}); }
        Fixture(RefactorFileTransaction.Step step) throws IOException {
            sandbox = Files.createTempDirectory("laxis-refactor-test-").toRealPath();
            root = Files.createDirectory(sandbox.resolve("workspace"));
            Files.createDirectories(path(ORIGIN).getParent());
            put(ORIGIN, OLD); put(MANIFEST, OLD_MANIFEST); put(OTHER, ENTRY);
            Files.setPosixFilePermissions(path(ORIGIN), PosixFilePermissions.fromString("rw-r-----"));
            txn = new RefactorFileTransaction(root, gate, step);
        }
        Path path(String relative) { return root.resolve(relative); }
        String text(String relative) throws IOException {
            return new String(Files.readAllBytes(path(relative)), StandardCharsets.UTF_8);
        }
        void put(String relative, String bytes) throws IOException {
            Files.write(path(relative), bytes.getBytes(StandardCharsets.UTF_8));
        }
        void gated(IoTest test) throws IOException {
            gate.lock();
            try { test.run(); }
            finally { gate.unlock(); }
        }
        void v1() throws IOException {
            same(OLD, text(ORIGIN)); same(OLD_MANIFEST, text(MANIFEST)); same(ENTRY, text(OTHER));
            same(false, Files.exists(path(DEST), LinkOption.NOFOLLOW_LINKS));
            same("rw-r-----", PosixFilePermissions.toString(Files.getPosixFilePermissions(path(ORIGIN))));
        }
        void v2() throws IOException {
            same(NEW, text(ORIGIN)); same(NEW_MANIFEST, text(MANIFEST)); same(ENTRY, text(OTHER));
            same(NEW_FILE, text(DEST));
            same("rw-r-----", PosixFilePermissions.toString(Files.getPosixFilePermissions(path(ORIGIN))));
            same("rw-------", PosixFilePermissions.toString(Files.getPosixFilePermissions(path(DEST))));
        }
        void clean() throws IOException {
            try (Stream<Path> paths = Files.walk(root)) {
                same(0L, paths.filter(p -> p.getFileName().toString().startsWith(".laxis-refactor-")).count());
            }
        }
        @Override public void close() throws IOException {
            List<Path> paths = new ArrayList<>();
            try (Stream<Path> tree = Files.walk(sandbox)) {
                tree.sorted(Comparator.reverseOrder()).forEach(paths::add);
            }
            for (Path path : paths) Files.delete(path);
        }
    }

    static RefactorFileTransaction.Plan plan() throws IOException {
        return new RefactorFileTransaction.Plan(
                new RefactorFileTransaction.Replacement(ORIGIN, OLD, NEW),
                new RefactorFileTransaction.Replacement(MANIFEST, OLD_MANIFEST, NEW_MANIFEST),
                DEST, NEW_FILE, Collections.singletonList(new RefactorFileTransaction.Lease(OTHER, ENTRY)));
    }

    private static final String RENAMED_ORIGIN = OLD.replace("moved", "renamed");
    private static final String RENAMED_ENTRY = "(renamed)\n";
    private static final String OBSERVER = "projects/demo/src/unrelated.lxs";

    private static RefactorFileTransaction.Plan renamePlan() throws IOException {
        return RefactorFileTransaction.Plan.forReplacements(
                Arrays.asList(new RefactorFileTransaction.Replacement(ORIGIN, OLD, RENAMED_ORIGIN),
                              new RefactorFileTransaction.Replacement(OTHER, ENTRY, RENAMED_ENTRY)),
                Arrays.asList(new RefactorFileTransaction.Lease(MANIFEST, OLD_MANIFEST),
                              new RefactorFileTransaction.Lease(OBSERVER, "unchanged")));
    }

    private static void renamed(Fixture f) throws IOException {
        same(RENAMED_ORIGIN, f.text(ORIGIN)); same(RENAMED_ENTRY, f.text(OTHER));
        same(OLD_MANIFEST, f.text(MANIFEST)); same("unchanged", f.text(OBSERVER));
        same(false, Files.exists(f.path(DEST)));
        same("rw-r-----", PosixFilePermissions.toString(Files.getPosixFilePermissions(f.path(ORIGIN))));
    }

    private static void testReplacements() throws IOException {
        try (Fixture f = new Fixture()) {
            f.put(OBSERVER, "unchanged");
            f.gated(() -> f.txn.apply(renamePlan()));
            renamed(f); f.clean();
        }
        for (String stale : Arrays.asList(ORIGIN, OTHER, MANIFEST, OBSERVER)) {
            try (Fixture f = new Fixture()) {
                f.put(OBSERVER, "unchanged");
                f.put(stale, "unsent edit");
                f.gated(() -> rejected("changed", () -> f.txn.apply(renamePlan())));
                same("unsent edit", f.text(stale));
                if (!stale.equals(ORIGIN)) same(OLD, f.text(ORIGIN));
                if (!stale.equals(OTHER)) same(ENTRY, f.text(OTHER));
                f.clean();
            }
        }
        for (String failAt : Arrays.asList("prepared", "replacement-0", "replacement-1", "committed")) {
            try (Fixture f = new Fixture(point -> {
                if (failAt.equals(point)) throw new IOException("injected replacement failure");
            })) {
                f.put(OBSERVER, "unchanged");
                if (failAt.equals("committed")) {
                    f.gated(() -> f.txn.apply(renamePlan()));
                    renamed(f);
                } else {
                    f.gated(() -> rejected("recovery restored", () -> f.txn.apply(renamePlan())));
                    f.v1(); same("unchanged", f.text(OBSERVER));
                }
                f.clean();
            }
            try (Fixture f = new Fixture(point -> {
                if (failAt.equals(point)) throw new Interrupted();
            })) {
                f.put(OBSERVER, "unchanged");
                try { f.gated(() -> f.txn.apply(renamePlan())); throw new AssertionError("Crash not injected"); }
                catch (Interrupted expected) { ++assertions; }
                RefactorFileTransaction reopened = new RefactorFileTransaction(f.root, f.gate);
                f.gated(() -> rejected("previous refactor", () -> reopened.apply(renamePlan())));
                f.gated(reopened::recover);
                if (failAt.equals("committed")) renamed(f); else f.v1();
                f.clean(); f.gated(reopened::recover); f.clean();
            }
        }
        try (Fixture f = new Fixture(point -> {
            if ("replacement-1".equals(point)) throw new Interrupted();
        })) {
            f.put(OBSERVER, "unchanged");
            try { f.gated(() -> f.txn.apply(renamePlan())); throw new AssertionError("Crash not injected"); }
            catch (Interrupted expected) { ++assertions; }
            f.put(ORIGIN, "external change");
            f.gated(() -> rejected("no longer matches", f.txn::recover));
            same("external change", f.text(ORIGIN));
            same(RENAMED_ENTRY, f.text(OTHER)); // Stop before touching *any* divergent group.
            same(OLD_MANIFEST, f.text(MANIFEST));
        }
        RefactorFileTransaction.Replacement origin =
                new RefactorFileTransaction.Replacement(ORIGIN, OLD, RENAMED_ORIGIN);
        RefactorFileTransaction.Lease manifest = new RefactorFileTransaction.Lease(MANIFEST, OLD_MANIFEST);
        rejected("Invalid or duplicate", () -> RefactorFileTransaction.Plan.forReplacements(
                Arrays.asList(origin, origin), Collections.singletonList(manifest)));
        rejected("Invalid or duplicate", () -> RefactorFileTransaction.Plan.forReplacements(
                Collections.singletonList(origin), Arrays.asList(manifest, new RefactorFileTransaction.Lease(ORIGIN, OLD))));
        rejected("requires the manifest", () -> RefactorFileTransaction.Plan.forReplacements(
                Collections.singletonList(origin), Collections.singletonList(new RefactorFileTransaction.Lease(OTHER, ENTRY))));
        rejected("safe project source path", () -> RefactorFileTransaction.Plan.forReplacements(
                Collections.singletonList(new RefactorFileTransaction.Replacement(MANIFEST, OLD_MANIFEST, NEW_MANIFEST)),
                Collections.singletonList(manifest)));
        rejected("one private project", () -> RefactorFileTransaction.Plan.forReplacements(
                Arrays.asList(origin, new RefactorFileTransaction.Replacement("projects/other/src/core.lxs", OLD, NEW)),
                Collections.singletonList(manifest)));
        try (Fixture f = new Fixture()) {
            String projectTest = "projects/demo/tests/core-test.lxs";
            Files.createDirectory(f.path(projectTest).getParent());
            f.put(projectTest, ENTRY);
            RefactorFileTransaction.Replacement test =
                    new RefactorFileTransaction.Replacement(projectTest, ENTRY, RENAMED_ENTRY);
            RefactorFileTransaction.Plan withTest = RefactorFileTransaction.Plan.forReplacements(
                    Arrays.asList(origin, test), Collections.singletonList(manifest));
            f.gated(() -> f.txn.apply(withTest));
            same(RENAMED_ORIGIN, f.text(ORIGIN)); same(RENAMED_ENTRY, f.text(projectTest));
            same(OLD_MANIFEST, f.text(MANIFEST)); same(ENTRY, f.text(OTHER));
            f.clean();
            rejected("safe project source path", () -> new RefactorFileTransaction.Plan(test,
                    new RefactorFileTransaction.Replacement(MANIFEST, OLD_MANIFEST, NEW_MANIFEST),
                    DEST, NEW_FILE, Collections.emptyList()));
        }
        List<RefactorFileTransaction.Replacement> tooMany = new ArrayList<>();
        for (int i = 0; i < 9; i++) tooMany.add(new RefactorFileTransaction.Replacement(
                "projects/demo/src/m" + i + ".lxs", OLD, NEW));
        rejected("Invalid project replacement", () -> RefactorFileTransaction.Plan.forReplacements(
                tooMany, Collections.singletonList(manifest)));
    }

    private static void testUndo() throws IOException {
        try (Fixture f = new Fixture()) {
            Path history=Files.createDirectory(f.sandbox.resolve("private"));
            RefactorFileTransaction transaction=new RefactorFileTransaction(f.root,history,f.gate);
            rejected("exclusive workspace gate",transaction::previewUndo);
            f.gated(()->{
                same(false,transaction.hasUndo());
                rejected("No saved refactor",transaction::previewUndo);
                transaction.apply(plan());
                f.v2(); f.clean();
                same(true,transaction.hasUndo());
                RefactorFileTransaction reopened=new RefactorFileTransaction(f.root,history,f.gate);
                RefactorFileTransaction.Undo preview=reopened.previewUndo();
                same(3,preview.edits.size());
                same(ORIGIN,preview.edits.get(0).path);
                same(NEW,preview.edits.get(0).before);
                same(OLD,preview.edits.get(0).after);
                same(MANIFEST,preview.edits.get(1).path);
                same(NEW_MANIFEST,preview.edits.get(1).before);
                same(OLD_MANIFEST,preview.edits.get(1).after);
                same(DEST,preview.edits.get(2).path);
                same(NEW_FILE,preview.edits.get(2).before);
                same(true,preview.edits.get(2).remove);
                reopened.undoLast(preview);
                f.v1(); f.clean();
                same(false,reopened.hasUndo());
                rejected("preview Undo again",()->reopened.undoLast(preview));
            });
        }
        try(Fixture f=new Fixture()) {
            f.put(OBSERVER,"unchanged");
            Path history=Files.createDirectory(f.sandbox.resolve("history"));
            RefactorFileTransaction transaction=new RefactorFileTransaction(f.root,history,f.gate);
            f.gated(()->{
                transaction.apply(renamePlan());
                renamed(f);
                RefactorFileTransaction.Undo preview=transaction.previewUndo();
                same(2,preview.edits.size());
                same(false,preview.edits.get(0).remove);
                same(false,preview.edits.get(1).remove);
                same("rw-------",PosixFilePermissions.toString(
                    Files.getPosixFilePermissions(history.resolve("laxis-last-refactor.bin"))));
                transaction.undoLast(preview);
                f.v1(); f.clean();
                same("unchanged",f.text(OBSERVER));
            });
        }
        for(String changed:Arrays.asList(ORIGIN,MANIFEST,DEST,OTHER)) {
            try(Fixture f=new Fixture()) {
                Path history=Files.createDirectory(f.sandbox.resolve("history"));
                RefactorFileTransaction transaction=new RefactorFileTransaction(f.root,history,f.gate);
                f.gated(()->{
                    transaction.apply(plan());
                    RefactorFileTransaction.Undo preview=transaction.previewUndo();
                    f.put(changed,"different external content");
                    rejected("changed",()->transaction.undoLast(preview));
                    rejected("changed",transaction::previewUndo);
                    same("different external content",f.text(changed)); f.clean();
                });
            }
        }
        for(String stop:Arrays.asList("prepared","replacement-0","replacement-1","removal-staged","removed","committed")) {
            for(boolean crash:Arrays.asList(true,false)) {
                try(Fixture f=new Fixture()) {
                    Path history=Files.createDirectory(f.sandbox.resolve("private"));
                    RefactorFileTransaction normal=new RefactorFileTransaction(f.root,history,f.gate);
                    f.gated(()->normal.apply(plan()));
                    RefactorFileTransaction interrupted=new RefactorFileTransaction(f.root,history,f.gate,at->{
                        if(stop.equals(at)) {
                            if(crash)throw new Interrupted();
                            throw new IOException("injected Undo failure");
                        }
                    });
                    f.gated(()->{
                        RefactorFileTransaction.Undo preview=interrupted.previewUndo();
                        if(crash) {
                            try { interrupted.undoLast(preview); throw new AssertionError("Crash not injected"); }
                            catch(Interrupted expected) {++assertions;}
                            rejected("previous refactor",normal::previewUndo);
                            normal.recover();
                            normal.recover();
                        } else if(stop.equals("committed")) interrupted.undoLast(preview);
                        else rejected("recovery restored",()->interrupted.undoLast(preview));
                        if(stop.equals("committed")) {f.v1(); same(false,normal.hasUndo());}
                        else {f.v2(); same(true,normal.hasUndo());}
                        f.clean();
                    });
                }
            }
        }
        try(Fixture f=new Fixture()) {
            Path history=Files.createDirectory(f.sandbox.resolve("history"));
            RefactorFileTransaction interrupted=new RefactorFileTransaction(f.root,history,f.gate,at->{
                if("committed".equals(at))throw new Interrupted();
            });
            f.gated(()->{
                try {interrupted.apply(plan()); throw new AssertionError("Crash not injected");}
                catch(Interrupted expected) {++assertions;}
                RefactorFileTransaction normal=new RefactorFileTransaction(f.root,history,f.gate);
                same(false,normal.hasUndo());
                normal.recover(); f.v2();
                same(true,normal.hasUndo()); // Recovering a committed forward move publishes undo.
                normal.undoLast(normal.previewUndo());
                f.v1(); f.clean();
            });
        }
        try(Fixture f=new Fixture()) {
            f.put(OBSERVER,"unchanged");
            Path history=Files.createDirectory(f.sandbox.resolve("history"));
            RefactorFileTransaction transaction=new RefactorFileTransaction(f.root,history,f.gate);
            f.gated(()->{
                transaction.apply(renamePlan());
                RefactorFileTransaction.Undo old=transaction.previewUndo();
                RefactorFileTransaction.Plan editAgain=RefactorFileTransaction.Plan.forReplacements(
                    Collections.singletonList(new RefactorFileTransaction.Replacement(ORIGIN,RENAMED_ORIGIN,"again")),
                    Collections.singletonList(new RefactorFileTransaction.Lease(MANIFEST,OLD_MANIFEST)));
                transaction.apply(editAgain);
                rejected("preview Undo again",()->transaction.undoLast(old));
                same("again",f.text(ORIGIN));
                transaction.undoLast(transaction.previewUndo());
                renamed(f); f.clean();
                same(false,transaction.hasUndo()); // One exact operation, not an unreviewed older write.
            });
        }
        try(Fixture f=new Fixture()) {
            Path history=Files.createDirectory(f.sandbox.resolve("history"));
            RefactorFileTransaction transaction=new RefactorFileTransaction(f.root,history,f.gate);
            f.gated(()->{
                transaction.apply(plan());
                Path state=history.resolve("laxis-last-refactor.bin");
                byte[] damaged=Files.readAllBytes(state);
                damaged[damaged.length-1]^=1; Files.write(state,damaged);
                rejected("checksum failed",transaction::previewUndo);
                f.v2(); f.clean();
            });
        }
    }

    public static void main(String[] args) throws IOException {
        try (Fixture f = new Fixture()) {
            rejected("exclusive workspace gate", () -> f.txn.apply(plan()));
            rejected("exclusive workspace gate", f.txn::recover);
            f.v1(); f.clean();
            f.gated(() -> f.txn.apply(plan()));
            f.v2(); f.clean();
            f.gated(f.txn::recover); // empty recovery is read-only
            f.v2(); f.clean();
        }
        try (Fixture f = new Fixture()) {
            f.put(DEST, "not part of this transaction");
            f.gated(() -> rejected("already exists", () -> f.txn.apply(plan())));
            same("not part of this transaction", f.text(DEST));
            same(OLD, f.text(ORIGIN)); same(OLD_MANIFEST, f.text(MANIFEST)); f.clean();
        }
        for (String path : Arrays.asList(ORIGIN, MANIFEST, OTHER)) {
            try (Fixture f = new Fixture()) {
                f.put(path, "unsent edit");
                f.gated(() -> rejected("changed", () -> f.txn.apply(plan())));
                same("unsent edit", f.text(path));
                same(false, Files.exists(f.path(DEST)));
                f.clean();
            }
        }
        for (String failAt : Arrays.asList("prepared", "created", "origin", "manifest")) {
            try (Fixture f = new Fixture(point -> {
                if (failAt.equals(point)) throw new IOException("injected I/O failure: " + point);
            })) {
                f.gated(() -> rejected("recovery restored", () -> f.txn.apply(plan())));
                f.v1(); f.clean();
            }
        }
        try (Fixture f = new Fixture(point -> {
            if ("committed".equals(point)) throw new IOException("injected post-commit cleanup failure");
        })) {
            // Recovering a durable commit is success, not a misleading rollback notice.
            f.gated(() -> f.txn.apply(plan()));
            f.v2(); f.clean();
        }
        for (String cutAt : Arrays.asList("prepared", "created", "origin", "manifest", "committed")) {
            try (Fixture f = new Fixture(point -> {
                if (cutAt.equals(point)) throw new Interrupted();
            })) {
                try { f.gated(() -> f.txn.apply(plan())); throw new AssertionError("Crash not injected"); }
                catch (Interrupted expected) { ++assertions; }
                RefactorFileTransaction reopened = new RefactorFileTransaction(f.root, f.gate);
                f.gated(() -> rejected("previous refactor", () -> reopened.apply(plan())));
                f.gated(reopened::recover);
                if (cutAt.equals("committed")) f.v2(); else f.v1();
                f.clean();
                f.gated(reopened::recover);
                if (cutAt.equals("committed")) f.v2(); else f.v1();
            }
        }
        try (Fixture f = new Fixture(point -> {
            if ("origin".equals(point)) throw new Interrupted();
        })) {
            try { f.gated(() -> f.txn.apply(plan())); throw new AssertionError("Crash not injected"); }
            catch (Interrupted expected) { ++assertions; }
            f.put(ORIGIN, "external change after interrupted operation");
            f.gated(() -> rejected("no longer matches", f.txn::recover));
            same("external change after interrupted operation", f.text(ORIGIN));
            same(OLD_MANIFEST, f.text(MANIFEST));
            same(NEW_FILE, f.text(DEST));
            same(true, Files.isDirectory(f.root.resolve(".laxis-refactor-transaction")));
        }
        try (Fixture f = new Fixture()) {
            Path victim = Files.write(f.sandbox.resolve("victim"), "keep".getBytes(StandardCharsets.UTF_8));
            Files.delete(f.path(ORIGIN));
            Files.createSymbolicLink(f.path(ORIGIN), victim);
            f.gated(() -> rejected("not a regular file", () -> f.txn.apply(plan())));
            same(true, Files.isSymbolicLink(f.path(ORIGIN)));
            same("keep", new String(Files.readAllBytes(victim), StandardCharsets.UTF_8));
            f.clean();
        }
        try (Fixture f = new Fixture()) {
            Files.createSymbolicLink(f.path(DEST), f.sandbox.resolve("missing-target"));
            f.gated(() -> rejected("already exists", () -> f.txn.apply(plan())));
            same(true, Files.isSymbolicLink(f.path(DEST)));
            f.clean();
        }
        try (Fixture f = new Fixture()) {
            Path parent = f.path(ORIGIN).getParent();
            Path unrelated = f.sandbox.resolve("unrelated");
            Files.move(parent, unrelated);
            Files.createSymbolicLink(parent, unrelated);
            f.gated(() -> rejected("directory is missing or symbolic", () -> f.txn.apply(plan())));
            same(false, Files.exists(unrelated.resolve("moved.lxs")));
            same(true, Files.isSymbolicLink(parent));
            f.clean();
        }
        try (Fixture f = new Fixture()) {
            Path pretendJournal = Files.createDirectory(f.sandbox.resolve("external"));
            Files.createSymbolicLink(f.root.resolve(".laxis-refactor-transaction"), pretendJournal);
            f.gated(() -> rejected("directory is missing or symbolic", f.txn::recover));
            same(true, Files.isSymbolicLink(f.root.resolve(".laxis-refactor-transaction")));
            same(true, Files.isDirectory(pretendJournal));
        }
        rejected("safe project source path", () -> new RefactorFileTransaction.Plan(
                new RefactorFileTransaction.Replacement(ORIGIN, OLD, NEW),
                new RefactorFileTransaction.Replacement(MANIFEST, OLD_MANIFEST, NEW_MANIFEST),
                "projects/demo/src/../escaped.lxs", NEW_FILE, Collections.emptyList()));
        rejected("Invalid or duplicate", () -> new RefactorFileTransaction.Plan(
                new RefactorFileTransaction.Replacement(ORIGIN, OLD, NEW),
                new RefactorFileTransaction.Replacement(MANIFEST, OLD_MANIFEST, NEW_MANIFEST),
                DEST, NEW_FILE, Collections.singletonList(new RefactorFileTransaction.Lease(DEST, ENTRY))));
        rejected("Input length", () -> new RefactorFileTransaction.Replacement(ORIGIN, OLD, "\ud800"));
        char[] big = new char[33000]; Arrays.fill(big, 'π');
        rejected("UTF-8 exceeds", () -> new RefactorFileTransaction.Lease(OTHER, new String(big)));
        testReplacements();
        testUndo();
        System.out.println("Refactor transaction: " + assertions + " assertions passed");
    }
}
