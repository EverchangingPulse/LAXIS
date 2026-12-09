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
        Path planPath = journal.resol