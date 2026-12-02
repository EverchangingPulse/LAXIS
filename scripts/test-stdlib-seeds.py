import json, pathlib, re
root=pathlib.Path(__file__).resolve().parents[1]
source=(root/'android/app/src/main/assets/studio.lisp').read_text()
def validate_lisp_string(literal, label):
    if not re.fullmatch(r'"(?:[^"\\]|\\[nrt"\\])*"', literal):
        raise SystemExit('Unsupported Native Lisp string escape: '+label)
    return json.loads(literal)

for file in sorted((root/'lib').glob('*.lisp')):
    pattern=r'\(host-write "src/lib/'+re.escape(file.name)+r'" ("(?:\\.|[^"\\])*")\)'
    match=re.search(pattern, source)
    if not match or validate_lisp_string(match[1], file.name)!=file.read_text():
        raise SystemExit('Mismatch: '+file.name)
print('All bundled Lisp libraries match their standalone source')

match=re.search(r'\(def layout-default-source ("(?:\\.|[^"\\])*")\)',source)
if not match or validate_lisp_string(match[1], 'default IDE layout')!=(root/'ide/layout.lisp').read_text():
    raise SystemExit('Mismatch: default IDE layout')
print('Bundled IDE layout matches ide/layout.lisp')

assert (root/"ide/agent-task.lisp").read_text() in source, "Agent task source mismatch"
assert (root/"ide/project-system.lisp").read_text() in source, "Project system source mismatch"
for file in sorted((root/"lib").glob("*.lisp")):
    assert file.read_bytes()==(root/"android/app/src/main/assets/docs"/file.name).read_bytes(), "Documentation source mismatch: "+file.name
print("Bundled agent task and library documentation match source")

assert (root/"ide/layout-designer.lisp").read_text() in source, "Visual layout designer source mismatch"
print("Bundled visual layout designer matches standalone source")

assert (root/"ide/layout.lisp").read_bytes()==(root/"android/app/src/main/assets/layout.lisp").read_bytes(), "Packaged layout asset mismatch"
print("Separate packaged layout asset matches source")

assert (root/"ide/live-reload.lisp").read_text() in source, "Live reload source mismatch"
print("Bundled live reload library matches standalone source")

assert (root/"ide/agent-graph-core.lisp").read_text() in source, "Agent graph source mismatch"
assert (root/"ide/agent-graph-core.lisp").read_text() in (root/"lib/assistant.lisp").read_text(), "Assistant graph source mismatch"
assert (root/"ide/agent-ui.lisp").read_text() in source, "Agent UI source mismatch"
print("Bundled agent graph and UI match standalone sources")
