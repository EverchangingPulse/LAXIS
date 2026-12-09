#!/usr/bin/env python3
"""LAXIS LSP transport over stdin/stdout. Analysis is provided by the checked Reader CLI."""

import argparse
import bisect
import json
import re
import subprocess
import sys
from urllib.parse import urlsplit

MAX_MESSAGE = 8 * 1024 * 1024
MAX_HEADER = 8192
MAX_SOURCE = 64 * 1024
MAX_OPEN = 64
MAX_ANALYSIS_SOURCES = 8
ANALYSIS_TIMEOUT = 5
PROTOCOL_MAGIC = b"LAXIS-LSP-ANALYSIS-1\n"
MISSING = object()


class FramingError(Exception):
    pass


class RequestError(Exception):
    def __init__(self, code, message):
        super().__init__(message)
        self.code = code


class AnalysisError(Exception):
    pass


def strict_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate key")
        result[key] = value
    return result


def no_constant(_):
    raise ValueError("nonfinite JSON value")


def json_load(data):
    return json.loads(data.decode("utf-8"), object_pairs_hook=strict_object,
                      parse_constant=no_constant)


def frame(message):
    body = json.dumps(message, separators=(",", ":"), ensure_ascii=True,
                      allow_nan=False).encode("utf-8")
    return f"Content-Length: {len(body)}\r\n\r\n".encode("ascii") + body


def read_frame(stream):
    headers = {}
    total = 0
    while True:
        line = stream.readline(MAX_HEADER + 1)
        if not line and total == 0:
            return None
        total += len(line)
        if total > MAX_HEADER or not line.endswith(b"\r\n"):
            raise FramingError("Invalid LSP message header")
        if line == b"\r\n":
            break
        try:
            name, value = line[:-2].decode("ascii").split(":", 1)
        except (UnicodeDecodeError, ValueError):
            raise FramingError("Invalid LSP message header") from None
        name = name.lower().strip()
        if not name or name in headers:
            raise FramingError("Duplicate or empty LSP message header")
        headers[name] = value.strip()
    size = headers.get("content-length", "")
    if not re.fullmatch(r"[0-9]{1,8}", size) or int(size) > MAX_MESSAGE:
        raise FramingError("Invalid LSP message length")
    content_type = headers.get("content-type", "")
    for parameter in content_type.split(";")[1:]:
        key, sep, value = parameter.strip().partition("=")
        if key.lower() == "charset" and (not sep or value.strip(' "').lower() not in ("utf-8", "utf8")):
            raise FramingError("Unsupported LSP charset")
    size = int(size)
    body = stream.read(size)
    if len(body) != size:
        raise FramingError("Truncated LSP message")
    return body


def is_integer(value):
    return type(value) is int


def require_dict(value, label):
    if not isinstance(value, dict):
        raise RequestError(-32602, f"Expected an object for {label}")
    return value


def require_text(value, label, maximum=MAX_MESSAGE):
    if not isinstance(value, str):
        raise RequestError(-32602, f"Expected text for {label}")
    try:
        size = len(value.encode("utf-8"))
    except UnicodeEncodeError:
        raise RequestError(-32602, f"Invalid Unicode in {label}") from None
    if size > maximum:
        raise RequestError(-32602, f"{label} exceeds the server's UTF-8 size limit")
    return value


def require_uri(value):
    uri = require_text(value, "document URI", 2048)
    if not uri or any(ord(char) < 33 or ord(char) == 127 for char in uri):
        raise RequestError(-32602, "Invalid document URI")
    try:
        if not urlsplit(uri).scheme:
            raise ValueError()
    except ValueError:
        raise RequestError(-32602, "Invalid document URI") from None
    return uri


def require_version(value):
    if not is_integer(value) or not -(2 ** 31) <= value < 2 ** 31:
        raise RequestError(-32602, "Invalid document version")
    return value


