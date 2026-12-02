package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class ChatJournalStoreTest {
    private static void check(boolean value){if(!value)throw new AssertionError();}
    public static void main(String[] args)throws Exception {
        Path root=Files.createTempDirectory("assistant-journal-test");
        try{
            ChatJournalStore store=new ChatJournalStore(root.toFile());
            check(store.empty("scope"));
            String record="(1 \"user\" \"é"+ "x".repeat(1100000)+"\")";
            store.append("scope",record);
            Path file=root.resolve("assistant-journals/scope.lisp");
            Files.write(file,"partial write".getBytes(StandardCharsets.UTF_8),StandardOpenOption.APPEND);
            store.append("scope","(1 \"response\" ())");
            ByteArrayOutputStream exported=new ByteArrayOutputStream();
            store.exportArchive("scope",exported);
            check(exported.toString("UTF-8").equals(record+"\n(1 \"response\" ())\n"));
            check(store.empty("other"));
            check(store.readCheckpoint("scope","legacy").equals("legacy"));
            String first=store.saveCheckpoint("scope",record);
            String second=store.saveCheckpoint("scope",record+" updated");
            check(store.readCheckpoint("scope",first).equals(record));
            check(store.readCheckpoint("scope",second).equals(record+" updated"));
            store.pruneCheckpoints("scope",second);
            check(store.readCheckpoint("scope",second).equals(record+" updated"));
            try{store.readCheckpoint("scope",first);throw new AssertionError();}catch(IOException expected){}
            try{store.readCheckpoint("other",second);throw new AssertionError();}catch(IOException expected){}
            store.diagnostic("scope","State: running");
            store.diagnostic("scope","State: completed");
            check(store.diagnostic("scope").equals("State: completed"));
            check(!store.diagnostic("scope").contains("user"));
            try{store.append("../scope","bad");throw new AssertionError();}catch(IOException expected){}
            try{store.append("scope","two\nlines");throw new AssertionError();}catch(IOException expected){}
            System.out.println("Durable archive, incomplete tail recovery and diagnostic isolation checks passed");
        }finally{
            try(java.util.stream.Stream<Path> files=Files.walk(root)){
                for(Path path:(Iterable<Path>)files.sorted(Comparator.reverseOrder())::iterator)Files.deleteIfExists(path);
            }
        }
    }
}
