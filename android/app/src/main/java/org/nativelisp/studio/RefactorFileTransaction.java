package org.nativelisp.studio;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.nio.file.DirectoryStream;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.NoSuchFileException;
import java.nio.file.OpenOption;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.nio.file.attribute.PosixFilePermissions;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.UUID;
import java.util.concurrent.locks.ReentrantLock;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Journaled Apply for one private Studio workspace. This is not a multi-file
 * atomic filesystem operation. The application must exclude all workspace
 * reads/writes (including Git, builds, shell commands and unsaved buffers)
 * under its own gate and recover on startup before opening the workspace.
 * Do not mount this on shared storage, expose it to uncoordinated writers, or
 * call it from preview. No ordinary non-atomic move or copy fallback.
 */
final class RefactorFileTransaction {
    private static final String PENDING = ".laxis-refactor-transaction";
    private static final String FINISHED = ".laxis-refactor-finished";
    private static final int MAGIC = 0x4c585246, VERSION = 1;
    private static final int MAX_FILE = 65536, MAX_LEASES = 8, MAX_JOURNAL = 2 * 1024 * 1024;
    private static final Pattern SOURCE = Pattern.compile("projects/([a-z][a-z0-9-]{0,39})/src/[a-z][a-z0-9-]{0,63}\\.lxs");
    private static final Pattern UUID_TEXT = Pattern.compile("[a-f0-9]{8}(?:-[a-f0-9]{4}){3}-[a-f0-9]{12}");
    private static final LinkOption NOFOLLOW = LinkOption.NOFOLLOW_LINKS;

    static final class Replacement {
        final String path;
        private final byte[] oldBytes, newBytes;

        Replacement(String path, String before, String after) throws IOException {
            this(path, encode(before), encode(after));
        }
        private Replacement(String path, byte[] before, byte[] after) throws IOException {
            this.path = path; oldBytes = before.clone(); newBytes = after.clone();
            if (Arrays.equals(before, after)) throw new IOException("Refactor replacement is unchanged");
        }
    }

    static final class Lease {
        final String path;
        private final byte[] bytes;

        Lease(String path, String expected) throws IOException { this(path, encode(expected)); }
        private Lease(String path, byte[] expected) { this.path = path; bytes = expected.clone(); }
    }

    static final class Plan {
        final Replacement origin, manifest;
        final String destination;
        private final byte[] created;
        private final List<Lease> otherSources;

        Plan(Replacement origin, Replacement manifest, String destination, String content,
             List<Lease> otherSources) throws IOException {
            this(origin, manifest, destination, encode(content), otherSources);
        }
        private Plan(Replacement origin, Replacement manifest, String destination, byte[] content,
                     List<Lease> otherSources) throws IOException {
            if (origin == null || manifest == null || destination == null || otherSources == null
                    || otherSources.size() > MAX_LEASES || content.length == 0)
                throw new IOException("Invalid refactor transaction plan");
            String project = projectOf(origin.path);
            String prefix = "projects/" + project + "/";
            if (!(prefix + project + ".lxp").equals(manifest.path)
                    || !project.equals(projectOf(destination)) || destination.equals(origin.path))
                throw new IOException("Refactor paths must belong to one private project");
            HashSet<String> seen = new HashSet<>();
            seen.add(origin.path); seen.add(manifest.path); seen.add(destination);
            for (Lease lease : otherSources) {
                if (lease == null || !project.equals(projectOf(lease.path)) || !seen.add(lease.path))
                    throw new IOException("Invalid or duplicate refactor lease");
            }
            this.origin = origin; this.manifest = manifest;
            this.destination = destination; created = content.clone();
            this.otherSources = new ArrayList<>(otherSources);
        }
    }

    // Package-private fault hook for the disposable JVM fixture only.
    interface Step { void after(String point) throws IOException; }
    private final Path workspace, journal, finished;
    private final ReentrantLock workspaceGate;
    private final Step step;

