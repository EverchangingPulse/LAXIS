package org.nativelisp.app;

import java.io.EOFException;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.util.Enumeration;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/** The executable profile is selected only by the installed APK entry table. */
final class StandaloneProgramAssets {
    private static final String SOURCE = "assets/app.lxs", COMPILED = "assets/app.lxc";
    static final int MAX_SOURCE_BYTES = 256 * 1024;
    static final int MAX_COMPILED_BYTES = 4 * 1024 * 1024;

    interface Renderer {
        byte[] source(byte[] code, byte[] event, byte[] argument, byte[] state);
        byte[] compiled(byte[] code, byte[] image, byte[] event, byte[] argument, byte[] state);
    }

    private final byte[] source, image;

    private StandaloneProgramAssets(byte[] source, byte[] image) {
        this.source = source;
        this.image = image;
    }

    static StandaloneProgramAssets load(File installedApk) throws IOException {
        // AssetManager.open() can report an unreadable asset as a file-not-
        // found. Inspect the base APK directory instead, then read the exact
        // checked entries. A damaged/ambiguous compiled entry cannot become
        // an interpreted build by accident.
        try (ZipFile archive = new ZipFile(installedApk)) {
            ZipEntry code = null, executable = null;
            boolean invalidCompiledPath = false;
            Enumeration<? extends ZipEntry> order = archive.entries();
            while (order.hasMoreElements()) {
                ZipEntry entry = order.nextElement();
                String name = entry.getName();
                if (SOURCE.equals(name)) {
                    if (code != null) throw new IOException("The app has duplicate LAXIS source assets.");
                    code = entry;
                } else if (COMPILED.equals(name)) {
                    if (executable != null) invalidCompiledPath = true;
                    executable = entry;
                } else if (name.startsWith(COMPILED + "/")) {
                    invalidCompiledPath = true;
                }
            }
            if (invalidCompiledPath) throw invalidCompiled(null);
            if (code == null) throw new IOException("This app has no LAXIS source asset.");
            byte[] runnable = null;
            if (executable != null) {
                try { runnable = read(archive, executable, MAX_COMPILED_BYTES); }
                catch (IOException error) { throw invalidCompiled(error); }
            }
            byte[] source;
            try { source = read(archive, code, MAX_SOURCE_BYTES); }
            catch (IOException error) { throw new IOException("This app’s LAXIS source asset is unreadable or oversized.",error); }
            return new StandaloneProgramAssets(source,runnable);
        }
    }

    byte[] render(Renderer runtime, byte[] event, byte[] argument, byte[] state) {
        if (image != null) return runtime.compiled(source,image,event,argument,state);
        return runtime.source(source,event,argument,state);
    }

    private static IOException invalidCompiled(IOException cause) {
        return new IOException("The compiled LAXIS image is invalid or unreadable. This app will not run from source instead.",cause);
    }

    private static byte[] read(ZipFile archive, ZipEntry entry, int limit) throws IOException {
        long size = entry.getSize();
        if (entry.isDirectory() || size <= 0 || size > limit || entry.getCrc() < 0)
            throw new IOException("Invalid asset entry size or checksum.");
        byte[] bytes = new byte[(int)size];
        CRC32 crc = new CRC32();
        try (InputStream input = archive.getInputStream(entry)) {
            if (input == null) throw new IOException("The declared asset is missing.");
            int offset = 0;
            while (offset < bytes.length) {
                int count = input.read(bytes,offset,bytes.length-offset);
                if (count < 0) throw new EOFException("The declared asset ended before its recorded size.");
                if (count == 0) throw new IOException("The declared asset could not be read.");
                crc.update(bytes,offset,count);
                offset += count;
            }
            if (input.read() != -1 || crc.getValue() != entry.getCrc())
                throw new IOException("The declared asset failed its length or CRC check.");
        }
        return bytes;
    }
}
