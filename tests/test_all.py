"""Test suite: PPC decoder/PEF checks, runtime unit tests and headless/windowed game runs.

    python -m unittest discover -s tests -v
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "recomp"))

import build  # noqa: E402

def read_file(path, mode="rb"):
    with open(path, mode) as f:
        return f.read()

PEF_FILE = os.path.join(ROOT, "build", "GopherGolf.pef")
RSRC = os.path.join(ROOT, "build", "GopherGolf.rsrc")
EXE = os.path.join(ROOT, "gophergolf.exe")
UNIT_EXE = os.path.join(ROOT, "build", "unit_tests.exe")
TEST_BUILD = os.path.join(ROOT, "build", "test_runs")

# Shared scripted path through the startup screens into the names dialog and a course.
PRELUDE = [
    "wait 5",          # startup dialogs
    "click 424 303",   # initial color-depth dialog OK
    "wait 250",        # title screen
    "mousedown 320 300", "wait 5", "mouseup", "wait 5",  # click title screen
    "click 364 429",   # Order Form Cancel
    "wait 50",
]
OPEN_COURSE = PRELUDE + ["cmd o", "wait 100"]
PRACTICE = OPEN_COURSE + ["click 312 303", "wait 50"]


def fresh_dir(name):
    path = os.path.join(TEST_BUILD, name)
    shutil.rmtree(path, ignore_errors=True)
    os.makedirs(path)
    return path


def script_path(name):
    os.makedirs(TEST_BUILD, exist_ok=True)
    return os.path.join(TEST_BUILD, name + ".txt")


def run_script(name, lines, timeout=45, data_dir=None, headless=True, extra_args=()):
    path = script_path(name)
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    args = [EXE] + (["--headless"] if headless else [])
    args += ["--script", path]
    if data_dir:
        os.makedirs(data_dir, exist_ok=True)
        args += ["--data-dir", data_dir]
    args += list(extra_args)
    return subprocess.run(args, capture_output=True, text=True, timeout=timeout, cwd=ROOT)


def shot_path(name):
    os.makedirs(TEST_BUILD, exist_ok=True)
    return os.path.join(TEST_BUILD, name + ".bmp")


def read_bmp(path):
    with open(path, "rb") as f:
        data = f.read()
    off = struct.unpack_from("<I", data, 10)[0]
    w, h = struct.unpack_from("<ii", data, 18)
    return w, abs(h), data[off:]


def pixel_counts(path, left=0, top=0, right=None, bottom=None):
    """Colour histogram (as 0xRRGGBB) of a screen rectangle of a 24-bit bottom-up screenshot."""
    w, h, px = read_bmp(path)
    if right is None:
        right = w
    if bottom is None:
        bottom = h
    stride = (w * 3 + 3) & ~3
    counts = {}
    for y in range(top, bottom):
        row = (h - 1 - y) * stride
        for x in range(left, right):
            b, g, r = px[row + x * 3:row + x * 3 + 3]
            c = (r << 16) | (g << 8) | b
            counts[c] = counts.get(c, 0) + 1
    return counts


def crop(path, left, top, right, bottom):
    """The pixels of a screen rectangle, row by row, for comparing screenshots."""
    w, h, px = read_bmp(path)
    stride = (w * 3 + 3) & ~3
    return b"".join(px[(h - 1 - y) * stride + left * 3:(h - 1 - y) * stride + right * 3]
                    for y in range(top, bottom))


def read_window_dump(path):
    with open(path, encoding="utf-8") as f:
        return [dict(field.split("=", 1) for field in line.rstrip("\n").split("|"))
                for line in f if line.strip()]


class DecoderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build.ensure_inputs()

    def test_pef_analysis_counts_and_all_code_decodes(self):
        from analyze import Analysis
        from pef import PEF
        from ppc import decode
        pef = PEF(read_file(PEF_FILE))
        an = Analysis(pef)
        self.assertEqual(len(an.functions), 423)
        self.assertEqual(len(an.import_names), 256)
        self.assertEqual(len(an.switches), 18)
        self.assertEqual(an.tvector_stub, 0x3C434)
        insns = [i for f in an.functions for i in f["insns"]]
        self.assertEqual(len(insns), 60173)
        errors = []
        for f in an.functions:
            if f["insns"][-1].addr + 4 != f["end"]:
                errors.append(hex(f["entry"]))
            for ins in f["insns"]:
                if not ins.op:
                    errors.append(f"{ins.addr:x}: undecoded")
                word = struct.unpack(">I", an.code[ins.addr:ins.addr + 4])[0]
                if decode(ins.addr, word).op != ins.op:
                    errors.append(f"{ins.addr:x}: unstable decode")
        self.assertEqual(errors[:20], [])

    def test_capstone_agrees_on_decodable_code(self):
        import capstone
        from analyze import Analysis
        from ppc import decode
        from pef import PEF
        an = Analysis(PEF(read_file(PEF_FILE)))
        md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
        dis = list(md.disasm(an.code[:an.code_end], 0))
        # Capstone 5 stops at an FPU word the game's compiler emitted; our decoder handles
        # the whole code section. Every instruction capstone does decode must be in our map.
        self.assertGreater(len(dis), 10000)
        missing = [i.address for i in dis if i.address not in an.insns]
        self.assertEqual(missing[:10], [])
        self.assertTrue(all(i.size == 4 and i.mnemonic != "invalid" for i in dis))
        # Spot-check explicit field decoding for representative words.
        self.assertEqual(decode(0, 0x7C0802A6).op, "mflr")
        self.assertEqual(decode(0, 0x38600001).op, "addi")
        self.assertEqual(decode(0, 0x38600001).simm, 1)
        self.assertEqual(decode(0, 0x80810014).op, "lwz")
        self.assertEqual(decode(0, 0x80810014).rd, 4)
        self.assertEqual(decode(0, 0x48000010).op, "b")
        self.assertEqual(decode(0, 0x48000010).li, 0x10)
        self.assertEqual(decode(0, 0x4E800020).op, "bclr")
        self.assertEqual(decode(0, 0xFC020040).op, "fcmpo")
        self.assertEqual(decode(0, 0xFC200828).op, "fsub")

    def test_every_import_has_a_runtime_dispatch_case(self):
        from analyze import Analysis
        from pef import PEF
        an = Analysis(PEF(read_file(PEF_FILE)))
        src = read_file(os.path.join(ROOT, "runtime", "ppc_traps.c"), "r")
        missing = [f"{i}:{name}" for i, name in enumerate(an.import_names)
                   if f"case {i}:" not in src]
        self.assertEqual(missing, [])


class SupportTest(unittest.TestCase):
    def test_copy_courses_populates_data_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            courses = os.path.join(tmp, "build", "courses")
            data = os.path.join(tmp, "data", "courses")
            os.makedirs(courses)
            with open(os.path.join(courses, "Course 1(9_)"), "wb") as f:
                f.write(b"course-data")
            build.copy_courses(courses, data)
            with open(os.path.join(data, "Course 1(9_)"), "rb") as f:
                self.assertEqual(f.read(), b"course-data")

    def test_ensure_inputs_reuses_build_dir_and_copies_courses(self):
        with tempfile.TemporaryDirectory() as tmp:
            bdir = os.path.join(tmp, "build")
            os.makedirs(os.path.join(bdir, "courses"))
            for name in ("GopherGolf.pef", "GopherGolf.rsrc"):
                open(os.path.join(bdir, name), "wb").close()
            with open(os.path.join(bdir, "courses", "Course 2(9_)"), "wb") as f:
                f.write(b"abc")
            data = os.path.join(tmp, "data")
            build.ensure_inputs(source=os.path.join(tmp, "missing.sit"), build_dir=bdir, data_dir=data)
            self.assertTrue(os.path.exists(os.path.join(data, "Course 2(9_)")))

    def test_missing_archive_explains_what_to_provide(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(SystemExit) as cm:
                build.ensure_inputs(source=os.path.join(tmp, "nope.sit"), build_dir=os.path.join(tmp, "b"),
                                    data_dir=os.path.join(tmp, "d"))
            self.assertIn("GopherGolf_3.11.sit", str(cm.exception))
            self.assertIn("--source", str(cm.exception))

    def test_extract_archive_finds_pef_rsrc_and_courses(self):
        from extract import extract_archive
        pef, rsrc, courses = extract_archive(build.ARCHIVE)
        self.assertTrue(pef.startswith(b"Joy!peffpwpc"))
        self.assertTrue(rsrc[:4] != b"\x00\x05\x16\x07" and len(rsrc) > 100000)
        self.assertIn("Course 1(9_)", courses)
        self.assertGreaterEqual(len(courses), 5)


class RuntimeUnitTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build.build(exe=UNIT_EXE, main_src=os.path.join(ROOT, "tests", "unit_main.c"))

    def test_unit_suite(self):
        r = subprocess.run([UNIT_EXE], capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertRegex(r.stderr, r"\d+ checks, 0 failures", "the suite stopped before its summary")


class GameTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build.build()

    def assert_no_errors(self, r):
        self.assertEqual(r.returncode, 0, r.stderr[-3000:])
        self.assertNotIn("FATAL", r.stderr)
        self.assertNotIn("warning:", r.stderr)

    def test_startup_title_order_form_and_main_window(self):
        title = shot_path("title")
        order = shot_path("order")
        main = shot_path("main")
        r = run_script("flow", [
            "wait 5", "click 424 303", "wait 250", f"screenshot {title}",
            "mousedown 320 300", "wait 5", "mouseup", "wait 10", f"screenshot {order}",
            "click 364 429", "wait 50", f"screenshot {main}", "quit",
        ], data_dir=fresh_dir("flow"))
        self.assert_no_errors(r)
        # Title screen: PICT 700 rendered with its blue sky/logo palette.
        title_counts = pixel_counts(title)
        self.assertGreater(len(title_counts), 100)
        self.assertGreater(title_counts.get(0x8484FF, 0), 10000)
        self.assertGreater(title_counts.get(0x3939FF, 0), 5000)
        # Order form: large white panel and the blue phone banner.
        order_counts = pixel_counts(order)
        self.assertGreater(order_counts.get(0xFFFFFF, 0), 100000)
        self.assertGreater(order_counts.get(0x00188429, 0) + order_counts.get(0x66CCFF, 0), 10000)
        # Main window after cancelling the order form: green course and blue scorecard panel.
        main_counts = pixel_counts(main)
        self.assertGreater(main_counts.get(0x66CCFF, 0), 30000)
        self.assertGreater(sum(v for c, v in main_counts.items() if c < 0x303030), 30000)

    def test_open_course_render_dialog_pict_and_play_swing_reset(self):
        names = shot_path("names")
        game0 = shot_path("game0")
        game1 = shot_path("game1")
        game2 = shot_path("game2")
        r = run_script("play", OPEN_COURSE + [
            f"screenshot {names}",
            "click 312 303", "wait 50", f"screenshot {game0}",
            "keydown space", "wait 30", "keyup space", "wait 250", f"screenshot {game1}",
            "menu 132 1", "wait 100", f"screenshot {game2}", "quit",
        ], data_dir=fresh_dir("play"))
        self.assert_no_errors(r)
        # Course selection dialog has a white panel and visible label text.
        self.assertGreater(pixel_counts(names, 140, 120, 500, 340).get(0xFFFFFF, 0), 40000)
        # Course play window: scorecard light blue and green course texture.
        counts = pixel_counts(game0)
        self.assertGreater(counts.get(0x66CCFF, 0), 30000)
        self.assertGreater(counts.get(0x0004A10, 0), 30000)
        # The ball sprite has bright white pixels; the playing area itself has no white.
        ball_whites = sum(v for c, v in pixel_counts(game0, 0, 0, 455, 480).items()
                          if (c >> 16) > 180 and ((c >> 8) & 0xFF) > 180 and (c & 0xFF) > 180)
        self.assertGreater(ball_whites, 5)
        # Swinging changes the displayed score; Reset restores the initial score box.
        score_box = (480, 25, 520, 60)
        self.assertNotEqual(crop(game0, *score_box), crop(game1, *score_box))
        self.assertNotEqual(crop(game0, 0, 0, 480, 480), crop(game1, 0, 0, 480, 480))
        self.assertEqual(crop(game0, *score_box), crop(game2, *score_box))

    def test_preferences_toggle_persists_in_data_dir(self):
        data = fresh_dir("prefs")
        before = shot_path("pref_before")
        after = shot_path("pref_after")
        reopened = shot_path("pref_reopened")
        r = run_script("prefs1", PRACTICE + [
            "menu 132 3", "wait 30", f"screenshot {before}",
            "click 253 205", "wait 10", "screenshot build/test_runs/pref_toggled.bmp",
            "click 366 332", "wait 40", "menu 132 3", "wait 30", f"screenshot {after}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        box = (245, 196, 265, 214)
        self.assertNotEqual(crop(before, *box), crop(after, *box))
        self.assertTrue(os.path.exists(os.path.join(data, "xg")))
        # A second process sees the saved preference.
        r = run_script("prefs2", PRACTICE + [
            "menu 132 3", "wait 30", f"screenshot {reopened}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        self.assertEqual(crop(after, *box), crop(reopened, *box))

    def test_control_key_edit_persists(self):
        data = fresh_dir("controls")
        before = shot_path("ctl_before")
        edited = shot_path("ctl_edited")
        reopened = shot_path("ctl_reopened")
        r = run_script("controls1", PRACTICE + [
            "menu 132 4", "wait 30", f"screenshot {before}",
            "click 318 163", "wait 20", f"screenshot build/test_runs/ctl_focus.bmp",
            "key w", "wait 20", f"screenshot {edited}",
            "click 392 378", "wait 40", "menu 132 4", "wait 30", f"screenshot {reopened}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        field = (285, 145, 360, 180)
        self.assertNotEqual(crop(before, *field), crop(edited, *field))
        self.assertEqual(crop(edited, *field), crop(reopened, *field))

    def test_auxiliary_dialogs_and_editor_render(self):
        cases = {
            "gopher": ["menu 132 5", "wait 30"],
            "par": ["menu 133 3", "wait 30"],
            "maxstrokes": ["menu 133 1", "wait 30"],
            "leaderboard": ["menu 132 7", "wait 30"],
            "order": ["menu 132 11", "wait 30"],
        }
        for name, steps in cases.items():
            with self.subTest(dialog=name):
                shot = shot_path("dialog_" + name)
                r = run_script("dlg_" + name, PRACTICE + steps + [f"screenshot {shot}", "quit"],
                               data_dir=fresh_dir("dlg_" + name))
                self.assert_no_errors(r)
                self.assertGreater(pixel_counts(shot).get(0xFFFFFF, 0), 5000)

        # Enter the shareware course editor (two OK notices) and check the PICT v1 icon palette.
        ed = shot_path("editor")
        r = run_script("editor_flow", PRACTICE + [
            "menu 129 7", "wait 30", "click 424 304", "wait 60", "click 314 304", "wait 120",
            "menu 134 1", "wait 30", f"screenshot {ed}", "quit",
        ], data_dir=fresh_dir("editor"))
        self.assert_no_errors(r)
        palette = pixel_counts(ed, 480, 50, 600, 300)
        self.assertGreater(len(palette), 20)
        self.assertGreater(palette.get(0x66CCFF, 0) + palette.get(0x000000, 0), 2000)

    def test_windowed_mode_creates_native_window_and_menu_bar(self):
        dump = os.path.join(TEST_BUILD, "windows.txt")
        shot = shot_path("windowed")
        r = run_script("windowed", PRELUDE + [
            f"dumpwindows {dump}", f"screenshot {shot}", "quit",
        ], headless=False, timeout=30, data_dir=fresh_dir("windowed"), extra_args=("--screen", "640x480"))
        self.assert_no_errors(r)
        self.assertTrue(os.path.exists(dump))
        shown = {w["title"]: w for w in read_window_dump(dump) if w["visible"] == "1"}
        self.assertIn("GopherGolf", shown)
        main = shown["GopherGolf"]
        self.assertEqual(main["menu"].replace("&", ""), "File,Edit,Hole,Game,Help")
        # Native command ids carry (Mac menu id << 8) | item, so a click reaches the game
        # as the right menu choice (File is 129, Game is 132, the Apple menu is 128).
        popups = [[int(x) for x in p.split(",") if x] for p in main["menuids"].split(";")]
        self.assertEqual(popups[0][0], (129 << 8) | 1)
        self.assertIn((129 << 8) | 9, popups[0])    # File > Quit
        self.assertEqual(popups[3][0], (132 << 8) | 1)
        self.assertEqual(popups[4][0], (128 << 8) | 1)
        # The main window's close button is clickable, not greyed out.
        self.assertEqual(main["close"], "enabled")
        self.assertTrue(os.path.exists(shot))

    def test_executable_is_windows_gui_subsystem(self):
        pe = read_file(EXE)[:4096]
        header = struct.unpack_from("<I", pe, 0x3C)[0]
        subsystem = struct.unpack_from("<H", pe, header + 0x5C)[0]
        self.assertEqual(subsystem, 2, "gophergolf.exe is a console program, not a Windows GUI one")


if __name__ == "__main__":
    unittest.main()