class Document:
    """Immutable UTF-8 buffer with reversible UTF-16 LSP coordinates."""

    def __init__(self, uri, text, version):
        self.uri = uri
        self.text = require_text(text, "document text", MAX_SOURCE)
        self.raw = self.text.encode("utf-8")
        self.version = version
        self.char_starts = [0]
        self.char_ends = []
        self.byte_starts = [0]
        previous = 0
        for match in re.finditer(r"\r\n|\r|\n", text):
            self.char_ends.append(match.start())
            self.char_starts.append(match.end())
            self.byte_starts.append(self.byte_starts[-1]
                                    + len(text[previous:match.end()].encode("utf-8")))
            previous = match.end()
        self.char_ends.append(len(text))

    def char_offset(self, position):
        position = require_dict(position, "position")
        line, column = position.get("line"), position.get("character")
        if not is_integer(line) or not is_integer(column) or not 0 <= line < len(self.char_starts) or column < 0:
            raise RequestError(-32602, "Position is outside the document")
        begin, end = self.char_starts[line], self.char_ends[line]
        used = 0
        for index in range(begin, end):
            if used == column:
                return index
            used += 2 if ord(self.text[index]) > 0xffff else 1
            if used > column:
                raise RequestError(-32602, "Position splits a UTF-16 surrogate pair")
        # LSP positions past the line length denote the end of that line.
        return end

    def byte_offset(self, position):
        offset = self.char_offset(position)
        line = position["line"]
        return self.byte_starts[line] + len(self.text[self.char_starts[line]:offset].encode("utf-8"))

    def position(self, offset):
        if not is_integer(offset) or not 0 <= offset <= len(self.raw):
            raise AnalysisError("The analyzer returned an invalid source span")
        line = bisect.bisect_right(self.byte_starts, offset) - 1
        raw_prefix = self.raw[self.byte_starts[line]:offset]
        try:
            prefix = raw_prefix.decode("utf-8")
        except UnicodeDecodeError:
            raise AnalysisError("The analyzer split a UTF-8 character") from None
        # A compiler position between CR and LF is the same editor position
        # as just before the CR. The following byte starts the new line.
        column = len(prefix.rstrip("\r\n").encode("utf-16-le")) // 2
        return {"line": line, "character": column}

    def lsp_range(self, start, end):
        if not is_integer(start) or not is_integer(end) or start > end:
            raise AnalysisError("The analyzer returned a reversed source span")
        return {"start": self.position(start), "end": self.position(end)}

    def changed(self, version, changes):
        if not isinstance(changes, list) or not changes:
            raise RequestError(-32602, "Expected at least one document change")
        view = self
        for change in changes:
            change = require_dict(change, "document change")
            text = require_text(change.get("text"), "replacement text", MAX_SOURCE)
            if "range" not in change:
                view = Document(self.uri, text, version)
                continue
            region = require_dict(change["range"], "edit range")
            start = view.char_offset(region.get("start"))
            end = view.char_offset(region.get("end"))
            if start > end:
                raise RequestError(-32602, "Document edit range is reversed")
            if "rangeLength" in change:
                expected = change["rangeLength"]
                actual = len(view.text[start:end].encode("utf-16-le")) // 2
                if not is_integer(expected) or expected != actual:
                    raise RequestError(-32602, "Document edit rangeLength does not match the previous revision")
            view = Document(self.uri, view.text[:start] + text + view.text[end:], version)
        return view


class Analyzer:
    def __init__(self, command):
        self.command = list(command)

    def call(self, operation, documents, active, offset=0, declarations=False):
        if not 1 <= len(documents) <= MAX_ANALYSIS_SOURCES:
            raise AnalysisError("Analyze up to eight open LAXIS files per language-server session")
        payload = bytearray(PROTOCOL_MAGIC)
        payload += f"{operation}\n{len(documents)}\n{documents.index(active)}\n{offset}\n{int(declarations)}\n".encode("ascii")
        for document in documents:
            uri = document.uri.encode("utf-8")
            payload += f"{len(uri)}\n{len(document.raw)}\n".encode("ascii")
            payload += uri
            payload += document.raw
        try:
            response = subprocess.run(self.command, input=payload, stdout=subprocess.PIPE,
                                      stderr=subprocess.DEVNULL, timeout=ANALYSIS_TIMEOUT,
                                      check=True)
            if len(response.stdout) > MAX_MESSAGE:
                raise AnalysisError("The analyzer result exceeded the size limit")
            rows = json_load(response.stdout)
        except (OSError, ValueError, RecursionError, subprocess.SubprocessError):
            raise AnalysisError("The LAXIS analyzer could not complete this request") from None
        if not isinstance(rows, list) or any(not isinstance(row, list) for row in rows):
            raise AnalysisError("The LAXIS analyzer returned an invalid result")
        return rows


