package org.nativelisp.studio;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.hardware.*;
import android.hardware.camera2.*;
import android.hardware.usb.*;
import android.location.*;
import android.media.*;
import android.net.wifi.*;
import android.bluetooth.*;
import android.os.*;
import android.provider.Settings;
import android.util.Base64;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import org.json.*;

final class DevicePlatform {
    private static final String[] GROUPS={"sensors","location","camera","screen","wifi","bluetooth","usb","vibration","notifications","temperature","media","recording","sharing","preview-input"};
    private static final String[] LABELS={"Motion and environmental sensors","Location (GPS/network)","Cameras and torch","IDE window screenshots","Wi-Fi information","Bluetooth paired devices","USB host communications","Vibration","Post notifications","Battery and thermal information","Play local audio/video","Screen recording (system consent each session)","Screen sharing (system cast chooser)","Simulated input in Lisp graphical preview only"};
    private final Activity activity;
    private final SharedPreferences grants;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private volatile boolean foreground;
    private volatile int recordingSeconds=60;
    private final AtomicReference<BluetoothSocket> activeBluetooth=new AtomicReference<>();
    private String torch;
    private MediaPlayer player;
    private AlertDialog videoDialog;
    private final AtomicInteger notificationId=new AtomicInteger(1000);
    DevicePlatform(Activity activity){this.activity=activity;grants=activity.getSharedPreferences("device-capability-grants-v1",Context.MODE_PRIVATE);}
    void resume(){foreground=true;}
    void pause(){foreground=false;BluetoothSocket socket=activeBluetooth.getAndSet(null);if(socket!=null)try{socket.close();}catch(IOException ignored){}stopMedia();String id; synchronized(this){id=torch;torch=null;}if(id!=null)try{service(CameraManager.class).setTorchMode(id,false);}catch(Exception ignored){} Vibrator v=service(Vibrator.class);if(v!=null)try{v.cancel();}catch(Exception ignored){}}
    private <T> T service(Class<T> type){return activity.getSystemService(type);}
    private boolean permission(String name){return activity.checkSelfPermission(name)==PackageManager.PERMISSION_GRANTED;}
    private boolean enabled(String group){return grants.getBoolean(group,false);}
    private boolean has(String feature){return activity.getPackageManager().hasSystemFeature(feature);}
    private boolean systemAllowed(String group){switch(group){
        case "location":return permission(Manifest.permission.ACCESS_COARSE_LOCATION)||permission(Manifest.permission.ACCESS_FINE_LOCATION);
        case "camera":return permission(Manifest.permission.CAMERA);
        case "bluetooth":return Build.VERSION.SDK_INT<31||permission(Manifest.permission.BLUETOOTH_CONNECT);
        case "recording":case "notifications":return (Build.VERSION.SDK_INT<33||permission(Manifest.permission.POST_NOTIFICATIONS))&&service(NotificationManager.class).areNotificationsEnabled();
        default:return true;
    }}
    private String status(String group,boolean supported){if(!supported)return "unavailable";if(!enabled(group))return "disabled";if(!systemAllowed(group))return "permission-required";return foreground?"available":"foreground-required";}
    private void require(String group,boolean supported)throws IOException{String state=status(group,supported);if(!state.equals("available"))throw new IOException(group+": "+state+"; use IDE Settings > Device permissions");}
    private boolean cameraAvailable(){return has(PackageManager.FEATURE_CAMERA_ANY);}
    private boolean usbAvailable(){return has(PackageManager.FEATURE_USB_HOST)&&service(UsbManager.class)!=null;}
    private boolean hasSensor(int type){SensorManager m=service(SensorManager.class);return m!=null&&m.getDefaultSensor(type)!=null;}
    private static List<Object> row(Object... args){return Arrays.asList(args);}
    private List<Object> capabilities(){return row(
        row("date-time","available","Local ISO date/time and time zone"),
        row("accelerometer",status("sensors",hasSensor(Sensor.TYPE_ACCELEROMETER)),"m/s^2 x y z"),
        row("gyroscope",status("sensors",hasSensor(Sensor.TYPE_GYROSCOPE)),"rad/s x y z"),
        row("magnetometer",status("sensors",hasSensor(Sensor.TYPE_MAGNETIC_FIELD)),"microtesla x y z"),
        row("orientation",status("sensors",hasSensor(Sensor.TYPE_ROTATION_VECTOR)),"Azimuth, pitch, roll (degrees)"),
        row("light",status("sensors",hasSensor(Sensor.TYPE_LIGHT)),"lux"),
        row("proximity",status("sensors",hasSensor(Sensor.TYPE_PROXIMITY)),"cm"),
        row("pressure",status("sensors",hasSensor(Sensor.TYPE_PRESSURE)),"hPa"),
        row("ambient-temperature",status("sensors",hasSensor(Sensor.TYPE_AMBIENT_TEMPERATURE)),"degrees Celsius"),
        row("humidity",status("sensors",hasSensor(Sensor.TYPE_RELATIVE_HUMIDITY)),"percent"),
        row("location",status("location",service(LocationManager.class)!=null),"Last known location; timestamp and accuracy included"),
        row("location-current",status("location",service(LocationManager.class)!=null),"Request a fresh location fix; maximum 12 seconds"),
        row("camera-list",status("camera",cameraAvailable()),"Camera IDs and facing"),
        row("camera-photo",status("camera",cameraAvailable()),"JPEG snapshot by camera ID"),
        row("torch",status("camera",has(PackageManager.FEATURE_CAMERA_FLASH)),"On/off; auto off when Studio leaves foreground"),
        row("screenshot",status("screen",true),"Studio window only; PNG base64"),
        row("wifi-settings",status("wifi",has(PackageManager.FEATURE_WIFI)),"Open Android Wi-Fi settings"),
        row("wifi-status",status("wifi",has(PackageManager.FEATURE_WIFI)),"Radio enabled and current link state"),
        row("wifi-scan-cache",status("wifi",has(PackageManager.FEATURE_WIFI)) .equals("available")&&!permission(Manifest.permission.ACCESS_FINE_LOCATION)?"permission-required":status("wifi",has(PackageManager.FEATURE_WIFI)),"Cached scan; precise location and location services required"),
        row("bluetooth-settings",status("bluetooth",has(PackageManager.FEATURE_BLUETOOTH)),"Open Android Bluetooth settings"),
        row("bluetooth-paired",status("bluetooth",has(PackageManager.FEATURE_BLUETOOTH)),"Paired devices only"),
        row("usb-devices",status("usb",usbAvailable()),"Attached interfaces/endpoints and Android grant state"),
        row("usb-request-permission",status("usb",usbAvailable()),"System consent per device"),
        row("usb-bulk",status("usb",usbAvailable()),"Bounded USB bulk endpoint transfer; per-device permission"),
        row("usb-control",status("usb",usbAvailable()),"Bounded USB control transfer; per-device permission"),
        row("usb-interrupt",status("usb",usbAvailable()),"Bounded USB interrupt transfer; per-device permission"),
        row("vibrate",status("vibration",service(Vibrator.class)!=null&&service(Vibrator.class).hasVibrator()),"1–5000 milliseconds"),
        row("notify",status("notifications",true),"Post notification to Studio channel"),
        row("battery",status("temperature",true),"Battery temperature, level, charging state"),
        row("thermal-status",status("temperature",Build.VERSION.SDK_INT>=29),"Android thermal severity, not CPU temperature"),
        row("play-audio",status("media",true),"Play workspace audio file"),
        row("play-video",status("media",true),"Play workspace video in visible player"),
        row("stop-media",status("media",true),"Stop local playback"),
        row("screen-record-start",status("recording",service(android.media.projection.MediaProjectionManager.class)!=null),"System consent each session; 1–300 seconds, video only"),
        row("screen-record-status",status("recording",true),"Current recording state and workspace-relative MP4 path"),
        row("screen-record-stop",status("recording",true),"Stop active recording"),
        row("screen-share",status("sharing",true),"Open Android cast settings; user selects a receiver"),
        row("preview-input",status("preview-input",true),"Synthetic pointer/key events in the Lisp graphics preview only"),
        row("system-input","not-implemented","Ordinary app cannot inject arbitrary global input"),
        row("bluetooth-exchange",status("bluetooth",has(PackageManager.FEATURE_BLUETOOTH)),"Bounded RFCOMM exchange with a paired device and service UUID"));}
    private String[] runtimePermissions(String group){switch(group){
        case "location":return new String[]{Manifest.permission.ACCESS_COARSE_LOCATION,Manifest.permission.ACCESS_FINE_LOCATION};
        case "camera":return new String[]{Manifest.permission.CAMERA};
        case "wifi":return new String[]{Manifest.permission.ACCESS_COARSE_LOCATION,Manifest.permission.ACCESS_FINE_LOCATION};
        case "bluetooth":return Build.VERSION.SDK_INT>=31?new String[]{Manifest.permission.BLUETOOTH_CONNECT}:new String[0];
        case "recording":case "notifications":return Build.VERSION.SDK_INT>=33?new String[]{Manifest.permission.POST_NOTIFICATIONS}:new String[0];
        default:return new String[0];
    }}
    void settings(){
        boolean[] selected=new boolean[GROUPS.length];for(int i=0;i<selected.length;i++)selected[i]=enabled(GROUPS[i]);
        new AlertDialog.Builder(activity).setTitle("Device permissions for Lisp\nEnable only trusted scripts; recording requires separate consent.")
            .setMultiChoiceItems(LABELS,selected,(d,i,on)->selected[i]=on)
            .setPositiveButton("Apply",(d,w)->{SharedPreferences.Editor edit=grants.edit();Set<String> ask=new LinkedHashSet<>();for(int i=0;i<selected.length;i++){edit.putBoolean(GROUPS[i],selected[i]);if(selected[i])for(String p:runtimePermissions(GROUPS[i]))if(!permission(p))ask.add(p);}edit.apply();if(!selected[2]){String id; synchronized(this){id=torch;torch=null;}if(id!=null)try{service(CameraManager.class).setTorchMode(id,false);}catch(Exception ignored){}}if(!selected[10])stopMedia();if(!selected[11])ScreenCaptureService.stop(activity);if(!ask.isEmpty())activity.requestPermissions(ask.toArray(new String[0]),7391);})
            .setNeutralButton("Android settings",(d,w)->activity.startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,android.net.Uri.parse("package:"+activity.getPackageName()))))
            .setNegativeButton("Cancel",null).show();
    }
    byte[] request(byte[] bytes){try{JSONArray a=new JSONArray(new String(bytes,StandardCharsets.UTF_8));Object value=execute(a);return form(row(true,value)).getBytes(StandardCharsets.UTF_8);}catch(Exception ex){String message=ex.getMessage();return form(row(false,message==null?ex.getClass().getSimpleName():message)).getBytes(StandardCharsets.UTF_8);}}
    private static String form(Object value){if(value instanceof String){String s=(String)value;StringBuilder b=new StringBuilder("\"");for(int i=0;i<s.length();i++){char c=s.charAt(i);switch(c){case '\\':b.append("\\\\");break;case '"':b.append("\\\"");break;case '\n':b.append("\\n");break;case '\r':b.append("\\r");break;case '\t':b.append("\\t");break;default:if(c>=32)b.append(c);}}return b.append('"').toString();}if(value instanceof Boolean||value instanceof Integer||value instanceof Long)return value.toString();if(value instanceof Number){double d=((Number)value).doubleValue();return Double.isFinite(d)?Double.toString(d):"nil";}if(value instanceof List){StringBuilder b=new StringBuilder("(");for(Object item:(List<?>)value)b.append(form(item)).append(' ');return b.append(')').toString();}throw new IllegalArgumentException("Unsupported device value");}
    private static void arity(JSONArray a,int n)throws IOException{if(a.length()!=n+1)throw new IOException("Incorrect device argument count");}
    private static int bounded(JSONArray a,int i,int min,int max)throws Exception{Object o=a.get(i);if(!(o instanceof Number))throw new IOException("Expected integer");long n=((Number)o).longValue();if(n<min||n>max||((Number)o).doubleValue()!=n)throw new IOException("Argument outside allowed range");return (int)n;}
    // Only the three fixed, read-only catalogue resources are accessible.
    private String wikiAsset(String name)throws IOException {
        final String path;
        switch(name) {
            case "wiki-entries": path="wiki/wiki-entries.lxd"; break;
            case "wiki-terms": path="wiki/wiki-terms.lxd"; break;
            case "wiki-learning": path="wiki/wiki-learning.lxd"; break;
            default: throw new IOException("Unknown Studio Wiki asset");
        }
        try(InputStream input=activity.getAssets().open(path);
                ByteArrayOutputStream output=new ByteArrayOutputStream()) {
            byte[] buffer=new byte[4096];
            for(int n;(n=input.read(buffer))!=-1;) {
                if(output.size()>1024*1024-n)throw new IOException("Studio Wiki asset exceeds 1 MiB");
                output.write(buffer,0,n);
            }
            return new String(output.toByteArray(),StandardCharsets.UTF_8);
        }
    }

    private Object execute(JSONArray a)throws Exception{
        String op=a.getString(0);switch(op){
            case "memory-info": {
                arity(a,0);
                Runtime runtime=Runtime.getRuntime();
                ActivityManager manager=(ActivityManager)activity.getSystemService(Context.ACTIVITY_SERVICE);
                ActivityManager.MemoryInfo system=new ActivityManager.MemoryInfo();manager.getMemoryInfo(system);
                Debug.MemoryInfo process=new Debug.MemoryInfo();Debug.getMemoryInfo(process);
                return row(runtime.totalMemory()-runtime.freeMemory(),runtime.maxMemory(),Debug.getNativeHeapAllocatedSize(),(long)process.getTotalPss()*1024,system.availMem,system.lowMemory);
            }
            case "studio-wiki-data":arity(a,1);return wikiAsset(a.getString(1));
            case "capabilities":arity(a,0);return capabilities();
            case "date-time":arity(a,0);return row(java.time.ZonedDateTime.now().toString(),java.time.ZoneId.systemDefault().getId());
            case "accelerometer":arity(a,0);return sensor(Sensor.TYPE_ACCELEROMETER,false);
            case "gyroscope":arity(a,0);return sensor(Sensor.TYPE_GYROSCOPE,false);
            case "magnetometer":arity(a,0);return sensor(Sensor.TYPE_MAGNETIC_FIELD,false);
            case "orientation":arity(a,0);return sensor(Sensor.TYPE_ROTATION_VECTOR,true);
            case "light":arity(a,0);return sensor(Sensor.TYPE_LIGHT,false);
            case "proximity":arity(a,0);return sensor(Sensor.TYPE_PROXIMITY,false);
            case "pressure":arity(a,0);return sensor(Sensor.TYPE_PRESSURE,false);
            case "ambient-temperature":arity(a,0);return sensor(Sensor.TYPE_AMBIENT_TEMPERATURE,false);
            case "humidity":arity(a,0);return sensor(Sensor.TYPE_RELATIVE_HUMIDITY,false);
            case "location":arity(a,0);return location(false);
            case "location-current":arity(a,0);return location(true);
            case "camera-list":arity(a,0);return cameras();
            case "camera-photo":arity(a,1);return photo(a.getString(1));
            case "torch":arity(a,1);if(!(a.get(1) instanceof Boolean))throw new IOException("Expected boolean");return torch(a.getBoolean(1));
            case "screenshot":arity(a,0);return screenshot();
            case "wifi-settings":arity(a,0);require("wifi",has(PackageManager.FEATURE_WIFI));return openSettings(Settings.ACTION_WIFI_SETTINGS);
            case "wifi-status":arity(a,0);return wifi(false);
            case "wifi-scan-cache":arity(a,0);return wifi(true);
            case "bluetooth-settings":arity(a,0);require("bluetooth",has(PackageManager.FEATURE_BLUETOOTH));return openSettings(Settings.ACTION_BLUETOOTH_SETTINGS);
            case "bluetooth-paired":arity(a,0);return bluetooth();
            case "bluetooth-exchange":arity(a,5);return bluetoothExchange(a);
            case "usb-devices":arity(a,0);return usbDevices();
            case "usb-request-permission":arity(a,1);return usbPermission(a.getString(1));
            case "usb-bulk":arity(a,5);return usbTransfer(a,false);
            case "usb-interrupt":arity(a,5);return usbTransfer(a,true);
            case "usb-control":arity(a,6);return usbControl(a);
            case "vibrate":arity(a,1);require("vibration",service(Vibrator.class)!=null&&service(Vibrator.class).hasVibrator());service(Vibrator.class).vibrate(VibrationEffect.createOneShot(bounded(a,1,1,5000),VibrationEffect.DEFAULT_AMPLITUDE));return true;
            case "notify":arity(a,2);return notifyUser(a.getString(1),a.getString(2));
            case "battery":arity(a,0);return battery();
            case "thermal-status":arity(a,0);require("temperature",Build.VERSION.SDK_INT>=29);return service(PowerManager.class).getCurrentThermalStatus();
            case "play-audio":arity(a,1);return play(a.getString(1),false);
            case "play-video":arity(a,1);return play(a.getString(1),true);
            case "stop-media":arity(a,0);require("media",true);return onUi(()->{stopMedia();return true;});
            case "screen-record-start":arity(a,1);return startRecording(bounded(a,1,1,300));
            case "screen-record-status":arity(a,0);require("recording",true);return Arrays.asList(ScreenCaptureService.status());
            case "screen-record-stop":arity(a,0);require("recording",true);return onUi(()->{ScreenCaptureService.stop(activity);return "stop requested";});
            case "screen-share":arity(a,0);require("sharing",true);return openSettings(Settings.ACTION_CAST_SETTINGS);
            case "preview-input":require("preview-input",true);return true;
            default:throw new IOException("Unknown or unimplemented device operation: "+op);
        }
    }
    private Object sensor(int type,boolean orientation)throws Exception{
        require("sensors",hasSensor(type));SensorManager m=service(SensorManager.class);Sensor s=m.getDefaultSensor(type);
        CountDownLatch ready=new CountDownLatch(1);AtomicReference<float[]> sample=new AtomicReference<>();AtomicLong timestamp=new AtomicLong();
        SensorEventListener listener=new SensorEventListener(){public void onAccuracyChanged(Sensor sensor,int accuracy){}public void onSensorChanged(SensorEvent event){if(sample.compareAndSet(null,event.values.clone())){timestamp.set(event.timestamp);ready.countDown();}}};
        if(!m.registerListener(listener,s,SensorManager.SENSOR_DELAY_NORMAL,ui))throw new IOException("Sensor registration failed");
        try{if(!ready.await(3,TimeUnit.SECONDS))throw new IOException("Sensor sample timed out");require("sensors",true);float[] values=sample.get();if(orientation){float[] rotation=new float[9],angles=new float[3];SensorManager.getRotationMatrixFromVector(rotation,values);SensorManager.getOrientation(rotation,angles);return row(Math.toDegrees(angles[0]),Math.toDegrees(angles[1]),Math.toDegrees(angles[2]),timestamp.get());}List<Object> result=new ArrayList<>();for(float value:values)result.add((double)value);result.add(timestamp.get());return result;}finally{m.unregisterListener(listener);}
    }
    private Object location(boolean current)throws Exception{require("location",service(LocationManager.class)!=null);LocationManager m=service(LocationManager.class);Location best=null;if(current){String provider=permission(Manifest.permission.ACCESS_FINE_LOCATION)&&m.isProviderEnabled(LocationManager.GPS_PROVIDER)?LocationManager.GPS_PROVIDER:LocationManager.NETWORK_PROVIDER;if(!m.isProviderEnabled(provider))throw new IOException("Location provider disabled");CountDownLatch ready=new CountDownLatch(1);AtomicReference<Location> result=new AtomicReference<>();LocationListener listener=new LocationListener(){public void onLocationChanged(Location value){result.set(value);ready.countDown();}public void onStatusChanged(String p,int s,Bundle b){}public void onProviderEnabled(String p){}public void onProviderDisabled(String p){ready.countDown();}};m.requestSingleUpdate(provider,listener,ui.getLooper());try{if(!ready.await(12,TimeUnit.SECONDS)||result.get()==null)throw new IOException("Location fix timed out");require("location",true);best=result.get();}finally{m.removeUpdates(listener);}}else for(String provider:m.getProviders(true)){try{Location v=m.getLastKnownLocation(provider);if(v!=null&&(best==null||v.getElapsedRealtimeNanos()>best.getElapsedRealtimeNanos()))best=v;}catch(SecurityException ignored){}}if(best==null)throw new IOException("No cached location; enable location and obtain a fix first");return row(best.getLatitude(),best.getLongitude(),(double)best.getAccuracy(),best.getTime(),best.getProvider());}
    private Object cameras()throws Exception{require("camera",cameraAvailable());CameraManager m=service(CameraManager.class);List<Object> result=new ArrayList<>();for(String id:m.getCameraIdList()){CameraCharacteristics c=m.getCameraCharacteristics(id);Integer facing=c.get(CameraCharacteristics.LENS_FACING);result.add(row(id,facing==null?"unknown":facing==CameraCharacteristics.LENS_FACING_FRONT?"front":facing==CameraCharacteristics.LENS_FACING_BACK?"back":"external",Boolean.TRUE.equals(c.get(CameraCharacteristics.FLASH_INFO_AVAILABLE))));}return result;}
    private synchronized Object torch(boolean on)throws Exception{require("camera",has(PackageManager.FEATURE_CAMERA_FLASH));CameraManager m=service(CameraManager.class);if(!on){if(torch!=null)m.setTorchMode(torch,false);torch=null;return true;}for(String id:m.getCameraIdList())if(Boolean.TRUE.equals(m.getCameraCharacteristics(id).get(CameraCharacteristics.FLASH_INFO_AVAILABLE))){m.setTorchMode(id,true);torch=id;return true;}throw new IOException("No flash camera found");}
    private Object screenshot()throws Exception{require("screen",true);CountDownLatch ready=new CountDownLatch(1);AtomicReference<Bitmap> image=new AtomicReference<>();AtomicInteger result=new AtomicInteger(-1);ui.post(()->{try{View decor=activity.getWindow().getDecorView();int w=decor.getWidth(),h=decor.getHeight();if(!foreground||w<=0||h<=0||((long)w*h)>16000000L){ready.countDown();return;}Bitmap b=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);image.set(b);PixelCopy.request(activity.getWindow(),b,code->{result.set(code);ready.countDown();},ui);}catch(Exception ex){ready.countDown();}});if(!ready.await(5,TimeUnit.SECONDS))throw new IOException("Screenshot timed out");Bitmap b=image.get();if(result.get()!=PixelCopy.SUCCESS||b==null){if(b!=null)b.recycle();throw new IOException("Window capture failed: "+result.get());}try{require("screen",true);ByteArrayOutputStream out=new ByteArrayOutputStream();if(!b.compress(Bitmap.CompressFormat.PNG,100,out)||out.size()>4*1024*1024)throw new IOException("Screenshot exceeds 4 MiB");return row("image/png",Base64.encodeToString(out.toByteArray(),Base64.NO_WRAP));}finally{b.recycle();}}
    private Object photo(String id)throws Exception{
        require("camera",cameraAvailable());CameraManager manager=service(CameraManager.class);if(!Arrays.asList(manager.getCameraIdList()).contains(id))throw new IOException("Unknown camera ID");
        android.hardware.camera2.params.StreamConfigurationMap map=manager.getCameraCharacteristics(id).get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);if(map==null)throw new IOException("No JPEG camera output");android.util.Size size=null;for(android.util.Size candidate:map.getOutputSizes(ImageFormat.JPEG)){long area=(long)candidate.getWidth()*candidate.getHeight();if(area<=1920L*1080&&(size==null||area>(long)size.getWidth()*size.getHeight()))size=candidate;}if(size==null)throw new IOException("No bounded JPEG output size");
        HandlerThread thread=new HandlerThread("lisp-camera-snapshot");thread.start();Handler handler=new Handler(thread.getLooper());ImageReader reader=ImageReader.newInstance(size.getWidth(),size.getHeight(),ImageFormat.JPEG,2);CountDownLatch ready=new CountDownLatch(1);AtomicReference<byte[]> data=new AtomicReference<>();AtomicReference<String> failure=new AtomicReference<>("Capture timed out");AtomicReference<CameraDevice> device=new AtomicReference<>();AtomicReference<CameraCaptureSession> session=new AtomicReference<>();AtomicBoolean closed=new AtomicBoolean();
        reader.setOnImageAvailableListener(r->{try(Image image=r.acquireNextImage()){if(image!=null){java.nio.ByteBuffer buffer=image.getPlanes()[0].getBuffer();if(buffer.remaining()>4*1024*1024){failure.set("JPEG exceeds 4 MiB");}else{byte[] bytes=new byte[buffer.remaining()];buffer.get(bytes);data.set(bytes);}}}catch(Exception ex){failure.set("Camera image failed");}finally{ready.countDown();}},handler);
        try{manager.openCamera(id,new CameraDevice.StateCallback(){public void onOpened(CameraDevice d){if(closed.get()||!foreground){d.close();ready.countDown();return;}device.set(d);try{d.createCaptureSession(Collections.singletonList(reader.getSurface()),new CameraCaptureSession.StateCallback(){public void onConfigured(CameraCaptureSession s){if(closed.get()||!foreground){s.close();ready.countDown();return;}session.set(s);try{CaptureRequest.Builder b=d.createCaptureRequest(CameraDevice.TEMPLATE_STILL_CAPTURE);b.addTarget(reader.getSurface());s.capture(b.build(),new CameraCaptureSession.CaptureCallback(){@Override public void onCaptureFailed(CameraCaptureSession s,CaptureRequest r,CaptureFailure f){failure.set("Camera capture rejected");ready.countDown();}},handler);}catch(Exception ex){failure.set("Camera capture failed");ready.countDown();}}public void onConfigureFailed(CameraCaptureSession s){s.close();failure.set("Camera configuration failed");ready.countDown();}},handler);}catch(Exception ex){failure.set("Camera session failed");ready.countDown();}}public void onDisconnected(CameraDevice d){d.close();failure.set("Camera disconnected");ready.countDown();}public void onError(CameraDevice d,int error){d.close();failure.set("Camera error "+error);ready.countDown();}},handler);if(!ready.await(10,TimeUnit.SECONDS)||data.get()==null)throw new IOException(failure.get());require("camera",true);return row("image/jpeg",Base64.encodeToString(data.get(),Base64.NO_WRAP));}finally{closed.set(true);handler.post(()->{CameraCaptureSession s=session.get();if(s!=null)s.close();CameraDevice d=device.get();if(d!=null)d.close();reader.close();thread.quitSafely();});}
    }
    private Object wifi(boolean scans)throws Exception{require("wifi",has(PackageManager.FEATURE_WIFI));WifiManager m=activity.getApplicationContext().getSystemService(WifiManager.class);if(!scans){WifiInfo info=m.getConnectionInfo();return row(m.isWifiEnabled(),info==null?"unknown":info.getSupplicantState().name(),info==null?-1:info.getRssi(),info==null?-1:info.getLinkSpeed());}if(!permission(Manifest.permission.ACCESS_FINE_LOCATION))throw new IOException("Precise location permission required for Wi-Fi scans");List<Object> result=new ArrayList<>();for(ScanResult s:m.getScanResults()){if(result.size()>=256)break;result.add(row(s.SSID==null?"":s.SSID,s.frequency,s.level,s.timestamp));}return result;}
    private Object bluetooth()throws Exception{require("bluetooth",has(PackageManager.FEATURE_BLUETOOTH));BluetoothManager manager=service(BluetoothManager.class);BluetoothAdapter adapter=manager==null?null:manager.getAdapter();if(adapter==null||!adapter.isEnabled())throw new IOException("Bluetooth disabled");List<Object> result=new ArrayList<>();for(BluetoothDevice d:adapter.getBondedDevices())result.add(row(d.getName()==null?"":d.getName(),d.getAddress(),d.getType()));return result;}
    private UsbDevice usbDevice(String name)throws IOException{require("usb",usbAvailable());UsbDevice d=service(UsbManager.class).getDeviceList().get(name);if(d==null)throw new IOException("USB device detached or unknown");return d;}
    private Object usbDevices()throws Exception{require("usb",usbAvailable());UsbManager m=service(UsbManager.class);List<Object> result=new ArrayList<>();for(UsbDevice d:m.getDeviceList().values()){List<Object> interfaces=new ArrayList<>();for(int i=0;i<d.getInterfaceCount();i++){UsbInterface in=d.getInterface(i);List<Object> endpoints=new ArrayList<>();for(int j=0;j<in.getEndpointCount();j++){UsbEndpoint e=in.getEndpoint(j);endpoints.add(row(e.getAddress(),e.getType(),e.getDirection(),e.getMaxPacketSize()));}interfaces.add(row(i,in.getInterfaceClass(),endpoints));}result.add(row(d.getDeviceName(),d.getVendorId(),d.getProductId(),m.hasPermission(d),interfaces));}return result;}
    private Object usbPermission(String name)throws Exception{UsbDevice d=usbDevice(name);UsbManager m=service(UsbManager.class);if(m.hasPermission(d))return "granted";return onUi(()->{require("usb",true);PendingIntent p=PendingIntent.getBroadcast(activity,d.getDeviceId(),new Intent(activity.getPackageName()+".USB_PERMISSION").setPackage(activity.getPackageName()),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);m.requestPermission(d,p);return "requested; check usb-devices after the Android prompt";});}
    private byte[] transferData(JSONArray a,int i,boolean input)throws Exception{if(input)return new byte[bounded(a,i,1,65536)];String base64=a.getString(i);if(base64.length()>87384)throw new IOException("Write too large");byte[] data=Base64.decode(base64,Base64.DEFAULT);if(data.length>65536)throw new IOException("Write too large");return data;}
    private Object transferResult(int count,byte[] data,boolean input)throws IOException{if(count<0||count>data.length)throw new IOException("USB transfer failed or timed out");return row(count,input?Base64.encodeToString(Arrays.copyOf(data,count),Base64.NO_WRAP):"");}
    private Object usbTransfer(JSONArray a,boolean interrupt)throws Exception{UsbDevice d=usbDevice(a.getString(1));UsbManager m=service(UsbManager.class);if(!m.hasPermission(d))throw new IOException("USB device permission required");int index=bounded(a,2,0,d.getInterfaceCount()-1),address=bounded(a,3,0,255),timeout=bounded(a,5,1,5000);UsbInterface in=d.getInterface(index);UsbEndpoint endpoint=null;for(int j=0;j<in.getEndpointCount();j++){UsbEndpoint e=in.getEndpoint(j);if(e.getAddress()==address&&e.getType()==(interrupt?UsbConstants.USB_ENDPOINT_XFER_INT:UsbConstants.USB_ENDPOINT_XFER_BULK))endpoint=e;}if(endpoint==null)throw new IOException("No matching USB endpoint");boolean input=endpoint.getDirection()==UsbConstants.USB_DIR_IN;byte[] data=transferData(a,4,input);UsbDeviceConnection connection=m.openDevice(d);if(connection==null)throw new IOException("Cannot open USB device");try{if(!connection.claimInterface(in,false))throw new IOException("Cannot claim USB interface");try{require("usb",true);int count;if(interrupt){UsbRequest request=new UsbRequest();try{if(!request.initialize(connection,endpoint))throw new IOException("USB request initialization failed");java.nio.ByteBuffer buffer=java.nio.ByteBuffer.wrap(data);if(!request.queue(buffer))throw new IOException("USB request queue failed");if(connection.requestWait(timeout)!=request)throw new IOException("Unexpected USB response");count=buffer.position();}finally{request.cancel();request.close();}}else count=connection.bulkTransfer(endpoint,data,data.length,timeout);require("usb",true);return transferResult(count,data,input);}finally{connection.releaseInterface(in);}}finally{connection.close();}}
    private Object usbControl(JSONArray a)throws Exception{UsbDevice d=usbDevice(a.getString(1));UsbManager m=service(UsbManager.class);if(!m.hasPermission(d))throw new IOException("USB device permission required");int type=bounded(a,2,0,255),request=bounded(a,3,0,255),value=bounded(a,4,0,65535),index=bounded(a,5,0,65535);boolean input=(type&128)!=0;byte[] data=transferData(a,6,input);UsbDeviceConnection c=m.openDevice(d);if(c==null)throw new IOException("Cannot open USB device");try{require("usb",true);int count=c.controlTransfer(type,request,value,index,data,data.length,5000);require("usb",true);return transferResult(count,data,input);}finally{c.close();}}
    private Object bluetoothExchange(JSONArray a)throws Exception{require("bluetooth",has(PackageManager.FEATURE_BLUETOOTH));BluetoothManager manager=service(BluetoothManager.class);BluetoothAdapter adapter=manager==null?null:manager.getAdapter();if(adapter==null||!adapter.isEnabled())throw new IOException("Bluetooth disabled");BluetoothDevice target=null;for(BluetoothDevice d:adapter.getBondedDevices())if(d.getAddress().equalsIgnoreCase(a.getString(1)))target=d;if(target==null)throw new IOException("Use a device already paired through Android");UUID uuid=UUID.fromString(a.getString(2));byte[] payload=transferData(a,3,false);int maxRead=bounded(a,4,0,65536),timeout=bounded(a,5,1,10000);BluetoothSocket socket=target.createRfcommSocketToServiceRecord(uuid);if(!activeBluetooth.compareAndSet(null,socket)){socket.close();throw new IOException("Bluetooth exchange already running");}ExecutorService worker=Executors.newSingleThreadExecutor();try{Future<Object> future=worker.submit(()->{socket.connect();if(payload.length>0){socket.getOutputStream().write(payload);socket.getOutputStream().flush();}if(maxRead==0)return row(payload.length,"");byte[] reply=new byte[maxRead];int n=socket.getInputStream().read(reply);return row(payload.length,Base64.encodeToString(n<=0?new byte[0]:Arrays.copyOf(reply,n),Base64.NO_WRAP));});Object result;try{result=future.get(timeout,TimeUnit.MILLISECONDS);}catch(TimeoutException e){future.cancel(true);throw new IOException("Bluetooth exchange timed out");}require("bluetooth",true);return result;}finally{activeBluetooth.compareAndSet(socket,null);try{socket.close();}finally{worker.shutdownNow();}}}
    private Object openSettings(String action)throws Exception{return onUi(()->{if(!foreground)throw new IOException("Foreground required");activity.startActivity(new Intent(action));return "Android settings opened; user selects the connection";});}
    private Object startRecording(int seconds)throws Exception{require("recording",service(android.media.projection.MediaProjectionManager.class)!=null);return onUi(()->{require("recording",true);if(!ScreenCaptureService.requestConsent())throw new IOException("A recording or consent request is already active");recordingSeconds=seconds;try{activity.startActivityForResult(service(android.media.projection.MediaProjectionManager.class).createScreenCaptureIntent(),ScreenCaptureService.REQUEST);return "consent-requested";}catch(Exception e){ScreenCaptureService.denied("Cannot launch Android screen capture consent");throw e;}});}
    boolean activityResult(int requestCode,int resultCode,Intent data){if(requestCode!=ScreenCaptureService.REQUEST)return false;if(resultCode!=Activity.RESULT_OK||data==null||!enabled("recording")||!systemAllowed("recording")||!ScreenCaptureService.status()[0].equals("consent-requested")){ScreenCaptureService.denied("User canceled or permission revoked");return true;}try{android.util.DisplayMetrics metrics=new android.util.DisplayMetrics();activity.getWindowManager().getDefaultDisplay().getRealMetrics(metrics);double scale=Math.min(1.0,1920.0/Math.max(metrics.widthPixels,metrics.heightPixels));int width=Math.max(2,((int)(metrics.widthPixels*scale))&~1),height=Math.max(2,((int)(metrics.heightPixels*scale))&~1);ScreenCaptureService.starting();Intent intent=new Intent(activity,ScreenCaptureService.class).setAction(ScreenCaptureService.START).putExtra("consent",data).putExtra("result",resultCode).putExtra("width",width).putExtra("height",height).putExtra("density",metrics.densityDpi).putExtra("seconds",recordingSeconds);activity.startForegroundService(intent);}catch(Exception e){ScreenCaptureService.denied("Could not start recording: "+e.getMessage());}return true;}
    private Object notifyUser(String title,String message)throws Exception{require("notifications",true);if(title.length()>120||message.length()>1024)throw new IOException("Notification text too long");NotificationManager manager=service(NotificationManager.class);manager.createNotificationChannel(new NotificationChannel("lisp-device","Lisp device notifications",NotificationManager.IMPORTANCE_DEFAULT));int id=notificationId.incrementAndGet();manager.notify(id,new Notification.Builder(activity,"lisp-device").setSmallIcon(android.R.drawable.ic_dialog_info).setContentTitle(title).setContentText(message).setStyle(new Notification.BigTextStyle().bigText(message)).build());return id;}
    private Object battery()throws Exception{require("temperature",true);Intent b=activity.registerReceiver(null,new IntentFilter(Intent.ACTION_BATTERY_CHANGED));if(b==null)throw new IOException("Battery data unavailable");int temp=b.getIntExtra(BatteryManager.EXTRA_TEMPERATURE,Integer.MIN_VALUE);return row(temp==Integer.MIN_VALUE?"unknown":temp/10.0,b.getIntExtra(BatteryManager.EXTRA_LEVEL,-1),b.getIntExtra(BatteryManager.EXTRA_SCALE,-1),b.getIntExtra(BatteryManager.EXTRA_STATUS,-1));}
    private File mediaFile(String path)throws IOException{File root=new File(activity.getFilesDir(),"workspace").getCanonicalFile(),file=new File(root,path).getCanonicalFile();if(path.startsWith("/")||!file.getPath().startsWith(root.getPath()+File.separator)||!file.isFile())throw new IOException("Use an existing workspace-relative media path");return file;}
    private Object play(String path,boolean video)throws Exception{require("media",true);File f=mediaFile(path);return onUi(()->{require("media",true);stopMedia();if(video){VideoView view=new VideoView(activity);view.setVideoPath(f.getAbsolutePath());MediaController controls=new MediaController(activity);controls.setAnchorView(view);view.setMediaController(controls);AlertDialog dialog=new AlertDialog.Builder(activity).setTitle(f.getName()).setView(view).setNegativeButton("Close",null).create();dialog.setOnDismissListener(d->{view.stopPlayback();if(videoDialog==dialog)videoDialog=null;});dialog.setOnShowListener(d->view.start());videoDialog=dialog;dialog.show();}else{MediaPlayer p=new MediaPlayer();try{p.setDataSource(f.getAbsolutePath());p.setOnPreparedListener(v->{if(foreground&&enabled("media")&&player==v)v.start();});p.setOnCompletionListener(v->{if(player==v){player=null;v.release();}});p.setOnErrorListener((v,what,extra)->{if(player==v){player=null;v.release();}return true;});player=p;p.prepareAsync();}catch(Exception e){player=null;p.release();throw e;}}return "playback requested";});}
    private void stopMedia(){if(videoDialog!=null){AlertDialog d=videoDialog;videoDialog=null;d.dismiss();}if(player!=null){MediaPlayer p=player;player=null;p.release();}}
    private <T> T onUi(Callable<T> call)throws Exception{if(Looper.myLooper()==Looper.getMainLooper())return call.call();FutureTask<T> task=new FutureTask<>(call);ui.post(task);try{return task.get(5,TimeUnit.SECONDS);}catch(TimeoutException e){task.cancel(false);throw new IOException("Android UI request timed out");}}
}
