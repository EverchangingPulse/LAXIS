package org.nativelisp.studio;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.IBinder;
import android.os.PowerManager;

public final class ChatBackgroundService extends Service {
    private static final String CHANNEL = "chat-active";
    private static final int NOTIFICATION = 2401;
    private static long sequence;
    private static long active;
    private static Runnable cancellation;
    private static Runnable warning;
    private PowerManager.WakeLock wakeLock;

    static long begin(Context context, Runnable cancel, Runnable onUnavailable) {
        long token = ++sequence;
        active = token;
        cancellation = cancel;
        warning = onUnavailable;
        try {
            if (context.startService(new Intent(context, ChatBackgroundService.class).putExtra("token", token)) == null)
                throw new IllegalStateException("Background service unavailable");
            return token;
        } catch (RuntimeException unavailable) {
            clear(token);
            onUnavailable.run();
            return 0;
        }
    }

    static void end(Context context, long token) {
        if (token == 0 || token != active) return;
        clear(token);
        context.stopService(new Intent(context, ChatBackgroundService.class));
    }

    private static void clear(long token) {
        if (active != token) return;
        active = 0;
        cancellation = null;
        warning = null;
    }

    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        long token = intent == null ? 0 : intent.getLongExtra("token", 0);
        if (token == 0 || token != active) {
            if (active == 0) stopSelf(startId);
            return START_NOT_STICKY;
        }
        try {
            NotificationManager notifications = getSystemService(NotificationManager.class);
            notifications.createNotificationChannel(new NotificationChannel(CHANNEL, "Active ChatGPT task", NotificationManager.IMPORTANCE_LOW));
            Intent open = new Intent(this, StudioActivity.class).addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP);
            PendingIntent pending = PendingIntent.getActivity(this, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
            Notification notification = new Notification.Builder(this, CHANNEL)
                .setSmallIcon(android.R.drawable.stat_notify_sync)
                .setContentTitle("Native Lisp Studio")
                .setContentText("ChatGPT task running. Open Studio to stop it.")
                .setContentIntent(pending).setOngoing(true).setOnlyAlertOnce(true).build();
            startForeground(NOTIFICATION, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
            if (wakeLock == null) {
                wakeLock = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "NativeLisp:ChatTask");
                wakeLock.setReferenceCounted(false);
                wakeLock.acquire(60 * 60 * 1000L);
            }
        } catch (RuntimeException unavailable) {
            Runnable notify = warning;
            clear(token);
            if (notify != null) notify.run();
            stopSelf(startId);
        }
        return START_NOT_STICKY;
    }

    @Override public void onTimeout(int startId, int foregroundServiceType) {
        Runnable cancel = cancellation;
        clear(active);
        stopSelf();
        if (cancel != null) cancel.run();
    }

    @Override public void onDestroy() {
        if (wakeLock != null && wakeLock.isHeld()) wakeLock.release();
        stopForeground(STOP_FOREGROUND_REMOVE);
        super.onDestroy();
    }

    @Override public IBinder onBind(Intent intent) { return null; }
}
