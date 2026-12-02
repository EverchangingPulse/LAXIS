package org.nativelisp.studio;

import android.app.Application;
import android.util.Log;

public final class LaxisApplication extends Application {
    private CrashJournal crashes;
    @Override public void onCreate() {
        super.onCreate();
        crashes = new CrashJournal(getNoBackupFilesDir());
        Thread.UncaughtExceptionHandler previous = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            recordException("uncaught", thread, error);
            if (previous != null) previous.uncaughtException(thread, error);
            else { android.os.Process.killProcess(android.os.Process.myPid()); System.exit(10); }
        });
    }
    void recordException(String context, Thread thread, Throwable error) {
        try { crashes.record(context, thread, error); }
        catch (Throwable reportError) { Log.e("LAXIS", "Could not save Java exception report", reportError); }
    }
    CrashJournal crashes() { return crashes; }
}