    RefactorFileTransaction(Path privateWorkspace, ReentrantLock workspaceGate) throws IOException {
        this(privateWorkspace, workspaceGate, point -> {});
    }
    RefactorFileTransaction(Path privateWorkspace, ReentrantLock workspaceGate, Step step) throws IOException {
        if (privateWorkspace == null || workspaceGate == null || step == null
                || Files.isSymbolicLink(privateWorkspace))
            throw new IOException("The private workspace and its gate are required");
        this.workspace = privateWorkspace.toRealPath();
        requireDirectory(workspace);
        journal = workspace.resolve(PENDING); finished = workspace.resolve(FINISHED);
        this.workspaceGate = workspaceGate; this.step = step;
    }

    void apply(Plan plan) throws IOException {
        requireGate();
        if (plan == null) throw new IOException("Refactor plan is required");
        if (present(journal) || present(finished))
            throw new IOException("Recover the previous refactor before applying another plan");
        assertLeases(plan);
        syncDirectory(workspace); // fail closed if this filesystem cannot sync a directory
        String id = UUID.randomUUID().toString();
        Files.createDirectory(journal, PosixFilePermissions.asFileAttribute(PosixFilePermissions.fromString("rwx------")));
        boolean commitDurable = false;
        try {
            writeNew(journal.resolve("plan.tmp"), serialize(id, plan));
            atomicReplace(journal.resolve("plan.tmp"), journal.resolve("plan.bin"));
            syncDirectory(journal); syncDirectory(workspace);
            step.after("prepared");

            Path origin = resolve(plan.origin.path), manifest = resolve(plan.manifest.path);
            Path destination = resolve(plan.destination);
            stageReplace(plan.origin, origin, id);
            stageReplace(plan.manifest, manifest, id);
            writeNew(stage(destination, id, "new"), plan.created);
            syncDirectory(origin.getParent()); syncDirectory(manifest.getParent());
            assertLeases(plan); // immediately before any actual user file is changed

            // Java's ATOMIC_MOVE need not honour no-clobber on Unix. A hard
            // link atomically requires a new name and retains recovery identity.
            Files.createLink(destination, stage(destination, id, "new"));
            syncDirectory(destination.getParent());
            step.after("created");
            atomicReplace(stage(origin, id, "new"), origin);
            syncDirectory(origin.getParent());
            step.after("origin");
            atomicReplace(stage(manifest, id, "new"), manifest);
            syncDirectory(manifest.getParent());
            step.after("manifest");

            writeNew(journal.resolve("committed"), new byte[0]);
            syncDirectory(journal);
            commitDurable = true;
            step.after("committed");
            finish(id, plan);
        } catch (IOException | RuntimeException problem) {
            boolean recoveredCommit;
            try {
                recoveredCommit = recoverJournal();
            } catch (IOException | RuntimeException recovery) {
                problem.addSuppressed(recovery);
                throw new IOException("Refactor interrupted; recovery is blocked. Keep the workspace closed.", problem);
            }
            if (commitDurable || recoveredCommit) return;
            throw new IOException("Refactor interrupted; recovery restored the original files.", problem);
        }
    }

    /** Recover under the same exclusive workspace gate before any user read/write. */
    void recover() throws IOException { recoverJournal(); }