class Server:
    def __init__(self, analyzer, write):
        self.analyzer = analyzer
        self.write = write
        self.documents = {}
        self.last_diagnostics = {}
        self.warned_analysis = False
        self.initialized = False
        self.closed_sources = ()
        self.shutdown = False
        self.exit_code = None

    def response(self, request_id, result=MISSING, error=None):
        data = {"jsonrpc": "2.0", "id": request_id}
        if error is not None:
            data["error"] = {"code": error.code, "message": str(error)}
        else:
            data["result"] = result
        self.write(data)

    def notify(self, method, params):
        self.write({"jsonrpc": "2.0", "method": method, "params": params})

    def publish(self, document, diagnostics, force=False):
        revision = (document.version, diagnostics)
        if force or self.last_diagnostics.get(document.uri) != revision:
            self.notify("textDocument/publishDiagnostics",
                        {"uri": document.uri, "version": document.version, "diagnostics": diagnostics})
            self.last_diagnostics[document.uri] = revision

    def scopes(self):
        if not self.closed_sources:
            if self.documents:
                yield list(self.documents.values()), False
            return
        configured = [self.documents[uri] for uri in self.closed_sources if uri in self.documents]
        unconfigured = [doc for uri, doc in self.documents.items() if uri not in self.closed_sources]
        if configured:
            yield configured, len(configured) == len(self.closed_sources)
        if unconfigured:
            yield unconfigured, False

    def refresh_diagnostics(self):
        if not self.documents:
            return
        result = {uri: [] for uri in self.documents}
        try:
            for documents, complete in self.scopes():
                rows = self.analyzer.call("diagnostics", documents, documents[0], declarations=complete)
                allowed_paths = {document.uri for document in documents}
                for row in rows:
                    if len(row) != 5:
                        raise AnalysisError("Invalid diagnostic row")
                    uri, start, end, severity, message = row
                    document = self.known_analysis_document(uri, allowed_paths)
                    if severity not in ("error", "unsupported") or not isinstance(message, str):
                        raise AnalysisError("Invalid diagnostic")
                    result[uri].append({"range": document.lsp_range(start, end), "message": message,
                                        "source": "laxis", "severity": 1 if severity == "error" else 3})
        except AnalysisError as error:
            if not self.warned_analysis:
                self.notify("window/logMessage", {"type": 2, "message": str(error)})
            self.warned_analysis = True
            # A failed analysis is not clean code; log it, but do not leave
            # editor markers attached to an obsolete source revision.
            for document in self.documents.values():
                if document.uri in self.last_diagnostics:
                    self.publish(document, [])
            return
        self.warned_analysis = False
        for uri, document in self.documents.items():
            self.publish(document, result[uri])

    def known_analysis_document(self, uri, allowed_paths):
        if not isinstance(uri, str) or uri not in allowed_paths or uri not in self.documents:
            raise AnalysisError("The analyzer returned a location outside open LAXIS documents")
        return self.documents[uri]

    def editor_uri(self, params):
        return require_uri(require_dict(params.get("textDocument"), "textDocument").get("uri"))

    def update(self, method, params):
        uri = self.editor_uri(params)
        if method == "textDocument/didOpen":
            item = params["textDocument"]
            language = item.get("languageId")
            if language != "laxis" and not urlsplit(uri).path.lower().endswith(".lxs"):
                return
            if uri in self.documents:
                return
            if len(self.documents) >= MAX_OPEN:
                raise RequestError(-32602, "Too many open LAXIS documents")
            version = require_version(item.get("version"))
            self.documents[uri] = Document(uri, item.get("text"), version)
        elif method == "textDocument/didChange":
            previous = self.documents.get(uri)
            if previous is None:
                return
            version = require_version(params["textDocument"].get("version"))
            if version <= previous.version:
                return  # obsolete notification, not a new working revision
            self.documents[uri] = previous.changed(version, params.get("contentChanges"))
        else:
            previous = self.documents.pop(uri, None)
            if previous is None:
                return
            self.publish(previous, [], force=True)
            self.last_diagnostics.pop(uri, None)
        self.refresh_diagnostics()

    def query(self, method, params):
        uri = self.editor_uri(params)
        document = self.documents.get(uri)
        if document is None:
            return None
        offset = document.byte_offset(params.get("position"))
        operation = method.rsplit("/", 1)[-1]
        declarations = False
        if operation == "references":
            declarations = require_dict(params.get("context"), "references context").get("includeDeclaration")
            if type(declarations) is not bool:
                raise RequestError(-32602, "Missing includeDeclaration flag")
        project = next(group for group, _ in self.scopes() if document in group)
        allowed_paths = {item.uri for item in project}
        rows = self.analyzer.call(operation, project, document, offset, declarations)
        if operation == "completion":
            result = []
            for row in rows:
                if len(row) != 3 or not isinstance(row[0], str) or not is_integer(row[1]) or not 1 <= row[1] <= 25 or not isinstance(row[2], str):
                    raise AnalysisError("Invalid completion candidate")
                result.append({"label": row[0], "kind": row[1], "detail": row[2]})
            return {"isIncomplete": len(result) >= 256, "items": result}
        locations = []
        for row in rows:
            if len(row) != 3:
                raise AnalysisError("Invalid navigation location")
            target, start, end = row
            locations.append({"uri": target,
                              "range": self.known_analysis_document(target, allowed_paths).lsp_range(start, end)})
        return locations

    def handle(self, request):
        if not isinstance(request, dict) or request.get("jsonrpc") != "2.0":
            self.response(None, error=RequestError(-32600, "Invalid Request"))
            return
        request_id = request.get("id", MISSING)
        notification = request_id is MISSING
        method = request.get("method")
        if not isinstance(method, str) or not notification and not (isinstance(request_id, str) or is_integer(request_id)):
            self.response(None, error=RequestError(-32600, "Invalid Request"))
            return
        if method == "exit" and notification:
            self.exit_code = 0 if self.shutdown else 1
            return
        try:
            if self.shutdown:
                raise RequestError(-32600, "LAXIS server has shut down")
            if method == "initialize":
                if self.initialized:
                    raise RequestError(-32600, "LAXIS server is already initialized")
                if notification:
                    return
                params = require_dict(request.get("params"), "initialize params")
                options = params.get("initializationOptions")
                if isinstance(options, dict) and "laxisClosedSources" in options:
                    values = options["laxisClosedSources"]
                    if not isinstance(values, list) or not 1 <= len(values) <= MAX_ANALYSIS_SOURCES:
                        raise RequestError(-32602, "laxisClosedSources requires one to eight ordered document URIs")
                    self.closed_sources = tuple(require_uri(value) for value in values)
                    if len(set(self.closed_sources)) != len(self.closed_sources):
                        self.closed_sources = ()
                        raise RequestError(-32602, "laxisClosedSources contains duplicate document URIs")
                self.initialized = True
                self.response(request_id, {"capabilities": {
                    "positionEncoding": "utf-16",
                    "textDocumentSync": {"openClose": True, "change": 2},
                    "completionProvider": {},
                    "definitionProvider": True,
                    "referencesProvider": True,
                }, "serverInfo": {"name": "LAXIS Language Server"}})
            elif not self.initialized:
                raise RequestError(-32002, "Server not initialized")
            elif method == "shutdown":
                if not notification:
                    self.shutdown = True
                    self.response(request_id, None)
            elif method in ("initialized", "$/cancelRequest", "$/setTrace", "textDocument/didSave"):
                if not notification:
                    raise RequestError(-32601, "Method not found")
            elif method in ("textDocument/didOpen", "textDocument/didChange", "textDocument/didClose"):
                if not notification:
                    raise RequestError(-32600, "Document synchronization is a notification")
                self.update(method, require_dict(request.get("params"), "notification params"))
            elif method in ("textDocument/completion", "textDocument/definition", "textDocument/references"):
                if not notification:
                    self.response(request_id, self.query(method, require_dict(request.get("params"), "request params")))
            else:
                raise RequestError(-32601, "Method not found")
        except RequestError as error:
            if not notification:
                self.response(request_id, error=error)
        except AnalysisError as error:
            if not notification:
                self.response(request_id, error=RequestError(-32603, str(error)))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--analysis", nargs=argparse.REMAINDER, required=True, metavar="PROGRAM",
                        help="LAXIS analyzer command, directly executed without a shell")
    args = parser.parse_args(argv)
    if not args.analysis:
        parser.error("--analysis requires an executable")
    reader, writer = sys.stdin.buffer, sys.stdout.buffer

    def write(message):
        writer.write(frame(message))
        writer.flush()

    server = Server(Analyzer(args.analysis), write)
    try:
        while server.exit_code is None:
            payload = read_frame(reader)
            if payload is None:
                break
            try:
                request = json_load(payload)
            except (ValueError, RecursionError):
                server.response(None, error=RequestError(-32700, "Parse error"))
                continue
            server.handle(request)
    except FramingError as error:
        print(str(error), file=sys.stderr)
        return 1
    except BrokenPipeError:
        return 1
    if server.exit_code is not None:
        return server.exit_code
    return 0 if server.shutdown else 1


if __name__ == "__main__":
    sys.exit(main())
