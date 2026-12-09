package org.nativelisp.app;

import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.DigestException;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;

/**
 * Saved state for one standalone app package, never for a Studio workspace.
 * This only verifies/framing opaque bytes; state meaning belongs to LAXIS.
 * The Activity serializes all reads and updates on its process-wide worker.
 */
final class StandaloneStateStore {
    static final int MAX_STATE_BYTES = 64 * 1024;
    private static final String STATE_FILE = "laxis-app-state";
    private static final byte[] MAGIC = {'L','A','X','S',0,0,0,1};
    private static final int HASH_BYTES = 32, HEADER_BYTES = MAGIC.length + 4 + HASH_BYTES;

    enum Save { DURABLE, RENAMED_NOT_SYNCED }

    static final class Stale extends IOException {
        Stale() { super("App state changed in another window. This action was not applied."); }
    }

    interface Checks {
        void beforeReplace() throws IOException;
        void afterReplace() throws IOException;
    }
    interface DirectorySync { void sync(Path directory) throws IOException; }

    private static final Checks DEFAULT_CHECKS = new Checks() {
        public void beforeReplace() {}
        public void afterReplace() {}
    };

    private final Path directory, state;
    private final Checks checks;
    private final DirectorySync directorySync;

    StandaloneStateStore(Path privateFilesDirectory) {
        this(privateFilesDirectory, DEFAULT_CHECKS, StandaloneStateStore::channelSyncDirectory);
    }
    StandaloneStateStore(Path privateFilesDirectory, DirectorySync sync) {
        this(privateFilesDirectory, DEFAULT_CHECKS, sync);
    }
    StandaloneStateStore(Path privateFilesDirectory, Checks checks) {
        this(privateFilesDirectory, checks, StandaloneStateStore::channelSyncDirectory);
    }
    private StandaloneStateStore(Path privateFilesDirectory, Checks checks, DirectorySync sync) {
        this.directory = privateFilesDirectory;
        this.state = directory.resolve(STATE_FILE);
        this.checks = checks;
        this.directorySync = sync;
    }

    /** Null means first launch, not an empty or corrupt saved state. */
    byte[] read() throws IOException {
        verifyDirectory();
        try {
            if (!Files.readAttributes(state, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS).isRegularFile())
                throw new IOException("Saved app state is not a regular file. It was preserved.");
        } catch (NoSuchFileException absent) {
            verifyDirectory();
            return null;
        }
        try (InputStream input = Files.newInputStream(state, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS)) {
            byte[] header = new byte[HEADER_BYTES];
            readExactly(input, header);
            ByteBuffer fields = ByteBuffer.wrap(header);
            byte[] magic = new byte[MAGIC.length];
            fields.get(magic);
            if (!Arrays.equals(magic, MAGIC)) throw new IOException("Unrecognized app state format. The file was preserved.");
            int length = fields.getInt();
            if (length <= 0 || length > MAX_STATE_BYTES) throw damaged();
            byte[] digest = new byte[HASH_BYTES];
            fields.get(digest);
            byte[] payload = new byte[length];
            readExactly(input, payload);
            if (input.read() != -1 || !MessageDigest.isEqual(digest, hash(payload))) throw damaged();
            return payload;
        } catch (NoSuchFileException absent) {
            // Do not treat a moved/removed app data directory as a fresh launch.
            verifyDirectory();
            return null;
        } catch (EOFException shortFile) {
            throw damaged();
        }
    }

    /**
     * Atomic compare-and-replace for the single app process. The previous
     * file is untouched before the sibling rename. If the atomic rename
     * succeeds but the directory can't be synced, the returned status says
     * what happened instead of pretending the action was rolled back.
     */
    Save save(byte[] expected, byte[] payload) throws IOException {
        if (payload == null || payload.length == 0 || payload.length > MAX_STATE_BYTES)
            throw new IOException("Invalid app state size.");
        if (!Arrays.equals(expected, read())) throw new Stale();
        if (Arrays.equals(expected, payload)) {
            // A previous process may have observed a rename without its
            // durability barrier. Don't claim durability until syncing it.
            try { syncDirectory(); return Save.DURABLE; }
            catch (IOException | UnsupportedOperationException failure) { return Save.RENAMED_NOT_SYNCED; }
        }
        // Check that the app-private backing directory supports the durability
        // barrier before touching user data, and fail closed on other filesystems.
        syncDirectory();
        Path temp = Files.createTempFile(directory, ".laxis-state-", ".tmp");
        boolean replaced = false;
        try {
            try (FileChannel output = FileChannel.open(temp, StandardOpenOption.WRITE, LinkOption.NOFOLLOW_LINKS)) {
                ByteBuffer header = ByteBuffer.allocate(HEADER_BYTES);
                header.put(MAGIC).putInt(payload.length).put(hash(payload)).flip();
                writeFully(output, header);
                writeFully(output, ByteBuffer.wrap(payload));
                output.force(true);
            }
            checks.beforeReplace();
            if (!Arrays.equals(expected, read())) throw new Stale();
            Files.move(temp, state, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            replaced = true;
        } finally {
            if (!replaced) Files.deleteIfExists(temp);
        }
        try {
            checks.afterReplace();
            syncDirectory();
            return Save.DURABLE;
        } catch (IOException | UnsupportedOperationException failure) {
            return Save.RENAMED_NOT_SYNCED;
        }
    }

    private void verifyDirectory() throws IOException {
        if (!Files.isDirectory(directory, LinkOption.NOFOLLOW_LINKS))
            throw new IOException("The app-private data directory is unavailable.");
    }

    private void syncDirectory() throws IOException { directorySync.sync(directory); }

    private static void channelSyncDirectory(Path directory) throws IOException {
        try (FileChannel folder = FileChannel.open(directory, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS)) {
            folder.force(true);
        }
    }

    private static void readExactly(InputStream input, byte[] bytes) throws IOException {
        int position = 0;
        while (position < bytes.length) {
            int read = input.read(bytes, position, bytes.length - position);
            if (read < 0) throw new EOFException("Incomplete app state");
            position += read;
        }
    }

    private static void writeFully(FileChannel output, ByteBuffer bytes) throws IOException {
        while (bytes.hasRemaining()) output.write(bytes);
    }

    private static IOException damaged() {
        return new IOException("Saved app state is damaged. It was not reset or overwritten.");
    }

    private static byte[] hash(byte[] bytes) throws IOException {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] result = digest.digest(bytes);
            if (result.length != HASH_BYTES) throw new DigestException("Invalid digest length");
            return result;
        } catch (NoSuchAlgorithmException | DigestException unsupported) {
            throw new IOException("Cannot verify saved app state.", unsupported);
        }
    }
}
