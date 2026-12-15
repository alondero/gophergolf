"""Extract GopherGolf's PowerPC PEF, resource fork and course files from the
original StuffIt archive using The Unarchiver's command-line tools."""
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
from fetch_unar import ensure_unar  # noqa: E402


def apple_double_fork(data: bytes, entry_id: int = 2) -> bytes:
    """Extract a fork from an AppleDouble/AppleSingle wrapper if present."""
    if len(data) >= 26 and data[:4] == b"\x00\x05\x16\x07":
        count = struct.unpack(">H", data[24:26])[0]
        for i in range(count):
            o = 26 + i * 12
            eid, off, length = struct.unpack(">III", data[o:o + 12])
            if eid == entry_id:
                return data[off:off + length]
    return data


def _read(path):
    with open(path, "rb") as f:
        return f.read()


def _find(dirpath, predicate):
    for root, _, files in os.walk(dirpath):
        for name in files:
            path = os.path.join(root, name)
            if predicate(path, name):
                return path
    return None


def extract_archive(sit_path: str):
    """Return (pef_bytes, rsrc_fork_bytes, courses_dict)."""
    unar = ensure_unar()
    lsar = os.path.join(os.path.dirname(unar), "lsar.exe")
    if not os.path.exists(lsar):
        lsar = os.path.join(os.path.dirname(unar), "lsar")
    with tempfile.TemporaryDirectory(prefix="ggolf-") as tmp:
        subprocess.run([unar, "-q", "-k", "visible", "-o", tmp, sit_path],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        pef_path = _find(tmp, lambda p, n: n == "GopherGolf" and not n.endswith(".rsrc"))
        rsrc_path = _find(tmp, lambda p, n: n == "GopherGolf.rsrc")
        if not pef_path or not rsrc_path:
            raise ValueError("GopherGolf application or resource fork not found in archive")
        pef_bytes = _read(pef_path)
        if not pef_bytes.startswith(b"Joy!peffpwpc"):
            raise ValueError("GopherGolf data fork is not a PowerPC PEF")
        rsrc_bytes = apple_double_fork(_read(rsrc_path), 2)
        if struct.unpack(">II", rsrc_bytes[:8])[0] < 16:
            raise ValueError("invalid GopherGolf resource fork")

        # Map the original Mac course file names to unar's sanitized names.
        courses = {}
        try:
            info = subprocess.run([lsar, "-j", sit_path], capture_output=True, timeout=30)
            meta = json.loads(info.stdout.decode("utf-8", errors="ignore") or "{}")
        except Exception:
            meta = {}
        course_dir = os.path.join(os.path.dirname(pef_path), "courses")
        if os.path.isdir(course_dir):
            disk_names = os.listdir(course_dir)
            entries = meta.get("lsarContents", [])
            for entry in entries:
                xname = entry.get("XADFileName", "")
                if "/courses/" not in xname or xname.endswith("/"):
                    continue
                base = xname.rsplit("/", 1)[-1]
                if base.startswith("Icon"):
                    continue
                sanitized = re.sub(r'[<>:"/\\|?*]', "_", base)
                candidate = None
                if sanitized in disk_names:
                    candidate = sanitized
                else:
                    stem = base.split("(")[0]
                    for dn in disk_names:
                        if dn.startswith(stem) and not dn.startswith("Icon"):
                            candidate = dn
                            break
                if candidate:
                    courses[sanitized if sanitized == candidate else candidate] = _read(
                        os.path.join(course_dir, candidate))
        return pef_bytes, rsrc_bytes, courses
