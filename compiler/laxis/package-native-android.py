"""Package an unsigned LAXIS Studio APK after native runtime acceptance."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[2]
CORE = {"liblisp_studio.so", "libnativelisp_cli.so"}
ANDROID_LIBS = {"libc.so", "libm.so", "libdl.so", "liblog.so", "libandroid.so", "libz.so"}
MACHINE_IMAGES = (b"LAXAOT1\n", b"LAXAOT2\n")
WIKI_DISPLAY_INPUTS = {"lib/wiki.lxs", "lib/wiki-entries.lxd", "lib/wiki-terms.lxd",
                       "lib/wiki-learning.lxd", "ide/wiki-ui.lxs", "scripts/export-wiki-display.lxs"}


def verify_wiki_display(path):
    display = json.loads(path.read_text(encoding="utf-8"))
    hashes = display["sourceSha256"]
    if set(hashes) != WIKI_DISPLAY_INPUTS or any(
        hashlib.sha256((ROOT / name).read_bytes()).hexdigest() != hashes[name]
        for name in WIKI_DISPLAY_INPUTS
    ):
        raise ValueError("Stale g-wiki display data; run scripts/build-wiki-display.sh")
    pages = display["pages"]
    for _, body, lessons, example in pages.values():
        for label, target, style in body + lessons + (example or []):
            if not isinstance(label, str) or (target and target not in pages) or style not in ("", "heading", "bold", "code"):
                raise ValueError("Invalid g-wiki style or navigation target")
    if any(target not in pages for target in display["aliases"].values()):
        raise ValueError("Invalid g-wiki alias target")
    root = pages["quick-start"]
    # Current Quick Start must be rendered from the approved lesson text,
    # not from a valid but older catalogue with the same keys and links.
    if (root[0] != "Quick Start: Your First Steps with LAXIS"
        or not "".join(run[0] for run in root[1]).startswith(
            "Programming is writing instructions for a computer.")
        or not "".join(run[0] for run in pages["quick-start-expressions"][1]).startswith(
            "Say you finished the laundry")):
        raise ValueError("g-wiki is rendering stale Quick Start text")
    if (display["aliases"].get("getting-started") != "quick-start"
        or not any(target == "quick-start-expressions" for _, target, _ in root[2])
        or not any(target for _, target, _ in root[1])
        or not any(style == "code" for _, _, style in pages["delay"][3])):
        raise ValueError("g-wiki is missing Quick Start links or rendered code")


def verify_elf(readelf, path, available):
    def inspect(flag):
        return subprocess.check_output([readelf, flag, str(path)], text=True)

    header = inspect("-h")
    if not (re.search(r"Machine:\s+AArch64", header) and re.search(r"Type:\s+DYN", header)):
        raise ValueError(f"{path.name}: expected an Android ARM64 shared image")
    segments = [int(line.split()[-1], 16) for line in inspect("-lW").splitlines()
                if line.strip().startswith("LOAD ")]
    if not segments or min(segments) < 16384:
        raise ValueError(f"{path.name}: unaligned Android ELF load segment")
    missing = set(re.findall(r"\(NEEDED\).*?\[(.*?)\]", inspect("-d"))) - available - ANDROID_LIBS
    if missing:
        raise ValueError(f"{path.name}: missing dependencies {', '.join(sorted(missing))}")


def verified_native_assets(directory):
    expected = {p.with_suffix(".lxc").name for p in (ROOT / "lib").glob("*.lxs")}
    expected.update(("editor-delimiters.lxc", "editor-refactor-native.lxc",
                     "editor-refactor-method-native.lxc","editor-refactor-class-native.lxc",
                     "editor-refactor-move-native.lxc","editor-symbol-native.lxc","editor-test-explorer-native.lxc","editor-voice-code-native.lxc"))
    compiled = directory / "compiled"
    if not compiled.is_dir() or {p.name for p in compiled.iterdir()} != expected:
        raise ValueError("No complete native library stage")
    if (directory / "native-startup/.offline-proof-only").exists():
        raise ValueError("Offline Studio proof assets cannot be packaged as a release")
    startup = directory / "native-startup/studio.lxc"
    for image in [startup, *sorted(compiled.iterdir())]:
        if not image.is_file() or image.is_symlink():
            raise ValueError(f"{image.name}: invalid native bundle image")
        with image.open("rb") as stream:
            magic = stream.read(8)
            if magic not in MACHINE_IMAGES:
                raise ValueError(f"{image.name}: not an authenticated native artifact format")
        if image.stat().st_size > (4 if magic == b"LAXAOT2\n" else 1) * 1024 * 1024:
            raise ValueError(f"{image.name}: invalid native bundle image")


def files_in(directory, prefix):
    return {f"{prefix}/{path.relative_to(directory).as_posix()}": path
            for path in sorted(directory.rglob("*")) if path.is_file()}


def package(args):
    if not (ROOT / "compiler/laxis/android-runtime/targets.cmake").is_file():
        raise ValueError("LAXIS Android cutover incomplete; refusing to package historical or cached binaries")
    # This package still boots and dispatches through the old C++ JNI/runtime.
    # ARM64 code in studio.lxc is not evidence that the execution path is independent.
    legacy_runtime = CORE & {"liblisp_studio.so", "libnativelisp_cli.so"}
    if legacy_runtime:
        raise ValueError("Studio release blocked: active legacy C++ runtime (" +
                         ", ".join(sorted(legacy_runtime)) + ")")
    asset_source = ROOT / "android/app/src/main/assets"
    verified_native_assets(args.native_assets)
    verify_wiki_display(asset_source / "docs/wiki-display.json")

    libs = {name: args.native_libs / name for name in sorted(CORE)}
    git = args.git_payload
    if git:
        git_libs = git / "lib/arm64-v8a"
        transport = {"libnativelisp_git.so", "libnativelisp_git_https.so"}
        optional = {p.name: p for p in git_libs.glob("*.so") if p.name not in CORE}
        if not transport <= optional.keys():
            raise ValueError("Missing verified Git payload")
        libs.update(optional)
    for path in libs.values():
        verify_elf(str(args.readelf), path, libs.keys())

    payload = {f"lib/arm64-v8a/{name}": path for name, path in libs.items()}
    payload.update({path.name: path for path in args.dex.glob("classes*.dex")})
    if "classes.dex" not in payload:
        raise ValueError("Missing classes.dex")
    for filename in ("studio.lxs", "layout.lxd"):
        payload[f"assets/{filename}"] = asset_source / filename
    payload.update(files_in(asset_source / "docs", "assets/docs"))
    payload.update(files_in(args.native_assets, "assets"))
    if args.upgrade_baseline:
        data = args.upgrade_baseline.read_bytes()
        if not re.fullmatch(rb"LAXIS-UPGRADE-1\n[0-9a-f]{64}\n(?:[0-9a-f]{40}|[0-9a-f]{64})\n", data):
            raise ValueError("Invalid Studio upgrade baseline")
        payload["assets/studio-upgrade-baseline"] = args.upgrade_baseline
    if args.app_template:
        if not args.app_template.is_file() or args.app_template.is_symlink() or args.app_template.stat().st_size>48*1024*1024:
            raise ValueError("Invalid standalone app template file")
        with ZipFile(args.app_template) as template:
            names=template.namelist()
            if len(names)!=len(set(names)) or template.testzip() is not None or not {
                "AndroidManifest.xml","resources.arsc","classes.dex","lib/arm64-v8a/liblaxis_app.so","assets/app.lxs"
            } <= set(names):
                raise ValueError("Incomplete independent app template")
        payload["assets/apk-template/laxis-runtime.apk"]=args.app_template
        example=ROOT/"examples/standalone-counter"
        payload["assets/apk-template/counter.lxs"]=example/"src/counter.lxs"
        payload["assets/apk-template/counter-tests.lxs"]=example/"tests/counter-tests.lxs"

    if git:
        payload["assets/git-ca.pem"] = git / "assets/git-ca.pem"
    if any(not p.is_file() or p.is_symlink() for p in payload.values()):
        raise ValueError("Missing or linked APK payload file")
    if any(name.endswith(".nlir") for name in payload):
        raise ValueError("Reference parser images cannot enter a native Android package")

    with tempfile.TemporaryDirectory(prefix="laxis-native-package-", dir=args.output.parent) as temp:
        staging = Path(temp)
        subprocess.run([*args.runtime_check, asset_source, args.native_assets, staging / "runtime"], check=True)

        unaligned = staging / "unaligned.apk"
        aligned = staging / "aligned.apk"
        shutil.copyfile(args.resources, unaligned)
        with ZipFile(unaligned, "a", compression=ZIP_DEFLATED, compresslevel=9) as archive:
            if payload.keys() & set(archive.namelist()):
                raise ValueError("Resource package already contains payload entries")
            for name, path in sorted(payload.items()):
                archive.write(path, name)
        zipalign = args.build_tools / "zipalign"
        subprocess.run([zipalign, "-f", "4", unaligned, aligned], check=True)
        subprocess.run([zipalign, "-c", "4", aligned], check=True)
        with ZipFile(aligned) as archive:
            names = archive.namelist()
            if len(names) != len(set(names)) or archive.testzip() is not None:
                raise ValueError("Invalid APK archive")
            if not {"AndroidManifest.xml", "resources.arsc", *payload} <= set(names):
                raise ValueError("Missing Android manifest, resources, or APK payload")
            if any(name.startswith("META-INF/") and name.endswith((".SF", ".RSA", ".DSA", ".EC")) for name in names):
                raise ValueError("Unexpected APK signature")
        badging = subprocess.check_output([args.build_tools / "aapt2", "dump", "badging", aligned], text=True)
        if "name='org.nativelisp.studio'" not in badging or "application-label:'LAXIS Studio'" not in badging:
            raise ValueError("Unexpected Android package or label")
        aligned.rename(args.output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("resources", "dex", "native-libs", "native-assets", "build-tools", "readelf", "output"):
        parser.add_argument(f"--{name}", type=Path, required=True)
    parser.add_argument("--git-payload", type=Path)
    parser.add_argument("--upgrade-baseline", type=Path)
    parser.add_argument("--app-template", type=Path, help="verified independent LAXIS app runtime template")
    parser.add_argument("--runtime-check", nargs=argparse.REMAINDER, required=True)
    args = parser.parse_args()
    args.output = args.output.resolve()
    if args.output.suffix != ".apk" or args.output.exists() or not args.output.parent.is_dir():
        parser.error("output must be a new .apk path in an existing directory")
    if not args.runtime_check:
        parser.error("pass the native Android runtime checker, optionally prefixed by an emulator")
    try:
        package(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"APK not assembled: {error}") from None
    print(f"Unsigned APK verified and ready for signing: {args.output}")


if __name__ == "__main__":
    main()
