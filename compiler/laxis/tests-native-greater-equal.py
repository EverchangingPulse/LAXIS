"""First-class interpreter and checked-native greater-than-or-equal parity."""
from pathlib import Path
import subprocess
import sys
import tempfile

cli = sys.argv[1:]
if not cli:
    raise SystemExit("Pass the candidate CLI, optionally prefixed by an emulator.")
with tempfile.TemporaryDirectory(prefix="laxis-greater-equal-") as work:
    cwd = Path(work)
    def call(*args: str) -> str:
        return subprocess.check_output(cli + list(args), cwd=cwd, text=True, timeout=180).strip()
    assert call("eval", """(list (function? >=) (>= 3 2) (>= 2 2) (>= 1 2)
                              (>= -2 -1) (>= 3.5 3) (>= 3 3.5)
                              (>= -0.0 0) (>= 100000000000000000000n 99999999999999999999n)
                              (funcall >= 5 5))""") == "(true true true false false true false true true true)"
    (cwd / "order.lxs").write_text("(defn at-least (x y) (>= x y))\n", encoding="utf-8")
    call("eval", '(compile-file "order.lxs")')
    assert (cwd / "order.lxc").read_bytes().startswith((b"LAXAOT1\n", b"LAXAOT2\n"))
    checks = """(list (at-least 3 2) (at-least 2 2) (at-least 1 2)
                       (at-least 3.5 3) (at-least 3 3.5)
                       (at-least 100000000000000000000n 99999999999999999999n))"""
    assert call("eval", f'(do (load "order.lxc") {checks})') == "(true true false true false true)"
    for values in ('"oops" 1', '100000000000000000000n 1.0'):
        interpreted = call("eval", f"(try (>= {values}) (catch error c (ex-message c)))")
        native = call("eval", f'(do (load "order.lxc") (try (at-least {values}) (catch error c (ex-message c))))')
        assert interpreted == native and interpreted.startswith('"'), (values, interpreted, native)
    assert "original >= binding" in call("eval", '''(do (load "order.lxc")
        (set >= (fn (x y) false)) (try (at-least 5 1) (catch error c (ex-message c))))''')
    print("PASS: >= interpreter and checked-native parity, first-class use, numeric errors, and rebinding guard.")
