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
import java.util.Collections;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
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
    private static final String LAST = "laxis-last-refactor.bin", LAST_STAGE = "laxis-last-refactor.tmp";
    private static final int MAGIC = 0x4c585246, MOVE_VERSION = 1, REPLACE_VERSION = 2, UNDO_VERSION = 3;
    private static final int CHECKPOINT_MAGIC = 0x4c585255, DIGEST_BYTES = 32;
    private static final int MAX_FILE = 65536, MAX_LEASES = 8, MAX_JOURNAL = 2 * 1024 * 1024;
    private static final Pattern SOURCE = Pattern.compile("projects/([a-z][a-z0-9-]{0,39})/src/[a-z][a-z0-9-]{0,63}\\.lxs");
    private static final Pattern REFACTORABLE = Pattern.compile(
            "projects/([a-z][a-z0-9-]{0,39})/(?:src|tests)/[a-z][a-z0-9-]{0,63}\\.lxs");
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
        private final List<Replacement> edits;
        private final String destination;
        private final byte[] created;
        private final List<Lease> leases;
        private final Journal undoOf;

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
            edits = Arrays.asList(origin, manifest);
            undoOf = null;
            this.destination = destination; created = content.clone();
            this.leases = new ArrayList<>(otherSources);
        }

        static Plan forReplacements(List<Replacement> edits, List<Lease> leases) throws IOException {
            return new Plan(edits, leases);
        }

        private Plan(List<Replacement> replacements, List<Lease> proof) throws IOException {
            if (replacements == null || replacements.isEmpty() || replacements.size() > MAX_LEASES
                    || proof == null || proof.isEmpty() || proof.size() > MAX_LEASES)
                throw new IOException("Invalid project replacement plan");
            edits = new ArrayList<>(replacements);
            leases = new ArrayList<>(proof);
            destination = null;
            created = null;
            undoOf = null;
            String project = null;
            Set<String> seen = new HashSet<>();
            for (Replacement edit : edits) {
                if (edit == null || !seen.add(edit.path))
                    throw new IOException("Invalid or duplicate project replacement");
                String owner = projectOf(edit.path, REFACTORABLE);
                if (project == null) project = owner;
                else if (!project.equals(owner))
                    throw new IOException("Refactor paths must belong to one private project");
            }
            String manifest = "projects/" + project + "/" + project + ".lxp";
            for (Lease lease : leases) {
                if (lease == null || !seen.add(lease.path)
                        || (!manifest.equals(lease.path) && !project.equals(projectOf(lease.path, REFACTORABLE))))
                    throw new IOException("Invalid or duplicate project replacement lease");
            }
            if (!seen.contains(manifest) || seen.size() > MAX_LEASES + 1)
                throw new IOException("Project replacement requires the manifest and at most eight sources");
        }
        private Plan(Journal forward) throws IOException {
            if (forward.plan.undoOf != null) throw new IOException("An undo cannot be inverted");
            undoOf=forward;
            Plan applied=forward.plan;
            edits=new ArrayList<>(applied.edits.size());
            for (Replacement edit : applied.edits)
                edits.add(new Replacement(edit.path, edit.newBytes, edit.oldBytes));
            destination=applied.destination;
            created=applied.created;
            leases=applied.leases;
        }

        boolean removesDestination() { return undoOf != null && destination != null; }
    }

    static final class UndoEdit {
        final String path, before, after;
        final boolean remove;

        private UndoEdit(String path, byte[] before, byte[] after) {
            this.path=path;
            this.before=new String(before,StandardCharsets.UTF_8);
            this.after=after==null?null:new String(after,StandardCharsets.UTF_8);
            remove=after==null;
        }
    }

    static final class Undo {
        final List<UndoEdit> edits;
        private final byte[] checkpoint;
        private final Plan inverse;

        private Undo(byte[] checkpoint, Plan inverse) {
            this.checkpoint=checkpoint.clone(); this.inverse=inverse;
            List<UndoEdit> changes=new ArrayList<>();
            for (Replacement edit : inverse.edits)
                changes.add(new UndoEdit(edit.path,edit.oldBytes,edit.newBytes));
            if (inverse.removesDestination()) changes.add(new UndoEdit(inverse.destination,inverse.created,null));
            edits=Collections.unmodifiableList(changes);
        }
    }

    // Package-private fault hook for the disposable JVM fixture only.
    interface Step { void after(String point) throws IOException; }
    private final Path workspace, journal, finished, history, last, lastStage;
    private final ReentrantLock workspaceGate;
    private final Step step;

    RefactorFileTransaction(Path privateWorkspace, ReentrantLock workspaceGate) throws IOException {
        this(privateWorkspace,null,workspaceGate,point -> {});
    }
    RefactorFileTransaction(Path privateWorkspace, ReentrantLock workspaceGate, Step step) throws IOException {
        this(privateWorkspace,null,workspaceGate,step);
    }

    RefactorFileTransaction(Path privateWorkspace, Path privateHistoryDirectory,
                            ReentrantLock workspaceGate) throws IOException {
        this(privateWorkspace,privateHistoryDirectory,workspaceGate,point -> {});
    }

    RefactorFileTransaction(Path privateWorkspace, Path privateHistoryDirectory,
                            ReentrantLock workspaceGate, Step step) throws IOException {
        if (privateWorkspace == null || workspaceGate == null || step == null
                || Files.isSymbolicLink(privateWorkspace))
            throw new IOException("The private workspace and its gate are required");
        this.workspace = privateWorkspace.toRealPath();
        requireDirectory(workspace);
        journal = workspace.resolve(PENDING); finished = workspace.resolve(FINISHED);
        if (privateHistoryDirectory == null) {
            history=null; last=null; lastStage=null;
        } else {
            if (Files.isSymbolicLink(privateHistoryDirectory))
                throw new IOException("Refactor history directory is symbolic");
            history=privateHistoryDirectory.toRealPath();
            requireDirectory(history);
            if(history.startsWith(workspace))throw new IOException("Refactor history must be outside the workspace");
            last=history.resolve(LAST); lastStage=history.resolve(LAST_STAGE);
        }
        this.workspaceGate = workspaceGate; this.step = step;
    }

    boolean hasUndo() throws IOException {
        requireGate();
        return history!=null && present(last);
    }

    Undo previewUndo() throws IOException {
        requireGate();
        assertIdle();
        if(history==null||!present(last))throw new IOException("No saved refactor to undo");
        byte[] checkpoint=read(last,MAX_JOURNAL+DIGEST_BYTES+4);
        Plan inverse=new Plan(readCheckpoint(checkpoint));
        assertLeases(inverse);
        return new Undo(checkpoint,inverse);
    }

    void undoLast(Undo shown) throws IOException {
        requireGate();
        assertIdle();
        if(shown==null||history==null||!present(last)||
           !Arrays.equals(shown.checkpoint,read(last,MAX_JOURNAL+DIGEST_BYTES+4)))
            throw new IOException("The last refactor changed; preview Undo again");
        apply(shown.inverse);
    }

    private void assertIdle() throws IOException {
        if (present(journal) || present(finished))
            throw new IOException("Recover the previous refactor before applying another plan");
    }

    void apply(Plan plan) throws IOException {
        requireGate();
        if (plan == null) throw new IOException("Refactor plan is required");
        assertIdle();
        if (history!=null) {
            requireDirectory(history);
            if (present(last)&&!regular(last))throw new IOException("Refactor history is not a regular file");
            if (present(lastStage)&&!regular(lastStage))throw new IOException("Refactor history stage is not a regular file");
        }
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

            for (Replacement edit : plan.edits) {
                Path target = resolve(edit.path);
                stageReplace(edit, target, id);
                syncDirectory(target.getParent());
            }
            Path destination = plan.destination == null ? null : resolve(plan.destination);
            if (destination != null && !plan.removesDestination()) {
                writeNew(stage(destination, id, "new"), plan.created);
                syncDirectory(destination.getParent());
            }
            assertLeases(plan); // immediately before any actual user file is changed

            if (destination != null && !plan.removesDestination()) {
                // Java's ATOMIC_MOVE need not honour no-clobber on Unix. A hard
                // link atomically requires a new name and retains recovery identity.
                Files.createLink(destination, stage(destination, id, "new"));
                syncDirectory(destination.getParent());
                step.after("created");
            }
            for (int i = 0; i < plan.edits.size(); ++i) {
                Path target = resolve(plan.edits.get(i).path);
                atomicReplace(stage(target, id, "new"), target);
                syncDirectory(target.getParent());
                step.after(destination == null || plan.removesDestination()
                           ? "replacement-" + i : (i == 0 ? "origin" : "manifest"));
            }
            if (plan.removesDestination()) {
                assertBytes(destination, plan.created, "Moved file changed after Undo preview");
                Path removed=stage(destination,id,"removed");
                // Keep the original inode and permissions available for rollback.
                Files.createLink(removed,destination);
                syncDirectory(destination.getParent());
                step.after("removal-staged");
                Files.delete(destination);
                syncDirectory(destination.getParent());
                step.after("removed");
            }

            writeNew(journal.resolve("committed"), new byte[0]);
            syncDirectory(journal);
            commitDurable = true;
            step.after("committed");
            finish(id, plan, true);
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

        boolean[] before = new boolean[plan.edits.size()];
        for (int i = 0; i < before.length; ++i) {
            Replacement edit = plan.edits.get(i);
            before[i] = beforeOrAfter(resolve(edit.path), edit, committed);
        }
        Path destination = plan.destination == null ? null : resolve(plan.destination);
        boolean haveDestination = destination != null && present(destination);
        Path removed=plan.removesDestination()?stage(destination,id,"removed"):null;
        boolean haveRemoved=removed!=null && present(removed);
        if (plan.removesDestination()) {
            if(haveDestination) {
                if(committed)throw new IOException("An undone Move destination was recreated; recovery stopped");
                assertBytes(destination,plan.created,"Moved file changed during Undo");
                if(haveRemoved&&(!regular(removed)||!Files.isSameFile(destination,removed)))
                    throw new IOException("Undo destination belongs to another writer; recovery stopped");
            } else if(!committed&&!haveRemoved) {
                throw new IOException("Undo rollback is missing the moved file; recovery stopped");
            }
            if(haveRemoved)assertBytes(removed,plan.created,"Undo rollback staged file changed");
        } else if (haveDestination) {
            assertBytes(destination, plan.created, "Refactor destination changed");
            Path createdStage = stage(destination, id, "new");
            if (!committed && (!present(createdStage) || !regular(createdStage)
                    || !Files.isSameFile(destination, createdStage)))
                throw new IOException("Refactor destination belongs to another writer; recovery stopped");
        } else if (committed && destination != null) {
            throw new IOException("A committed refactor destination is missing; recovery stopped");
        }

        if (!committed) {
            // Validate all backups before restoring any user file.
            for (int i = 0; i < before.length; ++i) {
                if (before[i]) continue;
                Replacement edit = plan.edits.get(i);
                assertBytes(stage(resolve(edit.path), id, "old"), edit.oldBytes, "Refactor rollback backup changed");
            }
            for (int i = before.length - 1; i >= 0; --i) {
                if (before[i]) continue;
                Path target = resolve(plan.edits.get(i).path);
                atomicReplace(stage(target, id, "old"), target);
                syncDirectory(target.getParent());
            }
            if (plan.removesDestination() && !haveDestination) {
                Files.createLink(destination,removed);
                syncDirectory(destination.getParent());
            } else if (!plan.removesDestination() && haveDestination) {
                Files.delete(destination);
                syncDirectory(destination.getParent());
            }
        }
        finish(id, plan, committed);
        return committed;
    }

    private void requireGate() throws IOException {
        if (!workspaceGate.isHeldByCurrentThread())
            throw new IOException("The application must hold the exclusive workspace gate");
        requireDirectory(workspace);
    }

    private void assertLeases(Plan plan) throws IOException {
        for (Replacement edit : plan.edits)
            assertBytes(resolve(edit.path), edit.oldBytes, "A file changed after refactor preview");
        for (Lease lease : plan.leases)
            assertBytes(resolve(lease.path), lease.bytes, "A file used in the refactor proof has changed");
        if (plan.removesDestination())
            assertBytes(resolve(plan.destination),plan.created,"Moved file changed after Undo preview");
        else if (plan.destination != null && present(resolve(plan.destination)))
            throw new IOException("Refactor destination already exists");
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

    private void finish(String id, Plan plan, boolean committed) throws IOException {
        if(committed) updateCheckpoint(id,plan);
        for (Replacement edit : plan.edits) {
            Path target = resolve(edit.path);
            deleteKnownFile(stage(target, id, "new"));
            deleteKnownFile(stage(target, id, "old"));
            syncDirectory(target.getParent());
        }
        if (plan.destination != null) {
            Path destination = resolve(plan.destination);
            deleteKnownFile(stage(destination, id, plan.removesDestination()?"removed":"new"));
            syncDirectory(destination.getParent());
        }
        retireJournal();
    }

    private void updateCheckpoint(String id,Plan plan) throws IOException {
        if(history==null) {
            if(plan.undoOf!=null)throw new IOException("Undo history storage must be available to recover");
            return;
        }
        requireDirectory(history);
        if(plan.undoOf!=null) {
            if(present(last)) {
                Journal stored=readCheckpoint(read(last,MAX_JOURNAL+DIGEST_BYTES+4));
                if(!Arrays.equals(serialize(stored.id,stored.plan),serialize(plan.undoOf.id,plan.undoOf.plan)))
                    throw new IOException("A newer refactor checkpoint exists; recovery stopped");
                deleteKnownFile(last);
            }
            syncDirectory(history);
            return;
        }
        if(present(last)&&!regular(last))throw new IOException("Refactor history is not a regular file");
        byte[] journalBytes=serialize(id,plan);
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        try(DataOutputStream out=new DataOutputStream(bytes)) {
            out.writeInt(CHECKPOINT_MAGIC);
            out.write(journalBytes);
            out.write(digest(journalBytes));
        }
        deleteKnownFile(lastStage);
        writeNew(lastStage,bytes.toByteArray());
        atomicReplace(lastStage,last);
        syncDirectory(history);
    }

    private byte[] digest(byte[] bytes) {
        try {
            MessageDigest state=MessageDigest.getInstance("SHA-256");
            state.update(workspace.toString().getBytes(StandardCharsets.UTF_8));
            state.update((byte)0);
            return state.digest(bytes);
        }
        catch (NoSuchAlgorithmException impossible) { throw new AssertionError(impossible); }
    }

    private Journal readCheckpoint(byte[] bytes) throws IOException {
        if(bytes.length<4+DIGEST_BYTES||ByteBuffer.wrap(bytes).getInt()!=CHECKPOINT_MAGIC)
            throw new IOException("Invalid last-refactor history record");
        int end=bytes.length-DIGEST_BYTES;
        byte[] payload=Arrays.copyOfRange(bytes,4,end);
        if(!MessageDigest.isEqual(Arrays.copyOfRange(bytes,end,bytes.length),digest(payload)))
            throw new IOException("Last-refactor history checksum failed");
        return deserialize(payload,false);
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
        return projectOf(source, SOURCE);
    }

    private static String projectOf(String source, Pattern allowed) throws IOException {
        if (source == null || source.length() > 160) throw new IOException("Invalid refactor source path");
        Matcher match = allowed.matcher(source);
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
            out.writeInt(MAGIC);
            if(plan.undoOf!=null) {
                out.writeInt(UNDO_VERSION);
                out.writeUTF(id);
                byte[] forward=serialize(plan.undoOf.id,plan.undoOf.plan);
                out.writeInt(forward.length);
                out.write(forward);
            } else {
                boolean move = plan.destination != null;
                out.writeInt(move ? MOVE_VERSION : REPLACE_VERSION);
                out.writeUTF(id);
                if (!move) out.writeInt(plan.edits.size());
                for (Replacement edit : plan.edits) writeReplacement(out, edit);
                if (move) { out.writeUTF(plan.destination); writeValue(out, plan.created); }
                out.writeInt(plan.leases.size());
                for (Lease lease : plan.leases) { out.writeUTF(lease.path); writeValue(out, lease.bytes); }
            }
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
        return deserialize(bytes,true);
    }

    private static Journal deserialize(byte[] bytes,boolean allowUndo) throws IOException {
        try (DataInputStream in = new DataInputStream(new ByteArrayInputStream(bytes))) {
            if (in.readInt() != MAGIC) throw new IOException("Invalid refactor journal header");
            int version = in.readInt();
            if (version != MOVE_VERSION && version != REPLACE_VERSION && !(allowUndo && version==UNDO_VERSION))
                throw new IOException("Invalid refactor journal version");
            boolean move = version == MOVE_VERSION;
            String id = in.readUTF();
            if (!UUID_TEXT.matcher(id).matches()) throw new IOException("Invalid refactor journal ID");
            if(version==UNDO_VERSION) {
                int length=in.readInt();
                if(length<1||length>MAX_JOURNAL)throw new IOException("Invalid Undo journal length");
                byte[] forward=new byte[length];
                in.readFully(forward);
                if(in.read()!=-1)throw new IOException("Unexpected data in Undo journal");
                return new Journal(id,new Plan(deserialize(forward,false)));
            }
            int editCount = move ? 2 : in.readInt();
            if (editCount < 1 || editCount > MAX_LEASES)
                throw new IOException("Invalid refactor journal edit count");
            List<Replacement> edits = new ArrayList<>(editCount);
            for (int i = 0; i < editCount; ++i)
                edits.add(new Replacement(in.readUTF(), readValue(in), readValue(in)));
            String target = move ? in.readUTF() : null;
            byte[] created = move ? readValue(in) : null;
            int count = in.readInt();
            if (count < 0 || count > MAX_LEASES) throw new IOException("Invalid refactor journal lease count");
            List<Lease> leases = new ArrayList<>(count);
            for (int i = 0; i < count; ++i) leases.add(new Lease(in.readUTF(), readValue(in)));
            if (in.read() != -1) throw new IOException("Unexpected data in refactor journal");
            return new Journal(id, move ? new Plan(edits.get(0), edits.get(1), target, created, leases)
                                        : Plan.forReplacements(edits, leases));
        }
    }
}