    private boolean recoverJournal() throws IOException {
        requireGate();
        if (present(finished)) deleteKnownJournal(finished);
        if (!present(journal)) return false;
        requireDirectory(journal);
        Path planPath = journal.resolve("plan.bin"), committedPath = journal.resolve("committed");
        validateJournalNames(journal);
        if (!present(planPath)) {
            if (present(committedPath)) throw new IOException("Refactor commit marker lacks its plan");
            // Staging files and user mutations cannot precede a published plan.
            retireJournal();
            return false;
        }
        Journal record = deserialize(read(planPath, MAX_JOURNAL));
        Plan plan = record.plan;
        String id = record.id;
        boolean committed = present(committedPath);
        if (committed && read(committedPath, 0).length != 0)
            throw new IOException("Invalid refactor commit marker");

        Path origin = resolve(plan.origin.path), manifest = resolve(plan.manifest.path);
        Path destination = resolve(plan.destination);
        boolean originBefore = beforeOrAfter(origin, plan.origin, committed);
        boolean manifestBefore = beforeOrAfter(manifest, plan.manifest, committed);
        boolean haveDestination = present(destination);
        Path createdStage = stage(destination, id, "new");
        if (haveDestination) {
            assertBytes(destination, plan.created, "Refactor destination changed");
            if (!committed && (!present(createdStage) || !regular(createdStage)
                    || !Files.isSameFile(destination, createdStage)))
                throw new IOException("Refactor destination belongs to another writer; recovery stopped");
        } else if (committed) {
            throw new IOException("A committed refactor destination is missing; recovery stopped");
        }

        if (!committed) {
            // Validate all backups before restoring any user file.
            if (!originBefore) assertBytes(stage(origin, id, "old"), plan.origin.oldBytes, "Origin rollback backup changed");
            if (!manifestBefore) assertBytes(stage(manifest, id, "old"), plan.manifest.oldBytes, "Manifest rollback backup changed");
            if (!manifestBefore) {
                atomicReplace(stage(manifest, id, "old"), manifest);
                syncDirectory(manifest.getParent());
            }
            if (!originBefore) {
                atomicReplace(stage(origin, id, "old"), origin);
                syncDirectory(origin.getParent());
            }
            if (haveDestination) {
                Files.delete(destination);
                syncDirectory(destination.getParent());
            }
        }
        finish(id, plan);
        return committed;
    }

    private void requireGate() throws IOException {
        if (!workspaceGate.isHeldByCurrentThread())
            throw new IOException("The application must hold the exclusive workspace gate");
        requireDirectory(workspace);
    }

    private void assertLeases(Plan plan) throws IOException {
        assertBytes(resolve(plan.origin.path), plan.origin.oldBytes, "Source changed after refactor preview");
        assertBytes(resolve(plan.manifest.path), plan.manifest.oldBytes, "Manifest changed after refactor preview");
        for (Lease lease : plan.otherSources)
            assertBytes(resolve(lease.path), lease.bytes, "A source used in the move proof has changed");
        if (present(resolve(plan.destination))) throw new IOException("Refactor destination already exists");
    }

    private static boolean beforeOrAfter(Path path, Replacement replacement, boolean committed) throws IOException {
        byte[] current = read(path, MAX_FILE);
        if (!committed && Arrays.equals(current, replacement.oldBytes)) return true;
        if (Arrays.equals(current, replacement.newBytes)) return false;
        throw new IOException("Refactor file no longer matches journal; recovery stopped");
    }

    private static void stageReplace(Replacement replacement, Path original, String id) throws IOException {
        Path newer = stage(original, id, "new"), older = stage(original, id, "old");
        writeNew(newer, replacement.newBytes);
        writeNew(older, replacement.oldBytes);
        java.util.Set<java.nio.file.attribute.PosixFilePermission> permissions = Files.getPosixFilePermissions(original, NOFOLLOW);
        Files.setPosixFilePermissions(newer, permissions);
        Files.setPosixFilePermissions(older, permissions);
        forceFile(newer); forceFile(older);
    }

    private void finish(String id, Plan plan) throws IOException {
        Path origin = resolve(plan.origin.path), manifest = resolve(plan.manifest.path);
        Path destination = resolve(plan.destination);
        deleteKnownFile(stage(origin, id, "new")); deleteKnownFile(stage(origin, id, "old"));
        deleteKnownFile(stage(manifest, id, "new")); deleteKnownFile(stage(manifest, id, "old"));
        deleteKnownFile(stage(destination, id, "new"));
        syncDirectory(origin.getParent()); syncDirectory(manifest.getParent());
        retireJournal();
    }

