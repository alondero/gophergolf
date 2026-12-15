"""Build gophergolf.exe: extract the original PowerPC PEF and resource fork,
recompile the PowerPC code to C, and link it with the Toolbox runtime.

    python build.py            # incremental build
    python build.py --clean    # rebuild everything
"""
import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(ROOT, "build")
GEN = os.path.join(BUILD, "gen")
OBJ = os.path.join(BUILD, "obj")
RUNTIME = os.path.join(ROOT, "runtime")
ARCHIVE = os.path.join(ROOT, "GopherGolf_3.11.sit")
RSRC = os.path.join(BUILD, "GopherGolf.rsrc")
PEF_FILE = os.path.join(BUILD, "GopherGolf.pef")
EXE = os.path.join(ROOT, "gophergolf.exe")

sys.path.insert(0, os.path.join(ROOT, "recomp"))


def find_gcc():
    for cand in (os.environ.get("CC"), shutil.which("gcc"), r"C:\ProgramData\mingw64\mingw64\bin\gcc.exe"):
        if cand and os.path.exists(cand):
            return cand
    sys.exit("gcc (MinGW-w64) not found: set CC or add it to PATH")


COMMON = ["-std=gnu11", "-O1", "-g", "-fno-strict-aliasing",
          "-I", RUNTIME, "-I", GEN]
RUNTIME_FLAGS = ["-Wall", "-Wextra", "-Wno-unused-parameter",
                 "-Wno-missing-field-initializers", "-Wno-sign-compare",
                 "-Wno-format-truncation", "-w"]
GEN_FLAGS = ["-w"]
LIBS = ["-lgdi32", "-lcomdlg32", "-lwinmm", "-luser32", "-Wl,--stack,67108864"]


def newest_mtime(paths):
    return max((os.path.getmtime(p) for p in paths if os.path.exists(p)), default=0)


def compile_one(gcc, src, obj, flags, deps):
    if os.path.exists(obj) and os.path.getmtime(obj) >= newest_mtime([src] + deps):
        return None
    cmd = [gcc] + COMMON + flags + ["-c", src, "-o", obj]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        return f"{os.path.basename(src)}:\n{r.stdout}{r.stderr}"
    if r.stderr.strip():
        print(r.stderr.strip())
    return None


MISSING_SOURCE = """The game's files are not in this repository. Put your copy of the original
GopherGolf 3.11 StuffIt archive (GopherGolf_3.11.sit) in the project folder, or point the build at it:

    python build.py --source PATH_TO_ARCHIVE
"""


def copy_courses(course_dir=None, data_dir=None):
    """Copy the extracted courses into the game's data folder so CustomGetFile can open them."""
    course_dir = course_dir or os.path.join(BUILD, "courses")
    data_dir = data_dir or os.path.join(ROOT, "GopherGolfData", "courses")
    if not os.path.isdir(course_dir):
        return
    os.makedirs(data_dir, exist_ok=True)
    for name in os.listdir(course_dir):
        src = os.path.join(course_dir, name)
        dst = os.path.join(data_dir, name)
        if not os.path.isfile(src):
            continue
        if not os.path.exists(dst) or os.path.getsize(src) != os.path.getsize(dst):
            shutil.copyfile(src, dst)


def ensure_inputs(source=ARCHIVE, build_dir=None, data_dir=None):
    """Extract the PEF, resource fork and course files if not already present."""
    build_dir = build_dir or BUILD
    pef_file = os.path.join(build_dir, "GopherGolf.pef")
    rsrc_file = os.path.join(build_dir, "GopherGolf.rsrc")
    course_dir = os.path.join(build_dir, "courses")
    if not (os.path.exists(pef_file) and os.path.exists(rsrc_file) and os.path.isdir(course_dir)):
        if not os.path.exists(source):
            sys.exit(f"source archive not found: {source}\n\n{MISSING_SOURCE}")
        from extract import extract_archive
        pef_bytes, rsrc_bytes, courses = extract_archive(source)
        os.makedirs(build_dir, exist_ok=True)
        with open(pef_file, "wb") as f:
            f.write(pef_bytes)
        with open(rsrc_file, "wb") as f:
            f.write(rsrc_bytes)
        os.makedirs(course_dir, exist_ok=True)
        for name, data in courses.items():
            with open(os.path.join(course_dir, name), "wb") as f:
                f.write(data)
    copy_courses(course_dir, data_dir)


def write_rsrc_asm():
    rsrc_abs = os.path.abspath(RSRC).replace("\\", "/")
    text = f""".section .rdata,"dr"
.global rt_rsrc_fork
.global rt_rsrc_fork_end
.balign 16
rt_rsrc_fork:
.incbin "{rsrc_abs}"
rt_rsrc_fork_end:
"""
    with open(os.path.join(GEN, "rsrcfork.S"), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def build(clean=False, extra_objs=(), exe=EXE, main_src=None, source=ARCHIVE):
    gcc = find_gcc()
    if clean and os.path.isdir(BUILD):
        for sub in (GEN, OBJ):
            shutil.rmtree(sub, ignore_errors=True)
        for f in (PEF_FILE, RSRC):
            if os.path.exists(f):
                os.remove(f)
    os.makedirs(OBJ, exist_ok=True)
    ensure_inputs(source)
    with open(PEF_FILE, "rb") as f:
        pef_bytes = f.read()
    from main import generate
    generate(pef_bytes, GEN, BUILD)
    write_rsrc_asm()

    headers = [os.path.join(RUNTIME, f) for f in os.listdir(RUNTIME) if f.endswith(".h")]
    headers += [os.path.join(GEN, f) for f in os.listdir(GEN) if f.endswith(".h")]
    headers.append(RSRC)
    jobs = []
    for f in sorted(os.listdir(RUNTIME)):
        if f.endswith(".c") and (main_src is None or f != "main.c"):
            jobs.append((os.path.join(RUNTIME, f), os.path.join(OBJ, "rt_" + f[:-2] + ".o"), RUNTIME_FLAGS, headers))
    for f in sorted(os.listdir(GEN)):
        if f.endswith(".c") or f.endswith(".S"):
            jobs.append((os.path.join(GEN, f), os.path.join(OBJ, "gen_" + os.path.splitext(f)[0] + ".o"), GEN_FLAGS, headers))
    if main_src:
        jobs.append((main_src, os.path.join(OBJ, "main_" + os.path.basename(main_src)[:-2] + ".o"), RUNTIME_FLAGS, headers))
    errors = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        for err in ex.map(lambda j: compile_one(gcc, *j), jobs):
            if err:
                errors.append(err)
    if errors:
        print("\n".join(errors))
        sys.exit("compile failed")
    objs = [j[1] for j in jobs] + list(extra_objs)
    gui = ["-mwindows"] if main_src is None else []
    r = subprocess.run([gcc, "-o", exe] + objs + LIBS + gui, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        sys.exit("link failed")
    return exe


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--clean", action="store_true", help="rebuild everything, not just what changed")
    ap.add_argument("--source", default=ARCHIVE, help="the original StuffIt archive")
    a = ap.parse_args()
    print("built", build(clean=a.clean, source=a.source))
