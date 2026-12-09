package org.nativelisp.studio;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.nio.channels.FileChannel;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.nio.file.attribute.PosixFilePermissions;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Objects;
import java.util.Set;
import java.util.concurrent.locks.ReentrantLock;

/** Private, bounded editor checkpoints; never reads or writes a workspace source file. */
final class LocalHistoryStore {
    private static final String STATE = "laxis-local-history.bin", STAGED = "laxis-local-history.tmp";
    private static final int MAGIC = 0x4c584c48, VERSION = 1, DIGEST_BYTES = 32;
    static final int MAX_TEXT_BYTES = 256 * 1024, MAX_DRAFTS = 16, MAX_PER_FILE = 12;
    private static final int MAX_TOTAL_BYTES = 4 * 1024 * 1024, MAX_REVISIONS = 128, MAX_PATH_BYTES = 1024;
    private static final LinkOption NOFOLLOW = LinkOption.NOFOLLOW_LINKS;

    static final class Revision {
        final long id, timestamp;
        final String path, text;

        private Revision(long id, long timestamp, String path, String text) {
            this.id = id; this.timestamp = timestamp; this.path = path; this.text = text;
        }
    }

    static final class Draft {
        final long id, timestamp;
        final String path, diskBase, text;

        private Draft(long id, long timestamp, String path, String diskBase, String text) {
            this.id = id; this.timestamp = timestamp; this.path = path; this.diskBase = diskBase; this.text = text;
        }
    }

    interface Step { void after(String point) throws IOException; }
    private final Path directory, statePath, stagedPath;
    private final ReentrantLock workspaceGate;
    private final Step step;

    LocalHistoryStore(Path privateMetadataDirectory, ReentrantLock workspaceGate) throws IOException {
        this(privateMetadataDirectory, workspaceGate, point -> {});
    }

    LocalHistoryStore(Path privateMetadataDirectory, ReentrantLock workspaceGate, Step step) throws IOException {
        if (privateMetadataDirectory == null || workspaceGate == null || step == null
                || Files.isSymbolicLink(privateMetadataDirectory))
            throw new IOException("Private history storage and the workspace gate are required");
        directory = privateMetadataDirectory.toRealPath();
        requireDirectory();
        this.workspaceGate = workspaceGate;
        this.step = step;
        statePath = directory.resolve(STATE);
        stagedPath = directory.resolve(STAGED);
    }

    /** Store a known saved revision. Repeated captures of the same latest bytes are a no-op. */
    void capture(String relativePath, String text) throws IOException {
        requireGate();
        validatePath(relativePath);
        checkedText(text, MAX_TEXT_BYTES);
        State updated = load().copy();
        int perFile = 0;
        for (int i = updated.revisions.size() - 1; i >= 0; --i) {
            Revision previous = updated.revisions.get(i);
            if (!previous.path.equals(relativePath)) continue;
            if (perFile == 0 && previous.text.equals(text)) return;
            if (++perFile >= MAX_PER_FILE) updated.revisions.remove(i);
        }
        long id=updated.allocate();
        updated.revisions.add(new Revision(id,System.currentTimeMillis(),relativePath,text));
        persist(updated,id);
    }

    /** Newest first. */
    List<Revision> revisions(String relativePath) throws IOException {
        requireGate();
        validatePath(relativePath);
        List<Revision> matches = new ArrayList<>();
        final State snapshot = load();
        for (int i = snapshot.revisions.size() - 1; i >= 0; --i) {
            Revision revision = snapshot.revisions.get(i);
            if (revision.path.equals(relativePath)) matches.add(revision);
        }
        return Collections.unmodifiableList(matches);
    }

    /** Keep an unsaved draft and the exact saved base from which it diverged. */
    void saveDraft(String relativePath, String diskBase, String draft) throws IOException {
        requireGate();
        validatePath(relativePath);
        if (diskBase != null) checkedText(diskBase, MAX_TEXT_BYTES);
        checkedText(draft, MAX_TEXT_BYTES);
        if (Objects.equals(diskBase, draft)) {
            clearDraft(relativePath);
            return;
        }
        State updated = load().copy();
        int index = updated.draftFor(relativePath);
        if (index >= 0) {
            Draft previous = updated.drafts.get(index);
            if (Objects.equals(previous.diskBase, diskBase) && previous.text.equals(draft)) return;
            updated.drafts.remove(index);
        } else if (updated.drafts.size() >= MAX_DRAFTS) {
            throw new IOException("Crash recovery cannot protect another draft; save or review an existing draft first");
        }
        updated.drafts.add(new Draft(updated.allocate(), System.currentTimeMillis(), relativePath, diskBase, draft));
        persist(updated);
    }

