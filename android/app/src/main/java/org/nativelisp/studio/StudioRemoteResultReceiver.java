package org.nativelisp.studio;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

/** Manifest declares this receiver non-exported. Termux receives one explicit PendingIntent. */
public final class StudioRemoteResultReceiver extends BroadcastReceiver {
    @Override public void onReceive(Context context,Intent intent) {
        StudioTermuxTransport.receive(context,intent);
    }
}
