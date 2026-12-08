# Experimental native Studio leaves

On ARM64 builds with the LAXIS compiler bootstrap, the IDE queues up to four
eligible functions after startup and each accepted hot swap. The compiler runs
on a background worker; the IDE uses its existing bytecode while it waits.
Each artifact is one definition, checked against its exact source before
activation in a private runtime. The app can reuse an unchanged function's
loaded image during an unrelated edit in the same process, without comparing
line numbers or patching machine-code addresses. Changed definitions get a new
key and cannot call the old image. Edits continue to use normal hot-swap
validation and state transfer.

Only pure two-argument integer addition, subtraction and multiplication are
admitted. The running IDE checks that the original primitive is still bound
and arguments fit the guarded range. Other code keeps the bytecode/interpreter
path. Failed compiles leave the IDE unchanged.

This is not whole-IDE native startup. It does not cache across app restarts or
handle native cross-function dependencies. The general rebuild planner still
requires a compiler-issued dependency and relocation map. The experiment
does not establish an Android performance improvement.
