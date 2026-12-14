package org.nativelisp.app;

/** Build-time default for the historical template; never selected at runtime. */
final class StandaloneBuildProfile {
    static final boolean LINKED_ONLY = false;
    static final boolean RETAINED_SESSION = false;
    private StandaloneBuildProfile() {}
}
