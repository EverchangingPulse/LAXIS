# Build an independent Android app in LAXIS Studio

**File → New Android app** creates an editable Counter starter with a new
project, app target, and configured tests. **File → Build standalone APK**
checks the active project, its resolved source order, and the initial app
view before opening signing and save options. This is separate from **Build
IDE clone**. The result launches its own small LAXIS app shell and does not
contain Studio, its private workspace, or its permissions.

## App identity

A project's `app.lxd` is next to its existing `.lxp`:

```lisp
(lxd (kind app) (name "counter")
  (payload
    (standalone-app
      (id "org.example.laxiscounter")
      (name "My Counter")
      (version "1.0.0")
      (version-code 1)
      (assets ())
      (permissions ()))))
```

The `.lxp` still declares source files, dependency order, entry, and tests.
The separate data envelope avoids changing existing project manifests.
The optional `(icon "assets/icon.png")` chooses a checked project PNG.
Extra files must be named explicitly under the project's `assets/`; the
first shell packages them but does not expose a general asset reader.
Android permissions are rejected in this release, not silently granted.

## Sign, install, update

Use **Test sign and build** for an identity kept by this installation of
Studio. It is stable per application ID, but it does not travel to another
device and may be lost if Studio is uninstalled or its data removed. Use
**Use my key** and an RSA PKCS#12 developer keystore for a portable release.
Studio reads it from Android's picker and does not save its password or copy
the private key into the app. Keep the same ID and signing certificate when
upgrading; increase the version code.

Download/save the signed APK and open it using Android Files. It installs
next to Studio. Tap **Increment** in the Counter. Then edit the version in
`app.lxd`, rebuild, and install as an update **without uninstalling**. The
shell commits app state to that app's private storage before showing each
successful new view.

## App entry point

The current shell evaluates project source in the interpreter and calls
`(dispatch event argument state)`. Return a two-element list of next state
and a view, for example:

```lisp
(list state
  (list "column"
    (list (list "label" "Hello")
          (list "button" "Increment" "increment" ""))))
```

The initial event is `"init"` with saved state (or `nil`). The first release
implements labels, buttons, and columns with bounded data-only state. It
does not expose Studio commands, writable workspace access, or arbitrary
device APIs to a standalone app.

See [the Counter example](../examples/standalone-counter/) and its explicit
disposable Android installation test. Host signature, manifest and ARM64
execution checks are not a physical Android install test.

## Native Release

Choose **Native Release** in the build dialog to compile the exact app
source and package a verified native image. This profile requires every
app function to use supported compiler lowering. The starter's explicit
`do` bodies work with the current compiler. The first release is limited
to plain definitions with a bounded, acyclic, direct call graph; loops,
recursive or dynamic calls, user macros, device APIs and unsupported
operations refuse the build. Studio reports the compiler error rather
than quietly shipping an interpreted APK.

The native launcher authenticates the image against the exact bundled
source and invokes the native dispatch. If the image is present but
invalid, it stops with an error. It never falls back to interpretation.
An upgrade can switch from the interpreter to Native Release while
preserving state as long as the application ID, signing certificate
and app-state format remain compatible.