    /** Newest first; expose for user review, never auto-apply to a source file. */
    List<Draft> drafts() throws IOException {
        requireGate();
        ArrayList<Draft> result = new ArrayList<>(load().drafts);
        Collections.reverse(result);
        return Collections.unmodifiableList(result);
    }

    Draft draft(String relativePath) throws IOException {
        requireGate();
        validatePath(relativePath);
        State snapshot = load();
        int index = snapshot.draftFor(relativePath);
        return index < 0 ? null : snapshot.drafts.get(index);
    }

    /** Use when a source save has completed and the saved text is exact. */
    boolean clearDraft(String relativePath, String savedText) throws IOException {
        requireGate();
        validatePath(relativePath);
        Draft draft = draft(relativePath);
        return draft != null && draft.text.equals(savedText) && clearDraft(draft);
    }

    /** Use for a confirmed discard, preserving anything recorded after the preview. */
    boolean clearDraft(Draft expected) throws IOException {
        requireGate();
        if (expected == null) return false;
        State updated = load().copy();
        int index = updated.draftFor(expected.path);
        if (index < 0 || updated.drafts.get(index).id != expected.id) return false;
        updated.drafts.remove(index);
        persist(updated);
        return true;
    }

    /** Use only when the caller holds the gate and has already checked the latest editor snapshot. */
    void clearDraft(String relativePath) throws IOException {
        requireGate();
        validatePath(relativePath);
        clearDraft(draft(relativePath));
    }

    /** Exact, bounded read for a draft's base verification; no symlink traversal. */
    String readWorkspaceText(Path privateWorkspace, String relativePath) throws IOException {
        requireGate();
        validatePath(relativePath);
        if (privateWorkspace == null || Files.isSymbolicLink(privateWorkspace))
            throw new IOException("Private workspace is missing or symbolic");
        Path root=privateWorkspace.toRealPath();
        if (!Files.readAttributes(root,BasicFileAttributes.class,NOFOLLOW).isDirectory())
            throw new IOException("Private workspace is not a directory");
        Path target=root;
        String[] parts=relativePath.split("/");
        for (int i=0; i<parts.length; ++i) {
            target=target.resolve(parts[i]);
            BasicFileAttributes attributes=optionalAttributes(target);
            if (attributes==null) return null;
            if (i<parts.length-1 ? !attributes.isDirectory() : !attributes.isRegularFile())
                throw new IOException("Editor path is not a regular workspace file or contains a symbolic directory");
        }
        try (FileChannel file=FileChannel.open(target,StandardOpenOption.READ,NOFOLLOW)) {
            long length=file.size();
            if(length>MAX_TEXT_BYTES)throw new IOException("Workspace text exceeds local history's byte bound");
            ByteBuffer bytes=ByteBuffer.allocate(Math.toIntExact(length));
            while(bytes.hasRemaining()&&file.read(bytes)!=-1) {}
            if(bytes.hasRemaining()||file.read(ByteBuffer.allocate(1))!=-1)
                throw new IOException("Workspace text changed size while reading");
            bytes.flip();
            return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                    .onUnmappableCharacter(CodingErrorAction.REPORT).decode(bytes).toString();
        }
    }

    private void requireGate() throws IOException {
        if (!workspaceGate.isHeldByCurrentThread())
            throw new IOException("Local history requires the workspace gate");
        requireDirectory();
    }

    private void requireDirectory() throws IOException {
        if (!Files.readAttributes(directory, BasicFileAttributes.class, NOFOLLOW).isDirectory())
            throw new IOException("Local history directory is missing or symbolic");
    }

    private static BasicFileAttributes optionalAttributes(Path path) throws IOException {
        try { return Files.readAttributes(path, BasicFileAttributes.class, NOFOLLOW); }
        catch (NoSuchFileException absent) { return null; }
    }

    private static BasicFileAttributes optionalFile(Path path) throws IOException {
        BasicFileAttributes attributes = optionalAttributes(path);
        if (attributes != null && !attributes.isRegularFile())
            throw new IOException("Local history storage is not a regular file");
        return attributes;
    }

    private State load() throws IOException {
        // Other Studio instances share the workspace gate but not this
        // object's memory. Re-read state so they cannot clobber one another.
        if (optionalFile(stagedPath) != null) {
            Files.delete(stagedPath);
            syncDirectory();
        }
        return optionalFile(statePath) == null ? new State() : deserialize(readState());
    }

