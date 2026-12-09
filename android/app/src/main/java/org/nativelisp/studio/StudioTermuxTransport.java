package org.nativelisp.studio;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.PermissionInfo;
import android.content.pm.ServiceInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import java.io.IOException;
import java.util.HashMap;
import java.util.Map;
import java.util.UUID;

/** Documented Termux RUN_COMMAND transport. Studio never reads Termux key files. */
final class StudioTermuxTransport {
    static final String RUN_COMMAND_PERMISSION = "com.termux.permission.RUN_COMMAND";
    private static final String TERMUX = "com.termux";
    private static final ComponentName SERVICE = new ComponentName(TERMUX,"com.termux.app.RunCommandService");
    private static final String EXECUTE = "com.termux.RUN_COMMAND";
    private static final String RESULT = "org.nativelisp.studio.REMOTE_TERMUX_RESULT";
    private static final String CALLBACK_SCHEME = "laxis-remote-result";
    private static final long RESPONSE_TIMEOUT_MS = 40_000L;
    private static final int MAX_REQUESTS = 8;
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static final Map<String,Pending> PENDING = new HashMap<>();

    interface Callback {
        void finished(StudioRemoteSession.Result result,IOException error);
    }

    interface Wait {
        /** Stops waiting for an acknowledgement without interrupting the remote job. */
        void forget();
    }

    static boolean hasPermission(Context context) {
        return context.checkSelfPermission(RUN_COMMAND_PERMISSION)==PackageManager.PERMISSION_GRANTED;
    }

    static void validateInstallation(Context context) throws IOException {
        final PackageManager manager=context.getPackageManager();
        try {
            ServiceInfo service=manager.getServiceInfo(SERVICE,0);
            PermissionInfo permission=manager.getPermissionInfo(RUN_COMMAND_PERMISSION,0);
            if(!service.enabled||!service.exported||!RUN_COMMAND_PERMISSION.equals(service.permission)||
                    !TERMUX.equals(service.packageName)||!TERMUX.equals(permission.packageName))
                throw new IOException("The installed Termux does not expose the expected protected command service");
        } catch(PackageManager.NameNotFoundException missing) {
            throw new IOException("A compatible Termux installation with OpenSSH is required",missing);
        }
    }

    static Wait run(Activity activity,StudioRemoteSession.Request request,Callback callback) throws IOException {
        requireForegroundCaller(activity);
        if(request==null||request.operation==StudioRemoteSession.Operation.ATTACH||callback==null)
            throw new IOException("A noninteractive remote action and its result callback are required");
        if(PENDING.size()>=MAX_REQUESTS)throw new IOException("Wait for the other remote requests to finish");
        String nonce=UUID.randomUUID().toString();
        Intent result=new Intent(activity,StudioRemoteResultReceiver.class)
                .setAction(RESULT)
                .setData(new Uri.Builder().scheme(CALLBACK_SCHEME).authority(activity.getPackageName())
                        .appendPath(nonce).build());
        int flags=PendingIntent.FLAG_ONE_SHOT;
        if(Build.VERSION.SDK_INT>=Build.VERSION_CODES.S)flags|=PendingIntent.FLAG_MUTABLE;
        PendingIntent relay=PendingIntent.getBroadcast(activity.getApplicationContext(),0,result,flags);
        Pending pending=new Pending(relay,request,callback,()->complete(nonce,null,
                new IOException("Termux did not confirm the remote action. Check Status before another Start.")));
        PENDING.put(nonce,pending);
        MAIN.postDelayed(pending.timeout,RESPONSE_TIMEOUT_MS);
        try {
            launch(activity,request,relay);
        } catch(IOException failure) {
            remove(nonce);
            throw failure;
        }
        return () -> {
            if(Looper.myLooper()==Looper.getMainLooper())remove(nonce);
            else MAIN.post(()->remove(nonce));
        };
    }

    static void openTerminal(Activity activity,StudioRemoteSession.Request request) throws IOException {
        requireForegroundCaller(activity);
        if(request==null||request.operation!=StudioRemoteSession.Operation.ATTACH)
            throw new IOException("An approved attach action is required");
        launch(activity,request,null);
    }

    private static void requireForegroundCaller(Activity activity) throws IOException {
        if(Looper.myLooper()!=Looper.getMainLooper()||activity==null||activity.isFinishing()||activity.isDestroyed())
            throw new IOException("Open Studio and initiate the remote action from its foreground UI");
        validateInstallation(activity);
        if(!hasPermission(activity))
            throw new IOException("Allow Termux command access for Studio before connecting");
    }

