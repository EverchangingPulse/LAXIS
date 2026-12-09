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
        System.out.println("Refactor transaction: " + assertions + " assertions passed");
    }
}
