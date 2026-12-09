"""LAXIS LSP transport and real analyzer protocol fixtures.

Set LAXIS_LSP_ANALYSIS to the built analyzer command to run the end-to-end
stdio test, e.g. LAXIS_LSP_ANALYSIS=$PWD/build/laxis-lsp-analysis.
"""
import importlib.util
import io
import os
from pathlib import Path
import shlex
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts" / "laxis-lsp.py"
spec = importlib.util.spec_from_file_location("laxis_lsp", SCRIPT)
lsp = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lsp)


def request(msg_id, method, params=None):
    item = {"jsonrpc": "2.0", "id": msg_id, "method": method}
    if params is not None:
        item["params"] = params
    return item


def notification(method, params=None):
    item = {"jsonrpc": "2.0", "method": method}
    if params is not None:
        item["params"] = params
    return item


def doc(uri):
    return {"textDocument": {"uri": uri}}


def position(line, character):
    return {"line": line, "character": character}


def open_file(uri, text, version=1):
    return notification("textDocument/didOpen", {
        "textDocument": {"uri": uri, "languageId": "laxis", "version": version, "text": text}})


def change_file(uri, changes, version):
    return notification("textDocument/didChange", {
        "textDocument": {"uri": uri, "version": version}, "contentChanges": changes})


class FramingAndCoordinates(unittest.TestCase):
    def test_reads_utf8_length_and_sequential_frames(self):
        rich = b'{"value":"\xf0\x9f\x98\x80"}'
        first = f"content-length: {len(rich)}\r\nContent-Type: application/vscode-jsonrpc; charset=utf-8\r\n\r\n".encode() + rich
        second = lsp.frame(request(2, "shutdown"))
        transport = io.BytesIO(first + second)
        self.assertEqual(lsp.json_load(lsp.read_frame(transport)), {"value": "😀"})
        self.assertEqual(lsp.json_load(lsp.read_frame(transport)), request(2, "shutdown"))
        self.assertIsNone(lsp.read_frame(transport))

    def test_invalid_framing_fails_closed(self):
        malformed = (
            b"Content-Length: 3\n\n123",
            b"Content-Length: 3\r\nContent-Length: 4\r\n\r\n123",
            b"Content-Type: application/json\r\n\r\n{}",
            b"Content-Length: 4\r\n\r\n123",
            b"Content-Length: 999999999\r\n\r\n",
            b"Content-Length: 2\r\nContent-Type: application/json; charset=latin-1\r\n\r\n{}",
        )
        for data in malformed:
            with self.subTest(data=data), self.assertRaises(lsp.FramingError):
                lsp.read_frame(io.BytesIO(data))

    def test_json_is_strict(self):
        for data in (b'{"x": NaN}', b'{"x": 1, "x": 2}', b'{"x":"\xff"}'):
            with self.subTest(data=data), self.assertRaises(ValueError):
                lsp.json_load(data)

    def test_utf16_and_line_endings(self):
        view = lsp.Document("untitled:case.lxs", "a😀z\r\n漢\rnext\n", 1)
        self.assertEqual(view.byte_offset(position(0, 3)), 5)
        self.assertEqual(view.byte_offset(position(0, 99)), 6)
        self.assertEqual(view.position(7), position(0, 4))
        self.assertEqual(view.position(8), position(1, 0))
        self.assertEqual(view.position(12), position(2, 0))
        self.assertEqual(view.byte_offset(position(1, 1)), 11)
        self.assertEqual(view.position(len(view.raw)), position(3, 0))
        with self.assertRaisesRegex(lsp.RequestError, "surrogate"):
            view.byte_offset(position(0, 2))
        with self.assertRaisesRegex(lsp.AnalysisError, "split"):
            view.position(3)

    def test_multiple_changes_are_one_revision(self):
        view = lsp.Document("untitled:case.lxs", "a😀z\r\nlet", 1)
        changed = view.changed(2, [
            {"range": {"start": position(0, 1), "end": position(0, 3)}, "rangeLength": 2, "text": "é"},
            {"range": {"start": position(0, 2), "end": position(1, 1)}, "rangeLength": 4, "text": "木"},
        ])
        self.assertEqual(changed.text, "aé木et")
        self.assertEqual(changed.version, 2)
        self.assertEqual(view.text, "a😀z\r\nlet")