    private void retireJournal() throws IOException {
        if (present(finished)) throw new IOException("Unfinished refactor cleanup found");
        atomicReplace(journal, finished);
        syncDirectory(workspace);
        deleteKnownJournal(finished);
    }

    private void deleteKnownJournal(Path dir) throws IOException {
        validateJournalNames(dir);
        deleteKnownFile(dir.resolve("plan.tmp")); deleteKnownFile(dir.resolve("committed"));
        deleteKnownFile(dir.resolve("plan.bin"));
        Files.delete(dir);
        syncDirectory(workspace);
    }

    private static void validateJournalNames(Path dir) throws IOException {
        requireDirectory(dir);
        try (DirectoryStream<Path> entries = Files.newDirectoryStream(dir)) {
            for (Path entry : entries) {
                String name = entry.getFileName().toString();
                if ((!name.equals("plan.tmp") && !name.equals("plan.bin") && !name.equals("committed"))
                        || !regular(entry))
                    throw new IOException("Unexpected file in refactor journal; recovery stopped");
            }
        }
    }

    private Path resolve(String relative) throws IOException {
        Path path = workspace.resolve(relative);
        if (!path.normalize().equals(path) || !path.startsWith(workspace))
            throw new IOException("Refactor path escapes the workspace");
        Path cursor = workspace;
        for (Path part : workspace.relativize(path.getParent())) {
            cursor = cursor.resolve(part);
            requireDirectory(cursor);
        }
        return path;
    }

    private static Path stage(Path target, String id, String kind) {
        return target.resolveSibling(".laxis-refactor-" + id + "-" + target.getFileName() + "." + kind);
    }

    private static String projectOf(String source) throws IOException {
        if (source == null || source.length() > 160) throw new IOException("Invalid refactor source path");
        Matcher match = SOURCE.matcher(source);
        if (!match.matches()) throw new IOException("Refactor requires a safe project source path");
        return match.group(1);
    }

    private static BasicFileAttributes attributes(Path path) throws IOException {
        return Files.readAttributes(path, BasicFileAttributes.class, NOFOLLOW);
    }

    private static boolean present(Path path) throws IOException {
        try { attributes(path); return true; }
        catch (NoSuchFileException absent) { return false; }
    }

    private static boolean regular(Path path) throws IOException { return attributes(path).isRegularFile(); }

    private static void requireDirectory(Path path) throws IOException {
        if (!attributes(path).isDirectory()) throw new IOException("Refactor directory is missing or symbolic");
    }

    private static void deleteKnownFile(Path path) throws IOException {
        if (present(path)) {
            if (!regular(path)) throw new IOException("Refactor staging entry is not a regular file");
            Files.delete(path);
        }
    }

