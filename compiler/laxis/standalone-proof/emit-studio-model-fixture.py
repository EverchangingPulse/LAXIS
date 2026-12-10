#!/usr/bin/env python3
"""Materialize a historical Android wire sample in the offline arena fixture."""
import json
from pathlib import Path
import sys

raw = Path(sys.argv[1]).read_bytes()
model = json.loads(raw)
lines = []
atoms = {}


def bytes_literal(data):
    return '"' + ''.join(f'\\{b:03o}' for b in data) + '"'


def slot(expr):
    var = f"n{len(lines)}"
    lines.append(f"    long {var}={expr}; if ({var}<=0) return -1;")
    return var


def value(obj):
    if type(obj) is list:
        tail = "0"
        for x in reversed(obj):
            first = value(x)
            tail = slot(f"laxis_arena_cons(arena,{first},{tail})")
        return tail
    key = type(obj), obj
    if key in atoms:
        return atoms[key]
    if type(obj) is str:
        data = obj.encode()
        expr = f"laxis_arena_text(arena,{bytes_literal(data)},{len(data)})"
    elif type(obj) is bool:
        expr = f"laxis_arena_scalar(arena,4,{int(obj)})"
    elif type(obj) is int and -(2**63) <= obj < 2**63:
        word = "INT64_MIN" if obj == -(2**63) else f"INT64_C({obj})"
        expr = f"laxis_arena_scalar(arena,3,{word})"
    else:
        raise TypeError(type(obj))
    result = slot(expr)
    atoms[key] = result
    return result


root = value(model)
print("static long imported_startup_model(void) {")
print(*lines, sep="\n")
print(f"    return {root};\n}}")
print("static const unsigned char expected_startup_model[] =")
wire = raw.removesuffix(b"\n")
for i in range(0, len(wire), 240):
    print(bytes_literal(wire[i:i+240]))
print(";")


def find_widget(node, role):
    if type(node) is not list:
        return None
    if len(node) == 7 and node[2] == role:
        return node
    for child in node:
        found = find_widget(child, role)
        if found is not None:
            return found
    return None


toolbar = find_widget(model, "toolbar")
if toolbar is None:
    raise ValueError("Reference startup response has no toolbar")
# The reference formatter uses six-byte escapes for every control byte.
def legacy_json(x):
    if type(x) is str:
        return '"' + ''.join(
            f'\\u{ord(c):04x}' if ord(c) < 32 else '\\' + c if c in '"\\' else c
            for c in x) + '"'
    if type(x) is list:
        return '[' + ','.join(map(legacy_json, x)) + ']'
    return json.dumps(x)


print("static const unsigned char expected_startup_toolbar[] =")
print(bytes_literal(legacy_json(toolbar).encode()))
print(";")

navigation = find_widget(model, "navigation")
if navigation is None:
    raise ValueError("Reference startup response has no navigation")
print("static const unsigned char expected_startup_navigation[] =")
print(bytes_literal(legacy_json(navigation).encode()))
print(";")
