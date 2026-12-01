package org.nativelisp.studio;

import android.app.*;
import android.content.*;
import android.content.pm.ServiceInfo;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.MediaRecorder;
import android.media.projection.*;
import android.os.*;
import java.io.File;
import java.util.UUID;

public final class ScreenCaptureService extends Service {
    static final String STOP="org.nativelisp.studio.STOP_SCREEN_CAPTURE";
    static final String START="org.nativelisp.studio.START_SCREEN_CAPTURE";
    static final int REQUEST=7392;
    private static volatile String[] state={"idle","",""};
    private static final String CHANNEL="lisp-screen-recording";
    private final Handler ui=new Handler(Looper.getMainLooper());
    private MediaProjection projection;
    private VirtualDisplay display;
    private MediaRecorder recorder;
    private File output;
    private boolean started,closing;
    static String[] status(){return state.clone();}
    static synchronized boolean requestConsent(){String s=state[0];if(s.equals("consent-requested")||s.equals("starting")||s.equals("recording"))return false;state=new String[]{"consent-requested","",""};return true;}
    static void denied(String reason){state=new String[]{"denied","",reason};}
    static void starting(){state=new String[]{"starting","",""};}
    static void stop(Context context){String s=state[0];if(s.equals("consent-requested")){denied("Consent request canceled");return;}if(s.equals("starting")||s.equals("recording")){context.stopService(new Intent(context,ScreenCaptureService.class));}}
    private boolean allowed(){return getSharedPreferences("device-capability-grants-v1",MODE_PRIVATE).getBoolean("recording",false);}
    @Override public IBinder onBind(Intent intent){return null;}
    @Override public int onStartCommand(Intent intent,int flags,int id){
        if(intent==null){stopSelf();return START_NOT_STICKY;}
        if(STOP.equals(intent.getAction())){finish("stopped");stopSelf();return START_NOT_STICKY;}
        if(!START.equals(intent.getAction())||!allowed()||!state[0].equals("starting")||started||closing){if(!started){denied("Screen recording is not authorized");stopSelf();}return START_NOT_STICKY;}
        try{
            NotificationManager notifications=getSystemService(NotificationManager.class);
            if(!notifications.areNotificationsEnabled())throw new IllegalStateException("Enable notifications before recording");
            notifications.createNotificationChannel(new NotificationChannel(CHANNEL,"Screen recording",NotificationManager.IMPORTANCE_LOW));
            PendingIntent stop=PendingIntent.getService(this,0,new Intent(this,ScreenCaptureService.class).setAction(STOP),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
            Notification notice=new Notification.Builder(this,CHANNEL).setSmallIcon(android.R.drawable.ic_menu_camera).setContentTitle("Native Lisp Studio is recording the screen").setContentText("Tap Stop to end the capture").setOngoing(true).addAction(new Notification.Action.Builder(null,"Stop",stop).build()).build();
            if(Build.VERSION.SDK_INT>=29)startForeground(7392,notice,ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION);else startForeground(7392,notice);
            Intent consent=intent.getParcelableExtra("consent");
            if(consent==null||intent.getIntExtra("result",Activity.RESULT_CANCELED)!=Activity.RESULT_OK)throw new IllegalStateException("Screen capture consent missing");
            projection=getSystemService(MediaProjectionManager.class).getMediaProjection(Activity.RESULT_OK,consent);
            if(projection==null)throw new IllegalStateException("Screen capture denied");
            projection.registerCallback(new MediaProjection.Callback(){@Override public void onStop(){finish("system stopped projection");stopSelf();}},ui);
            File root=new File(getFilesDir(),"workspace").getCanonicalFile(),folder=new File(root,"device-media");
            if(!folder.isDirectory()&&!folder.mkdirs())throw new IllegalStateException("Cannot create recording folder");
            if(!folder.getCanonicalFile().equals(folder.getAbsoluteFile()))throw new IllegalStateException("Unsafe recording folder");
            output=new File(folder,"recording-"+UUID.randomUUID()+".mp4");
            int width=intent.getIntExtra("width",720),height=intent.getIntExtra("height",1280),density=intent.getIntExtra("density",160);
            if(width<2||height<2||width>1920||height>1920||density<1)throw new IllegalArgumentException("Invalid screen dimensions");
            int duration=Math.max(1,Math.min(300,intent.getIntExtra("seconds",60)));
            recorder=Build.VERSION.SDK_INT>=31?new MediaRecorder(this):new MediaRecorder();
            recorder.setVideoSource(MediaRecorder.VideoSource.SURFACE);recorder.setOutputFormat(MediaRecorder.OutputFormat.MPEG_4);recorder.setVideoEncoder(MediaRecorder.VideoEncoder.H264);
            recorder.setVideoSize(width,height);recorder.setVideoFrameRate(24);recorder.setVideoEncodingBitRate(3000000);recorder.setOutputFile(output.getAbsolutePath());
            recorder.setOnErrorListener((r,w,e)->{finish("recording error "+w+":"+e);stopSelf();});
            recorder.prepare();display=projection.createVirtualDisplay("Native Lisp Studio capture",width,height,density,DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,recorder.getSurface(),null,ui);
            if(display==null)throw new IllegalStateException("Virtual display unavailable");recorder.start();started=true;
            state=new String[]{"recording","device-media/"+output.getName(),""};
            ui.postDelayed(()->{finish("duration limit reached");stopSelf();},duration*1000L);
        }catch(Exception e){finish("error: "+e.getClass().getSimpleName()+": "+String.valueOf(e.getMessage()));stopSelf();}
        return START_NOT_STICKY;
    }
    private void finish(String reason){
        if(closing)return;closing=true;ui.removeCallbacksAndMessages(null);boolean valid=false;
        if(recorder!=null){if(started)try{recorder.stop();valid=true;}catch(RuntimeException ignored){}try{recorder.release();}catch(Exception ignored){}recorder=null;}
        if(display!=null){display.release();display=null;}
        if(projection!=null){MediaProjection p=projection;projection=null;try{p.stop();}catch(Exception ignored){}}
        if(valid&&output!=null&&output.isFile()&&output.length()>0)state=new String[]{"complete","device-media/"+output.getName(),reason};
        else{if(output!=null)output.delete();state=new String[]{"stopped","",reason};}
        started=false;stopForeground(STOP_FOREGROUND_REMOVE);
    }
    @Override public void onDestroy(){finish("recording service stopped");super.onDestroy();}
}