class Stub:
    def __init__(self):
        self.calls = []
        self.bogus = False

    def call(self, operation, documents, active, offset=0, declarations=False):
        self.calls.append((operation, [(item.uri, item.version, item.text) for item in documents],
                           active, offset, declarations))
        if self.bogus:
            return []
        if operation == "completion":
            return [["sample", 3, "open LAXIS source"]]
        if operation == "references":
            return [[active.uri, offset, offset + 1]]
        return []


class ServerState(unittest.TestCase):
    def setUp(self):
        self.messages = []
        self.analysis = Stub()
        self.server = lsp.Server(self.analysis, self.messages.append)

    def test_lifecycle_and_notification_errors(self):
        self.server.handle(request(1, "textDocument/completion"))
        self.server.handle(request(2, "initialize", {"capabilities": {}}))
        self.server.handle(notification("initialized", {}))
        self.server.handle(request(3, "initialize", {"capabilities": {}}))
        self.server.handle(notification("another/method"))
        self.server.handle(request(4, "another/method"))
        self.server.handle(request(5, "shutdown"))
        self.server.handle(request(6, "textDocument/completion"))
        self.server.handle(notification("exit"))
        self.assertEqual(self.server.exit_code, 0)
        by_id = {item["id"]: item for item in self.messages}
        self.assertEqual(by_id[1]["error"]["code"], -32002)
        self.assertEqual(by_id[2]["result"]["capabilities"]["textDocumentSync"]["change"], 2)
        self.assertEqual(by_id[3]["error"]["code"], -32600)
        self.assertEqual(by_id[4]["error"]["code"], -32601)
        self.assertIsNone(by_id[5]["result"])
        self.assertIn("error", by_id[6])
        self.assertEqual(len(self.messages), 6)

    def test_versions_scope_and_diagnostics_clear(self):
        uri = "file:///example/check.lxs"
        self.server.handle(request("setup", "initialize", {}))
        self.server.handle(open_file(uri, "😀xyz"))
        self.server.handle(change_file(uri, [
            {"range": {"start": position(0, 1), "end": position(0, 2)}, "text": "!"}], 2))
        self.server.handle(change_file(uri, [{"text": "stale"}], 1))
        self.assertEqual(len(self.analysis.calls), 1)
        self.server.handle(change_file(uri, [{"text": "😀z"}], 3))
        self.server.handle(request("ref", "textDocument/references",
                                   {**doc(uri), "position": position(0, 2),
                                    "context": {"includeDeclaration": True}}))
        self.assertEqual(self.analysis.calls[-1][-2:], (4, True))
        self.assertEqual(self.messages[-1]["result"][0]["range"],
                         {"start": position(0, 2), "end": position(0, 3)})
        self.server.handle(notification("textDocument/didClose", doc(uri)))
        self.assertEqual(self.messages[-1]["params"], {"uri": uri, "version": 3, "diagnostics": []})
        self.server.handle(request("closed", "textDocument/completion", {**doc(uri), "position": position(0, 0)}))
        self.assertIsNone(self.messages[-1]["result"])

    def test_nonlaxis_buffers_are_never_sent(self):
        self.server.handle(request(1, "initialize", {}))
        self.server.handle(notification("textDocument/didOpen", {
            "textDocument": {"uri": "file:///private.txt", "languageId": "plaintext",
                             "text": "do not send", "version": 1}}))
        self.assertEqual(self.analysis.calls, [])
        self.assertEqual(self.server.documents, {})


BACKEND_BIN = os.getenv("LAXIS_LSP_ANALYSIS_BINARY")
BACKEND_COMMAND = os.getenv("LAXIS_LSP_ANALYSIS")
BACKEND = [BACKEND_BIN] if BACKEND_BIN else shlex.split(BACKEND_COMMAND or "")


