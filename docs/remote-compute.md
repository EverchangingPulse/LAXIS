# Reconnect to a remote LAXIS job

Remote compute uses OpenSSH in **Termux** and runs the command you choose on a host you control. Studio does not sync your local project, provision a server, or read your SSH private key. Use a remote checkout that already has the project and its build tools.

## Set up once

1. On Android, install a compatible [Termux](https://github.com/termux/termux-app) release. In Termux, install OpenSSH with `pkg install openssh`.
2. On the remote POSIX host, make sure your SSH login has an authorized key, `/bin/sh`, a recent `tmux`, and an accessible absolute workspace path.
3. Put your authorized identity under Termux’s `~/.ssh` and give Studio just its filename, not the key itself. Batch mode never prompts for passwords. For a passphrase-protected key, load it in a Termux SSH agent listening at a named socket under `~/.ssh`, and choose that socket name in Studio.
4. Save the **server’s public host key**, obtained through the server console or another already trusted channel, in Termux’s `~/.ssh/laxis_known_hosts`. Use a line of the form `build-host.example ssh-ed25519 PUBLIC_KEY`. For a nondefault SSH port, use `[build-host.example]:2222 ssh-ed25519 PUBLIC_KEY`. The host and port must match Studio’s settings. Do not treat a key fetched from the first SSH connection as independently verified. An unknown or changed key blocks the connection until you verify and update it yourself.
5. [Permit Termux command requests](https://github.com/termux/termux-app/wiki/RUN_COMMAND-Intent) from Studio explicitly. In Termux’s `~/.termux/termux.properties`, set `allow-external-apps=true` and reload the settings if needed. Grant Studio the Termux command permission when prompted. This permits an app you authorize to start commands in Termux’s account; grant it only to apps you trust.

## Start and reconnect

- **Probe** verifies the SSH connection, `tmux`, and the remote directory without running your build.
- **Start** runs only the shell command you approve, from the configured remote directory. A simple first test is `pwd && printf '%s\n' 'Hello from the remote host'`.
- **Status** opens a new connection to the same job. It reports the observed pane state, any available exit status, and a bounded tail of that pane’s output. If Start loses its acknowledgement, check Status using the original job ID before starting another job.
- **Attach** opens the remote terminal in Termux. Detach with the normal [tmux](https://man.openbsd.org/tmux) prefix **Ctrl+B**, then **D**. Closing Studio or losing the connection is not a request to stop the job. A server reboot, `tmux` shutdown, or a host that kills login-session processes may still interrupt it.
- **Cancel** explicitly closes that job’s tmux session, including its retained pane output. It does not roll back files your command changed and is not guaranteed to stop descendants that deliberately detached from the session.

The connection fails closed on host key changes; no password fallback, agent forwarding, proxy commands, or first-contact trust prompts are enabled. Studio keeps only the connection settings needed for reconnecting; enable storage/sync or build actions separately if and when you want them.
