package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.os.Looper;
import android.text.InputFilter;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Explicit foreground controls and private reconnect state for Termux remote jobs. */
final class StudioRemoteJobsDialog {
    private static final String PREFERENCES = "studio_remote_compute";
    private static final String SAVED_JOB = "job_id";
    private static final String CONNECTION = "connection.";
    private static final String JOB_CONNECTION = "job.";
    private static final int TERMUX_PERMISSION_REQUEST = 0x4c58;
    private static final int PLAIN_INPUT = InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;

    private final Activity activity;
    private final SharedPreferences preferences;
    private final List<Button> actions = new ArrayList<>();
    private AlertDialog dialog;
    private LinearLayout body;
    private TextView notice;
    private EditText host,port,user,key,agent,workspace,command,resume;
    private StudioTermuxTransport.Wait waiting;
    private boolean closed,busy;

    static void show(Activity activity) {
        if(activity==null||activity.isDestroyed()||activity.isFinishing()||Looper.myLooper()!=Looper.getMainLooper())
            return;
        new StudioRemoteJobsDialog(activity).open();
    }

    private StudioRemoteJobsDialog(Activity activity) {
        this.activity=activity;
        preferences=activity.getSharedPreferences(PREFERENCES,Context.MODE_PRIVATE);
    }

    private void open() {
        body=new LinearLayout(activity);
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(20),dp(8),dp(20),dp(16));
        body.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO_EXCLUDE_DESCENDANTS);
        body.setFocusableInTouchMode(true);
        ScrollView scroll=new ScrollView(activity);
        scroll.setFillViewport(true);
        scroll.addView(body);
        dialog=new AlertDialog.Builder(activity).setTitle("Remote compute").setView(scroll)
                .setNegativeButton("Close",null).create();
        dialog.setOnDismissListener(ignored->{
            closed=true;
            if(waiting!=null)waiting.forget();
            waiting=null;
        });
        render();
        dialog.show();
        if(dialog.getWindow()!=null)dialog.getWindow().setSoftInputMode(
                WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|
                WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
        body.requestFocus();
    }

    private void render() {
        body.removeAllViews();
        actions.clear();
        paragraph("Run a command over SSH in Termux. Studio does not upload local files or read your private key.");
        try {
            SavedJob job=readJob();
            if(job==null)connectionForm();
            else jobControls(job);
        } catch(IllegalArgumentException|ClassCastException badSettings) {
            paragraph("The saved remote settings could not be read. No remote action is available until the invalid local settings are cleared.");
            action("Clear invalid local settings…",this::confirmInvalidReset);
        }
        notice=paragraph("");
        notice.setTextIsSelectable(true);
        notice.setTypeface(Typeface.MONOSPACE);
        notice.setVisibility(View.GONE);
        updateActions();
    }

    private void connectionForm() {
        String storedHost=preferences.getString(CONNECTION+"host","");
        String storedPort=preferences.getString(CONNECTION+"port","22");
        String storedUser=preferences.getString(CONNECTION+"user","");
        String storedKey=preferences.getString(CONNECTION+"key","");
        String storedAgent=preferences.getString(CONNECTION+"agent","");
        String storedWorkspace=preferences.getString(CONNECTION+"workspace","");
        host=field("SSH host",storedHost,253,PLAIN_INPUT,false);
        port=field("SSH port",storedPort,5,InputType.TYPE_CLASS_NUMBER,false);
        user=field("SSH login",storedUser,64,PLAIN_INPUT,false);
        key=field("Termux identity filename in ~/.ssh",storedKey,64,PLAIN_INPUT,false);
        agent=field("Termux agent socket filename (optional)",storedAgent,64,PLAIN_INPUT,false);
        workspace=field("Absolute remote workspace",storedWorkspace,2048,PLAIN_INPUT,false);
        action("Allow Termux command access…",this::grantPermission);
        action("Save connection settings",this::saveConnection);
        action("Probe SSH connection",this::probe);
        paragraph("Verify the server's public host key independently and add it to Termux ~/.ssh/laxis_known_hosts. Termux must have OpenSSH and allow-external-apps enabled.");
        command=field("Shell command to run on the remote host","",8192,
                PLAIN_INPUT|InputType.TYPE_TEXT_FLAG_MULTI_LINE,true);
        action("Review and start remote job…",this::reviewStart);
        resume=field("Existing LAXIS job ID (optional)","",38,PLAIN_INPUT,false);
        action("Reconnect using this job ID…",this::reviewResume);
    }

    private void jobControls(SavedJob job) {
        paragraph("Saved job on "+job.endpoint.display()+"\nWorkspace: "+job.endpoint.workspace);
        TextView id=paragraph(job.id);
        id.setTextIsSelectable(true);
        id.setTypeface(Typeface.MONOSPACE);
        paragraph("Status and Attach reconnect to this exact host and job. Closing Studio never sends Cancel.");
        action("Check remote status",()->status(job));
        action("Attach in Termux…",()->reviewAttach(job));
        action("Cancel remote session…",()->reviewCancel(job));
        action("Forget this job on this device…",()->reviewForget(job));
        action("Allow Termux command access…",this::grantPermission);
    }

    private void saveConnection() {
        try {
            if(readJob()!=null)throw new IOException("A job is already saved. Forget it before changing this endpoint.");
            StudioRemoteSession.Endpoint endpoint=formEndpoint();
            SharedPreferences.Editor edit=preferences.edit();
            writeEndpoint(edit,CONNECTION,endpoint);
            if(!edit.commit())throw new IOException("Could not save this connection");
            showNotice("Connection settings saved. Nothing was sent.");
        } catch(IOException|IllegalArgumentException|ClassCastException problem) {
            explain(problem);
        }
    }

    private void grantPermission() {
        if(!visible()||busy)return;
        try {
            StudioTermuxTransport.validateInstallation(activity);
            if(StudioTermuxTransport.hasPermission(activity)) {
                showNotice("Termux command permission is already granted. Nothing was sent.");
                return;
            }
            showNotice("After granting access, select the remote action again. Nothing is sent automatically.");
            activity.requestPermissions(new String[]{StudioTermuxTransport.RUN_COMMAND_PERMISSION},
                    TERMUX_PERMISSION_REQUEST);
        } catch(IOException|RuntimeException problem) {
            explain(problem);
        }
    }

    private boolean canSend() {
        if(!visible()||busy)return false;
        try {
            StudioTermuxTransport.validateInstallation(activity);
            if(!StudioTermuxTransport.hasPermission(activity)) {
                showNotice("Select Allow Termux command access first, then choose the action again. Nothing was sent.");
                return false;
            }
            return true;
        } catch(IOException|RuntimeException problem) {
            explain(problem);
            return false;
        }
    }

    private void probe() {
        try {
            if(readJob()!=null)throw new IOException("A job is already saved. Reopen this panel to check it.");
            StudioRemoteSession.Request request=StudioRemoteSession.probe(formEndpoint());
            if(canSend())send(request,"Checking SSH and the remote workspace…");
        } catch(IOException|IllegalArgumentException|ClassCastException problem) {
            explain(problem);
        }
    }

    private void reviewStart() {
        try {
            if(readJob()!=null)throw new IOException("A job is already saved. Check it before starting another.");
            StudioRemoteSession.Endpoint endpoint=formEndpoint();
            String script=command.getText().toString();
            SavedJob job=new SavedJob(StudioRemoteSession.newJobId(),endpoint);
            StudioRemoteSession.Request request=StudioRemoteSession.start(endpoint,job.id,script);
            confirm("Run this command on the remote host?",
                    endpoint.display()+"\nWorkspace: "+endpoint.workspace+"\nJob: "+job.id+
                    "\n\n"+script,"Start remote job",()->startJob(job,request));
        } catch(IOException|IllegalArgumentException|ClassCastException problem) {
            explain(problem);
        }
    }

    private void startJob(SavedJob job,StudioRemoteSession.Request request) {
        if(!canSend())return;
        try {
            remember(job);
        } catch(IOException|IllegalArgumentException|ClassCastException problem) {
            explain(problem);
            return;
        }
        // Once the ID is durable, keep it even if Android cannot confirm the
        // delivery. Never automatically rerun a possibly-started command.
        render();
        send(request,"Waiting for Termux to confirm Start…");
    }

    private void reviewResume() {
        try {
            if(readJob()!=null)throw new IOException("A job is already saved. Check it before reconnecting another.");
            StudioRemoteSession.Endpoint endpoint=formEndpoint();
            SavedJob job=new SavedJob(resume.getText().toString().trim(),endpoint);
            StudioRemoteSession.Request request=StudioRemoteSession.status(job.endpoint,job.id);
            confirm("Reconnect to this job?",job.endpoint.display()+"\nWorkspace: "+job.endpoint.workspace+
                    "\nJob: "+job.id+"\n\nStudio will check its status, not run the original command.",
                    "Reconnect",()->{
                if(!canSend())return;
                try {
                    remember(job);
                    render();
                    send(request,"Checking the saved job…");
                } catch(IOException|IllegalArgumentException|ClassCastException problem) {
                    explain(problem);
                }
            });
        } catch(IOException|IllegalArgumentException|ClassCastException problem) {
            explain(problem);
        }
    }

    private void status(SavedJob job) {
        if(!verifyCurrent(job)||!canSend())return;
        send(StudioRemoteSession.status(job.endpoint,job.id),"Checking the saved job…");
    }

    private void reviewAttach(SavedJob job) {
        confirm("Attach in Termux?",target(job)+"\n\nTermux opens an interactive SSH terminal. "+
                "Detach with Ctrl+B, then D. This does not restart the command.","Attach",()->{
            if(!verifyCurrent(job)||!canSend())return;
            try {
                StudioTermuxTransport.openTerminal(activity,StudioRemoteSession.attach(job.endpoint,job.id));
                showNotice("Attach requested in Termux. Check the Termux terminal to see whether it connected.");
            } catch(IOException|RuntimeException problem) {
                explain(problem);
            }
        });
    }

    private void reviewCancel(SavedJob job) {
        confirm("Close this remote session?",target(job)+"\n\nThis closes the tmux session and "+
                "removes its retained terminal output. It does not undo changes made to remote files.",
                "Cancel remote session",()->{
            if(!verifyCurrent(job)||!canSend())return;
            send(StudioRemoteSession.cancel(job.endpoint,job.id),"Waiting for the server to confirm Cancel…");
        });
    }

    private void reviewForget(SavedJob job) {
        confirm("Forget this job locally?",target(job)+"\n\nNothing is sent to the server. "+
                "A running job can continue. Save the ID if you want to reconnect later.","Forget only",()->{
            if(!verifyCurrent(job))return;
            try {
                if(!removeJob(preferences.edit()).commit())throw new IOException("Could not forget the saved job");
                render();
                showNotice("Job ID forgotten on this device. Nothing was sent to the remote host.");
            } catch(IOException|RuntimeException problem) {
                explain(problem);
            }
        });
    }

    private void confirmInvalidReset() {
        confirm("Clear invalid remote settings?","This clears only the local connection and saved job details. "+
                "This does not send a stop request to the server.","Clear local settings",()->{
            if(preferences.edit().clear().commit()) {
                render();
                showNotice("Local remote settings cleared. Nothing was sent.");
            } else showNotice("Could not clear the local remote settings.");
        });
    }

    private void send(StudioRemoteSession.Request request,String progress) {
        if(!visible()||busy)return;
        busy=true;
        updateActions();
        showNotice(progress);
        try {
            waiting=StudioTermuxTransport.run(activity,request,(result,error)->{
                waiting=null;
                busy=false;
                if(!visible())return;
                updateActions();
                if(error!=null) {
                    explain(error);
                    return;
                }
                showNotice(format(result));
            });
        } catch(IOException|RuntimeException problem) {
            busy=false;
            updateActions();
            explain(problem);
        }
    }

    private static String format(StudioRemoteSession.Result result) {
        final String state;
        switch(result.state) {
            case READY: state="SSH connected. tmux and the remote workspace are available."; break;
            case STARTED: state="Remote session started. Check Status for its output and exit result."; break;
            case RUNNING: state="Remote job is still running."; break;
            case EXITED: state="Remote job exited with code "+result.exitCode+"."; break;
            case SIGNALLED: state="Remote job ended with signal "+
                    (result.signalName.isEmpty()?Integer.toString(result.signal):result.signalName)+"."; break;
            case ENDED: state="Remote pane ended. tmux did not provide an exit status."; break;
            case MISSING: state="No session with this ID was found. This does not establish whether the command ever ran."; break;
            case CANCELLED: state="Remote session closed. Remote file changes were not reverted."; break;
            default: state="Unknown remote session result.";
        }
        return result.output.isEmpty()?state:state+"\n\n"+result.output;
    }

    private boolean verifyCurrent(SavedJob shown) {
        if(!visible()||busy)return false;
        try {
            SavedJob current=readJob();
            if(current!=null&&shown.same(current))return true;
            render();
            showNotice("The saved job changed. Nothing was sent.");
        } catch(IllegalArgumentException|ClassCastException e) {
            explain(e);
        }
        return false;
    }

    private void remember(SavedJob job) throws IOException {
        if(readJob()!=null)throw new IOException("A job is already saved. Nothing was sent.");
        SharedPreferences.Editor edit=preferences.edit().putString(SAVED_JOB,job.id);
        writeEndpoint(edit,CONNECTION,job.endpoint);
        writeEndpoint(edit,JOB_CONNECTION,job.endpoint);
        if(!edit.commit())throw new IOException("Could not save the job ID before sending. Nothing was sent.");
    }

    private SavedJob readJob() {
        String id=preferences.getString(SAVED_JOB,null);
        if(id==null)return null;
        return new SavedJob(id,new StudioRemoteSession.Endpoint(
                preferences.getString(JOB_CONNECTION+"host",""),
                parsePort(preferences.getString(JOB_CONNECTION+"port","")),
                preferences.getString(JOB_CONNECTION+"user",""),
                preferences.getString(JOB_CONNECTION+"key",""),
                preferences.getString(JOB_CONNECTION+"agent",""),
                preferences.getString(JOB_CONNECTION+"workspace","")));
    }

    private static void writeEndpoint(SharedPreferences.Editor edit,String prefix,StudioRemoteSession.Endpoint endpoint) {
        edit.putString(prefix+"host",endpoint.host).putString(prefix+"port",Integer.toString(endpoint.port))
                .putString(prefix+"user",endpoint.user).putString(prefix+"key",endpoint.keyFile)
                .putString(prefix+"agent",endpoint.agentsocket==null?"":endpoint.agentsocket)
                .putString(prefix+"workspace",endpoint.workspace);
    }

    private static SharedPreferences.Editor removeJob(SharedPreferences.Editor edit) {
        edit.remove(SAVED_JOB);
        for(String suffix:new String[]{"host","port","user","key","agent","workspace"})
            edit.remove(JOB_CONNECTION+suffix);
        return edit;
    }

    private StudioRemoteSession.Endpoint formEndpoint() {
        return new StudioRemoteSession.Endpoint(value(host).trim(),parsePort(value(port).trim()),
                value(user).trim(),value(key).trim(),value(agent).trim(),value(workspace));
    }

    private static int parsePort(String text) {
        try { return Integer.parseInt(text); }
        catch(NumberFormatException e) { throw new IllegalArgumentException("Enter a valid SSH port"); }
    }

    private static String value(EditText input) { return input.getText().toString(); }

    private static String target(SavedJob job) {
        return job.endpoint.display()+"\nWorkspace: "+job.endpoint.workspace+"\nJob: "+job.id;
    }

    private void confirm(String title,String details,String positive,Runnable agreed) {
        if(!visible()||busy)return;
        ScrollView preview=new ScrollView(activity);
        TextView message=new TextView(activity);
        message.setPadding(dp(20),dp(12),dp(20),dp(16));
        message.setTypeface(Typeface.MONOSPACE);
        message.setText(details);
        message.setTextIsSelectable(true);
        preview.addView(message);
        new AlertDialog.Builder(activity).setTitle(title).setView(preview).setNegativeButton("Back",null)
                .setPositiveButton(positive,(nested,button)->{ if(visible()&&!busy)agreed.run(); }).show();
    }

    private void updateActions() {
        for(Button action:actions)action.setEnabled(!busy);
    }

    private boolean visible() {
        return !closed&&!activity.isFinishing()&&!activity.isDestroyed()&&dialog!=null&&dialog.isShowing();
    }

    private void showNotice(String message) {
        if(notice==null)return;
        notice.setText(message);
        notice.setVisibility(View.VISIBLE);
        notice.announceForAccessibility(message.length()>180?message.substring(0,180):message);
    }

    private void explain(Exception problem) {
        String message=problem.getMessage();
        showNotice(message==null?"Could not complete the remote action.":StudioRemoteSession.plainOutput(message,1024));
    }

    private TextView paragraph(String string) {
        TextView view=new TextView(activity);
        view.setText(string);
        view.setPadding(0,dp(6),0,dp(6));
        body.addView(view,new LinearLayout.LayoutParams(-1,-2));
        return view;
    }

    private EditText field(String label,String current,int max,int inputType,boolean multiline) {
        TextView title=paragraph(label);
        EditText value=new EditText(activity);
        value.setId(View.generateViewId());
        value.setSingleLine(!multiline);
        value.setInputType(inputType);
        value.setImeOptions(value.getImeOptions()|EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING);
        value.setFilters(new InputFilter[]{new InputFilter.LengthFilter(max)});
        value.setText(current);
        if(multiline) {
            value.setMinLines(3);
            value.setMaxLines(6);
            value.setGravity(Gravity.TOP|Gravity.START);
            value.setTypeface(Typeface.MONOSPACE);
        }
        title.setLabelFor(value.getId());
        body.addView(value,new LinearLayout.LayoutParams(-1,-2));
        return value;
    }

    private void action(String label,Runnable work) {
        Button button=new Button(activity);
        button.setText(label);
        button.setAllCaps(false);
        button.setOnClickListener(v->{ if(visible()&&!busy)work.run(); });
        body.addView(button,new LinearLayout.LayoutParams(-1,-2));
        actions.add(button);
    }

    private int dp(int value) {
        return Math.round(activity.getResources().getDisplayMetrics().density*value);
    }

    private static final class SavedJob {
        final String id;
        final StudioRemoteSession.Endpoint endpoint;

        SavedJob(String id,StudioRemoteSession.Endpoint endpoint) {
            if(!StudioRemoteSession.validJobId(id))throw new IllegalArgumentException("Enter the complete LAXIS remote job ID");
            this.id=id;
            this.endpoint=endpoint;
        }

        boolean same(SavedJob other) {
            return id.equals(other.id)&&endpoint.host.equals(other.endpoint.host)&&endpoint.port==other.endpoint.port&&
                    endpoint.user.equals(other.endpoint.user)&&endpoint.keyFile.equals(other.endpoint.keyFile)&&
                    Objects.equals(endpoint.agentsocket,other.endpoint.agentsocket)&&
                    endpoint.workspace.equals(other.endpoint.workspace);
        }
    }
}