    private static void launch(Activity activity,StudioRemoteSession.Request request,PendingIntent relay) throws IOException {
        Intent call=new Intent(EXECUTE).setComponent(SERVICE);
        call.putExtra("com.termux.RUN_COMMAND_PATH",StudioRemoteSession.SSH_EXECUTABLE);
        call.putExtra("com.termux.RUN_COMMAND_ARGUMENTS",request.sshArgs.toArray(new String[0]));
        call.putExtra("com.termux.RUN_COMMAND_WORKDIR",StudioRemoteSession.TERMUX_HOME);
        call.putExtra("com.termux.RUN_COMMAND_BACKGROUND",relay!=null);
        call.putExtra("com.termux.RUN_COMMAND_COMMAND_LABEL","LAXIS Studio remote compute");
        if(relay!=null)call.putExtra("com.termux.RUN_COMMAND_PENDING_INTENT",relay);
        else call.putExtra("com.termux.RUN_COMMAND_SESSION_ACTION","0");
        try {
            if(!SERVICE.equals(activity.startService(call)))
                throw new IOException("Termux did not accept the requested SSH launch");
        } catch(SecurityException|IllegalStateException failure) {
            throw new IOException("Android could not start Termux. Keep Studio open, check Termux command permission and allow-external-apps.",failure);
        }
    }

    private static void complete(String nonce,StudioRemoteSession.Result result,IOException error) {
        Pending pending=remove(nonce);
        if(pending!=null)pending.callback.finished(result,error);
    }

    private static Pending remove(String nonce) {
        Pending pending=PENDING.remove(nonce);
        if(pending!=null) {
            MAIN.removeCallbacks(pending.timeout);
            pending.relay.cancel();
        }
        return pending;
    }

    static void receive(Context context,Intent delivery) {
        if(delivery==null||!RESULT.equals(delivery.getAction()))return;
        Uri uri=delivery.getData();
        if(uri==null||!CALLBACK_SCHEME.equals(uri.getScheme())||!context.getPackageName().equals(uri.getAuthority())||
                uri.getPathSegments().size()!=1)return;
        String nonce=uri.getLastPathSegment();
        Pending pending=PENDING.get(nonce);
        if(pending==null)return; // Timed out, forgotten, or Studio restarted. No automatic replay.
        StudioRemoteSession.Result result=null;
        IOException failure=null;
        try {
            Bundle bundle=delivery.getBundleExtra("result");
            if(bundle==null||!bundle.containsKey("err"))
                throw new IOException("Termux returned no usable SSH result; check Status before retrying");
            final int error=bundle.getInt("err",Integer.MIN_VALUE);
            if(error==Integer.MIN_VALUE)
                throw new IOException("Termux returned an invalid command result");
            final int status=bundle.getInt("exitCode",Integer.MIN_VALUE);
            if(error==Activity.RESULT_OK&&status==Integer.MIN_VALUE)
                throw new IOException("Termux did not report an SSH exit status; check Status before retrying");
            String stdout=bundle.getString("stdout","");
            String stderr=bundle.getString("stderr","");
            boolean truncated=originalLength(bundle,"stdout_original_length")>stdout.length();
            result=StudioRemoteSession.parse(pending.request,status,error==Activity.RESULT_OK?0:
                    (error==0?Integer.MIN_VALUE:error),bundle.getString("errmsg",""),stdout,stderr,truncated);
        } catch(IOException e) {
            failure=e;
        } catch(RuntimeException malformed) {
            failure=new IOException("Termux sent a malformed SSH result; check Status before retrying");
        }
        complete(nonce,result,failure);
    }

    @SuppressWarnings("deprecation") // Recipe versions have used either a string or integer length.
    private static int originalLength(Bundle bundle,String key) {
        Object raw=bundle.get(key);
        if(raw instanceof Number)return ((Number)raw).intValue();
        if(raw instanceof String) {
            try { return Integer.parseInt((String)raw); }
            catch(NumberFormatException ignored) { return 0; }
        }
        return 0;
    }

    private static final class Pending {
        final PendingIntent relay;
        final StudioRemoteSession.Request request;
        final Callback callback;
        final Runnable timeout;
        Pending(PendingIntent relay,StudioRemoteSession.Request request,Callback callback,Runnable timeout) {
            this.relay=relay; this.request=request; this.callback=callback; this.timeout=timeout;
        }
    }

    private StudioTermuxTransport() {}
}
