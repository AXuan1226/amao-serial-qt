#!/usr/bin/env python3
"""Bundle the Qt runtime payload and append it to the launcher to create a single exe."""

import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
QT_ROOT = Path(os.environ.get("QT_ROOT", r"C:\Qt\6.8.3\msvc2022_64"))
QT_BIN = QT_ROOT / "bin"
QT_PLUGINS = QT_ROOT / "plugins"
QT_TRANSLATIONS = QT_ROOT / "translations"
VS_REDIST = Path(os.environ.get(
    "VS_REDIST",
    r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.52.37025\x64\Microsoft.VC145.CRT",
))
VS_VCVARS = Path(os.environ.get(
    "VS_VCVARS",
    r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat",
))


def build_launcher() -> Path:
    out_dir = ROOT / "tools" / "bin"
    out_dir.mkdir(parents=True, exist_ok=True)
    exe = out_dir / "launcher.exe"
    source = ROOT / "launcher" / "launcher.cpp"
    bat = out_dir / "build_launcher.bat"
    bat.write_text(
        "@echo off\r\n"
        f'call "{VS_VCVARS}" >nul\r\n'
        f'cl /nologo /O2 /MT /EHsc /std:c++17 /utf-8 /DUNICODE /D_UNICODE "{source}" '
        f'/Fe:"{exe}" /Fo:"{out_dir}\\launcher.obj" '
        f'/link /SUBSYSTEM:WINDOWS shell32.lib ole32.lib user32.lib\r\n',
        encoding="ascii",
    )
    result = subprocess.run(["cmd.exe", "/c", str(bat)], capture_output=True)
    if result.returncode != 0 or not exe.exists():
        sys.stdout.write(result.stdout.decode("utf-8", errors="replace"))
        sys.stderr.write(result.stderr.decode("utf-8", errors="replace"))
        raise SystemExit("launcher build failed")
    return exe


def sign_file(path: Path) -> None:
    thumbprint = os.environ.get("SIGN_CERT_SHA1", "").strip()
    pfx = os.environ.get("SIGN_PFX", "").strip()
    if not thumbprint and not pfx:
        return
    signtool = Path(os.environ.get(
        "SIGNTOOL",
        r"C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe",
    ))
    if not signtool.exists():
        raise SystemExit(f"signtool not found: {signtool}")
    args = [str(signtool), "sign", "/fd", "SHA256",
            "/tr", os.environ.get("SIGN_TIMESTAMP_URL", "http://timestamp.digicert.com"),
            "/td", "SHA256"]
    if thumbprint:
        args += ["/sha1", thumbprint]
    else:
        args += ["/f", pfx, "/p", os.environ.get("SIGN_PFX_PASSWORD", "")]
    args.append(str(path))
    result = subprocess.run(args, capture_output=True)
    if result.returncode != 0:
        sys.stdout.write(result.stdout.decode("utf-8", errors="replace"))
        sys.stderr.write(result.stderr.decode("utf-8", errors="replace"))
        raise SystemExit(f"signing failed: {path}")
    print(f"signed: {path}")


def collect_payload(dist: Path) -> list[tuple[str, Path]]:
    files: list[tuple[str, Path]] = []
    app_exe = ROOT / "build" / "AmaoSerialQt.exe"
    if not app_exe.exists():
        raise SystemExit(f"missing built app: {app_exe}")
    stage_dir = ROOT / "tools" / "bin"
    stage_dir.mkdir(parents=True, exist_ok=True)
    staged_app = stage_dir / "AmaoSerialQtApp.exe"
    shutil.copyfile(app_exe, staged_app)
    sign_file(staged_app)
    files.append(("AmaoSerialQtApp.exe", staged_app))

    for name in ("Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "Qt6SerialPort.dll", "Qt6Core5Compat.dll"):
        files.append((name, dist / name))
    for name in ("vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll"):
        files.append((name, VS_REDIST / name))
    files.append(("platforms/qwindows.dll", dist / "platforms" / "qwindows.dll"))
    files.append(("imageformats/qico.dll", dist / "imageformats" / "qico.dll"))
    files.append(("translations/qt_zh_CN.qm", dist / "translations" / "qt_zh_CN.qm"))
    missing = [str(src) for _, src in files if not src.exists()]
    if missing:
        raise SystemExit("missing payload files:\n" + "\n".join(missing))
    return files


def build_payload(files: list[tuple[str, Path]], out_path: Path) -> None:
    # Rebuild the build-time dist files from Qt if needed? caller ensures they exist.
    header_id = hashlib.sha256()
    payload_parts: list[bytes] = []
    entries: list[tuple[str, int, int]] = []
    offset = 0
    for rel, src in files:
        data = src.read_bytes()
        header_id.update(rel.encode("utf-8"))
        header_id.update(b"\0")
        header_id.update(hashlib.sha256(data).digest())
        entries.append((rel, offset, len(data)))
        payload_parts.append(data)
        offset += len(data)
    payload_id = header_id.hexdigest()[:16].encode("ascii")

    dir_parts = [b"AMAODIR1", struct.pack("<III", 1, len(entries), len(payload_id)), payload_id]
    for rel, rel_offset, size in entries:
        rel_bytes = rel.encode("utf-8")
        dir_parts.append(struct.pack("<IQQ", len(rel_bytes), rel_offset, size))
        dir_parts.append(rel_bytes)
    directory = b"".join(dir_parts)
    payload = b"".join(payload_parts)

    stub = out_path.read_bytes()
    dir_offset = len(stub)
    dir_size = len(directory)
    payload_start = dir_offset + dir_size
    footer = b"AMAOSFX1" + struct.pack("<QQQ", dir_offset, dir_size, payload_start)
    with open(out_path, "wb") as f:
        f.write(stub)
        f.write(directory)
        f.write(payload)
        f.write(footer)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-launcher", action="store_true")
    args = parser.parse_args()
    dist = ROOT / "dist"
    out_dir = ROOT / "release"
    out_dir.mkdir(parents=True, exist_ok=True)
    out_exe = out_dir / "AmaoSerialQt.exe"

    launcher = ROOT / "tools" / "bin" / "launcher.exe"
    if not args.skip_launcher or not launcher.exists():
        launcher = build_launcher()
    shutil.copyfile(launcher, out_exe)
    files = collect_payload(dist)
    build_payload(files, out_exe)
    sign_file(out_exe)
    total = out_exe.stat().st_size
    print(f"single exe: {out_exe} ({total} bytes, {total / 1024 / 1024:.1f} MiB)")
    for rel, src in files:
        print(f"  {rel:32s} {src.stat().st_size:>10} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