    private byte[] readState() throws IOException {
        try (FileChannel file = FileChannel.open(statePath, StandardOpenOption.READ, NOFOLLOW)) {
            long length = file.size();
            if (length < DIGEST_BYTES || length > MAX_TOTAL_BYTES)
                throw new IOException("Local history size is invalid");
            ByteBuffer bytes = ByteBuffer.allocate(Math.toIntExact(length));
            while (bytes.hasRemaining() && file.read(bytes) != -1) {}
            if (bytes.hasRemaining() || file.read(ByteBuffer.allocate(1)) != -1)
                throw new IOException("Local history size changed while reading");
            return bytes.array();
        }
    }

    private void persist(State updated) throws IOException {
        persist(updated,0);
    }

    private void persist(State updated,long retainRevision) throws IOException {
        while (updated.revisions.size() > MAX_REVISIONS) updated.revisions.remove(0);
        int estimate=24+DIGEST_BYTES;
        for (Revision row : updated.revisions) estimate+=rowSize(row.path,row.text);
        for (Draft row : updated.drafts)
            estimate+=rowSize(row.path,row.text)+1+(row.diskBase==null?0:4+utf8Size(row.diskBase));
        while (estimate > MAX_TOTAL_BYTES && !updated.revisions.isEmpty()) {
            Revision removed=updated.revisions.remove(0);
            if(removed.id==retainRevision)throw new IOException("Crash recovery drafts leave no room for this revision");
            estimate-=rowSize(removed.path,removed.text);
        }
        if (estimate > MAX_TOTAL_BYTES)
            throw new IOException("Crash recovery drafts exceed their local storage limit; review or save one first");
        byte[] bytes=serialize(updated);
        if (bytes.length!=estimate) throw new IOException("Invalid local history serialized size");
        try (FileChannel staged = FileChannel.open(stagedPath, new HashSet<>(Arrays.asList(
                    StandardOpenOption.WRITE, StandardOpenOption.CREATE_NEW, NOFOLLOW)),
                    PosixFilePermissions.asFileAttribute(PosixFilePermissions.fromString("rw-------")))) {
            ByteBuffer buffer = ByteBuffer.wrap(bytes);
            while (buffer.hasRemaining()) staged.write(buffer);
            staged.force(true);
        }
        step.after("staged");
        optionalFile(statePath);
        Files.move(stagedPath, statePath, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
        syncDirectory();
        step.after("published");
    }

    private void syncDirectory() throws IOException {
        requireDirectory();
        try (FileChannel channel = FileChannel.open(directory, StandardOpenOption.READ, NOFOLLOW)) { channel.force(true); }
    }

    private static final class State {
        long next = 1;
        final ArrayList<Revision> revisions = new ArrayList<>();
        final ArrayList<Draft> drafts = new ArrayList<>();

        State copy() {
            State updated = new State();
            updated.next = next;
            updated.revisions.addAll(revisions);
            updated.drafts.addAll(drafts);
            return updated;
        }

        long allocate() throws IOException {
            if (next == Long.MAX_VALUE) throw new IOException("Local history revision limit reached");
            return next++;
        }

        int draftFor(String path) {
            for (int i = 0; i < drafts.size(); ++i) if (drafts.get(i).path.equals(path)) return i;
            return -1;
        }
    }

    private static byte[] serialize(State snapshot) throws IOException {
        ByteArrayOutputStream payload = new ByteArrayOutputStream();
        try (DataOutputStream out = new DataOutputStream(payload)) {
            out.writeInt(MAGIC); out.writeInt(VERSION); out.writeLong(snapshot.next);
            out.writeInt(snapshot.revisions.size());
            for (Revision row : snapshot.revisions) {
                writeRow(out, row.id, row.timestamp, row.path, row.text);
            }
            out.writeInt(snapshot.drafts.size());
            for (Draft row : snapshot.drafts) {
                writeRow(out, row.id, row.timestamp, row.path, row.text);
                out.writeBoolean(row.diskBase != null);
                if (row.diskBase != null) writeText(out, row.diskBase, MAX_TEXT_BYTES);
            }
        }
        byte[] body = payload.toByteArray();
        payload.write(sha256(body), 0, DIGEST_BYTES);
        return payload.toByteArray();
    }

    private static State deserialize(byte[] bytes) throws IOException {
        final int length = bytes.length - DIGEST_BYTES;
        final byte[] payload = Arrays.copyOf(bytes, length);
        if (!MessageDigest.isEqual(Arrays.copyOfRange(bytes, length, bytes.length), sha256(payload)))
            throw new IOException("Local history checksum failed; the stored data was not used");
        State snapshot = new State();
        Set<Long> ids = new HashSet<>();
        try (DataInputStream in = new DataInputStream(new ByteArrayInputStream(payload))) {
            if (in.readInt() != MAGIC || in.readInt() != VERSION)
                throw new IOException("Invalid local history format");
            snapshot.next = in.readLong();
            if (snapshot.next < 1) throw new IOException("Invalid local history revision sequence");
            int revisionCount = count(in, MAX_REVISIONS);
            java.util.Map<String, Integer> perFile = new java.util.HashMap<>();
            long previous = 0;
            for (int i = 0; i < revisionCount; ++i) {
                long id = uniqueId(in, previous, snapshot.next, ids), time = in.readLong();
                String path = readPath(in), text = readText(in, MAX_TEXT_BYTES);
                if (perFile.merge(path, 1, Integer::sum) > MAX_PER_FILE)
                    throw new IOException("Too many local history revisions for one file");
                previous = id;
                snapshot.revisions.add(new Revision(id, time, path, text));
            }
            int draftCount = count(in, MAX_DRAFTS);
            Set<String> paths = new HashSet<>();
            previous = 0;
            for (int i = 0; i < draftCount; ++i) {
                long id = uniqueId(in, previous, snapshot.next, ids), time = in.readLong();
                String path = readPath(in), text = readText(in, MAX_TEXT_BYTES);
                String base = in.readBoolean() ? readText(in, MAX_TEXT_BYTES) : null;
                if (!paths.add(path) || text.equals(base)) throw new IOException("Invalid crash recovery draft");
                previous = id;
                snapshot.drafts.add(new Draft(id, time, path, base, text));
            }
            if (in.read() != -1) throw new IOException("Unexpected trailing local history data");
        }
        return snapshot;
    }

    private static int count(DataInputStream in, int max) throws IOException {
        int count = in.readInt();
        if (count < 0 || count > max) throw new IOException("Local history record count exceeds its bound");
        return count;
    }

    private static long uniqueId(DataInputStream in, long previous, long next, Set<Long> ids) throws IOException {
        long id = in.readLong();
        if (id <= previous || id >= next || !ids.add(id)) throw new IOException("Invalid local history revision ID");
        return id;
    }

    private static int rowSize(String path,String text) {
        return 24+utf8Size(path)+utf8Size(text);
    }

    private static int utf8Size(String value) {
        int bytes=0;
        for (int i=0;i<value.length();++i) {
            char c=value.charAt(i);
            if(c<=0x7f)bytes+=1;
            else if(c<=0x7ff)bytes+=2;
            else if(Character.isHighSurrogate(c)){bytes+=4;++i;}
            else bytes+=3;
        }
        return bytes;
    }

    private static void writeRow(DataOutputStream out,long id,long timestamp,String path,String text) throws IOException {
        out.writeLong(id); out.writeLong(timestamp);
        writeText(out, path, MAX_PATH_BYTES);
        writeText(out, text, MAX_TEXT_BYTES);
    }

    private static void validatePath(String path) throws IOException {
        checkedText(path, MAX_PATH_BYTES);
        for (String segment : path.split("/", -1)) {
            if (segment.isEmpty() || segment.charAt(0) == '.' || segment.indexOf('\\') >= 0
                    || segment.indexOf(':') >= 0 || segment.chars().anyMatch(Character::isISOControl))
                throw new IOException("Local history requires a safe relative editor path");
        }
    }

    private static String readPath(DataInputStream in) throws IOException {
        String path = readText(in, MAX_PATH_BYTES);
        validatePath(path);
        return path;
    }

    private static void writeText(DataOutputStream out, String text, int max) throws IOException {
        ByteBuffer bytes = checkedText(text,max);
        out.writeInt(bytes.remaining());
        out.write(bytes.array(), bytes.arrayOffset()+bytes.position(), bytes.remaining());
    }

    private static ByteBuffer checkedText(String text, int max) throws IOException {
        if (text == null || text.length() > max) throw new IOException("Local history text exceeds its size bound");
        ByteBuffer bytes = StandardCharsets.UTF_8.newEncoder().onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT).encode(CharBuffer.wrap(text));
        if (bytes.remaining() > max) throw new IOException("Local history UTF-8 exceeds its byte bound");
        return bytes;
    }

    private static String readText(DataInputStream in, int max) throws IOException {
        byte[] bytes = new byte[count(in, max)];
        in.readFully(bytes);
        return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes)).toString();
    }

    private static byte[] sha256(byte[] bytes) {
        try { return MessageDigest.getInstance("SHA-256").digest(bytes); }
        catch (NoSuchAlgorithmException impossible) { throw new AssertionError(impossible); }
    }
}