@unittest.skipUnless(BACKEND, "requires real analyzer via LAXIS_LSP_ANALYSIS")
class ExternalEndpoint(unittest.TestCase):
    def exchange(self, messages):
        sent = b"".join(lsp.frame(item) for item in messages)
        command = [sys.executable, str(SCRIPT), "--analysis", *BACKEND]
        run = subprocess.run(command, input=sent, capture_output=True, timeout=40)
        self.assertEqual(run.returncode, 0, run.stderr.decode())
        in_stream = io.BytesIO(run.stdout)
        messages = []
        while (item := lsp.read_frame(in_stream)) is not None:
            messages.append(lsp.json_load(item))
        return messages

    def test_real_stdio_with_checked_analyzer(self):
        library = "file:///example/helpers.lxs"
        entry = "file:///example/main.lxs"
        source = "(do \"😀\" (combine 7 3))\r\n"
        messages = self.exchange((
            request(1, "initialize", {"capabilities": {"general": {"positionEncodings": ["utf-16"]}}}),
            notification("initialized", {}),
            open_file(library, "(defn combine (left right) (+ left right))\r\n"),
            open_file(entry, source),
            request(2, "textDocument/definition", {**doc(entry), "position": position(0, 11)}),
            request(3, "textDocument/references", {**doc(library), "position": position(0, 7),
                                                   "context": {"includeDeclaration": False}}),
            request(7, "textDocument/references", {**doc(entry), "position": position(0, 11),
                                                   "context": {"includeDeclaration": True}}),
            request(4, "textDocument/completion", {**doc(entry), "position": position(0, 12)}),
            request(5, "textDocument/completion", {**doc(library), "position": position(0, 32)}),
            change_file(entry, [{"text": "(do \"😀\" [combine 7 3))\r\n"}], 2),
            change_file(entry, [{"text": source}], 3),
            notification("textDocument/didClose", doc(entry)),
            request(6, "shutdown"),
            notification("exit"),
        ))
        responses = {item["id"]: item for item in messages if "id" in item}
        self.assertEqual(responses[1]["result"]["capabilities"]["positionEncoding"], "utf-16")
        self.assertEqual(responses[2]["result"], [
            {"uri": library, "range": {"start": position(0, 6), "end": position(0, 13)}}])
        self.assertEqual(responses[3]["result"], [
            {"uri": entry, "range": {"start": position(0, 10), "end": position(0, 17)}}])
        self.assertEqual(responses[7]["result"], responses[2]["result"] + responses[3]["result"])
        self.assertTrue(any(row["label"] == "combine" for row in responses[4]["result"]["items"]))
        self.assertTrue(any(row["label"] == "left" and row["detail"] == "lexical binding"
                            for row in responses[5]["result"]["items"]))
        changed = [item["params"] for item in messages
                   if item.get("method") == "textDocument/publishDiagnostics" and item["params"]["uri"] == entry]
        broken = next(item for item in changed if item["version"] == 2)
        self.assertTrue(any(diag["severity"] == 1 and "delimiter" in diag["message"]
                            for diag in broken["diagnostics"]))
        self.assertFalse(any(diag["severity"] == 1
                             for item in changed if item["version"] == 3 for diag in item["diagnostics"]))
        self.assertIsNone(responses[6]["result"])

    def test_closed_scope_enables_types_and_disappears_when_reopened(self):
        library = "file:///example/calc.lxs"
        entry = "file:///example/main.lxs"
        messages = self.exchange((
            request(1, "initialize", {"initializationOptions": {"laxisClosedSources": [library, entry]}}),
            open_file(entry, '(double "bad")'),
            open_file(library, "(defn double ((amount :i64)) :i64 (+ amount amount))"),
            notification("textDocument/didClose", doc(library)),
            request(2, "shutdown"),
            notification("exit"),
        ))
        entry_diagnostics = [event["params"]["diagnostics"] for event in messages
                             if event.get("method") == "textDocument/publishDiagnostics"
                             and event["params"]["uri"] == entry]
        self.assertEqual(len(entry_diagnostics), 3)
        self.assertFalse(any(row["severity"] == 1 for row in entry_diagnostics[0]))
        self.assertTrue(any(row["severity"] == 1 and "expects i64" in row["message"]
                            and row["range"] == {"start": position(0, 8), "end": position(0, 13)}
                            for row in entry_diagnostics[1]))
        self.assertFalse(any(row["severity"] == 1 for row in entry_diagnostics[2]))



if __name__ == "__main__":
    unittest.main()