    private static byte[] encode(String text) throws IOException {
        if (text == null || text.length() > MAX_FILE) throw new IOException("Refactor text exceeds its size bound");
        ByteBuffer encoded = StandardCharsets.UTF_8.newEncoder()
                .onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)
                .encode(CharBuffer.wrap(text));
        if (encoded.remaining() > MAX_FILE) throw new IOException("Refactor UTF-8 exceeds its byte bound");
        byte[] bytes = new byte[encoded.remaining()];
        encoded.get(bytes);
        return bytes;
    }

    private static byte[] read(Path path, int limit) throws IOException {
        if (!regular(path)) throw new IOException("Refactor path is not a regular file");
        try (FileChannel file = FileChannel.open(path, StandardOpenOption.READ, NOFOLLOW)) {
            if (file.size() > limit) throw new IOException("Refactor file exceeds its byte bound");
            ByteBuffer bytes = ByteBuffer.allocate(limit + 1);
            while (bytes.hasRemaining() && file.read(bytes) != -1) {}
            if (bytes.position() > limit) throw new IOException("Refactor file exceeds its byte bound");
            return Arrays.copyOf(bytes.array(), bytes.position());
        }
    }

    private static void assertBytes(Path path, byte[] expected, String message) throws IOException {
        if (!Arrays.equals(expected, read(path, MAX_FILE))) throw new IOException(message);
    }

    private static void writeNew(Path path, byte[] bytes) throws IOException {
        Set<OpenOption> options = new HashSet<>(
                Arrays.asList(StandardOpenOption.WRITE, StandardOpenOption.CREATE_NEW, NOFOLLOW));
        try (FileChannel file = FileChannel.open(path, options,
                PosixFilePermissions.asFileAttribute(PosixFilePermissions.fromString("rw-------")))) {
            ByteBuffer data = ByteBuffer.wrap(bytes);
            while (data.hasRemaining()) file.write(data);
            file.force(true);
        }
    }

    private static void forceFile(Path path) throws IOException {
        try (FileChannel file = FileChannel.open(path, StandardOpenOption.WRITE, NOFOLLOW)) { file.force(true); }
    }

    private static void syncDirectory(Path path) throws IOException {
        requireDirectory(path);
        try (FileChannel file = FileChannel.open(path, StandardOpenOption.READ, NOFOLLOW)) { file.force(true); }
    }

    private static void atomicReplace(Path from, Path to) throws IOException {
        Files.move(from, to, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
    }

    private static final class Journal {
        final String id;
        final Plan plan;
        Journal(String id, Plan plan) { this.id = id; this.plan = plan; }
    }

    private static byte[] serialize(String id, Plan plan) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (DataOutputStream out = new DataOutputStream(bytes)) {
            out.writeInt(MAGIC); out.writeInt(VERSION); out.writeUTF(id);
            writeReplacement(out, plan.origin); writeReplacement(out, plan.manifest);
            out.writeUTF(plan.destination); writeValue(out, plan.created);
            out.writeInt(plan.otherSources.size());
            for (Lease lease : plan.otherSources) { out.writeUTF(lease.path); writeValue(out, lease.bytes); }
        }
        if (bytes.size() > MAX_JOURNAL) throw new IOException("Refactor journal exceeds its byte bound");
        return bytes.toByteArray();
    }

    private static void writeReplacement(DataOutputStream out, Replacement replacement) throws IOException {
        out.writeUTF(replacement.path);
        writeValue(out, replacement.oldBytes); writeValue(out, replacement.newBytes);
    }

    private static void writeValue(DataOutputStream out, byte[] bytes) throws IOException {
        out.writeInt(bytes.length); out.write(bytes);
    }

    private static byte[] readValue(DataInputStream in) throws IOException {
        int length = in.readInt();
        if (length < 0 || length > MAX_FILE) throw new IOException("Invalid refactor journal text length");
        byte[] bytes = new byte[length];
        in.readFully(bytes);
        StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes));
        return bytes;
    }

    private static Journal deserialize(byte[] bytes) throws IOException {
        try (DataInputStream in = new DataInputStream(new ByteArrayInputStream(bytes))) {
            if (in.readInt() != MAGIC || in.readInt() != VERSION) throw new IOException("Invalid refactor journal header");
            String id = in.readUTF();
            if (!UUID_TEXT.matcher(id).matches()) throw new IOException("Invalid refactor journal ID");
            Replacement origin = new Replacement(in.readUTF(), readValue(in), readValue(in));
            Replacement manifest = new Replacement(in.readUTF(), readValue(in), readValue(in));
            String target = in.readUTF();
            byte[] created = readValue(in);
            int count = in.readInt();
            if (count < 0 || count > MAX_LEASES) throw new IOException("Invalid refactor journal lease count");
            List<Lease> leases = new ArrayList<>(count);
            for (int i = 0; i < count; ++i) leases.add(new Lease(in.readUTF(), readValue(in)));
            if (in.read() != -1) throw new IOException("Unexpected data in refactor journal");
            return new Journal(id, new Plan(origin, manifest, target, created, leases));
        }
    }
}
