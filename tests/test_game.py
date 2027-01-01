"""GopherGolf: recompiler checks and scripted runs of the real game.

    python -m unittest discover -s tests -p test_game.py -v    (from the repository root)
"""
import os
import struct
import subprocess
import unittest

from centris.ppc.decode import decode
from centris.testing import (
    Harness,
    PpcRecompilerChecks,
    crop,
    pixel_counts,
    read_window_dump,
)

H = Harness(__file__)
ROOT = H.root
EXE = H.exe
TEST_BUILD = os.path.join(H.build_dir, "test_runs")

# Shared scripted path through the startup screens into the names dialog and a course.
PRELUDE = [
    "wait 750",        # title screen: its progress bar runs for about 700 ticks
    "mousedown 320 300", "wait 5", "mouseup", "wait 5",  # click title screen
    "click 364 429",   # Order Form Cancel
    "wait 50",
]
OPEN_COURSE = PRELUDE + ["cmd o", "wait 800"]
PRACTICE = OPEN_COURSE + ["click 312 303", "wait 400"]


def fresh_dir(name):
    """A new data folder for one test, with the game's course files installed."""
    from centris import extract
    path = H.fresh_dir(os.path.join("test_runs", name))
    extract.copy_data_files(H.game, path)
    return path


def run_script(name, lines, timeout=45, data_dir=None, **kw):
    os.makedirs(TEST_BUILD, exist_ok=True)
    return H.run_script(os.path.join("test_runs", name + ".txt"), lines, timeout=timeout, data_dir=data_dir, **kw)


def shot_path(name):
    os.makedirs(TEST_BUILD, exist_ok=True)
    return os.path.join(TEST_BUILD, name + ".bmp")


class RecompilerTest(PpcRecompilerChecks, unittest.TestCase):
    H = H

    def test_pef_analysis_counts(self):
        an = self.an
        self.assertEqual(len(an.functions), 423)
        self.assertEqual(len(an.import_names), 256)
        self.assertEqual(len(an.switches), 18)
        self.assertEqual(an.tvector_stub, 0x3C434)
        self.assertEqual(an.toc_offset, 0xDCC)
        self.assertEqual(sum(len(f["insns"]) for f in an.functions), 60173)
        errors = []
        for f in an.functions:
            if any(addr in an.insns for addr in range(f["insns"][-1].addr + 4, f["end"], 4)):
                errors.append(hex(f["entry"]))
            for ins in f["insns"]:
                word = struct.unpack(">I", an.code[ins.addr:ins.addr + 4])[0]
                if decode(ins.addr, word).op != ins.op:
                    errors.append(f"{ins.addr:x}: unstable decode")
        self.assertEqual(errors[:20], [])

    def test_import_slots_come_from_the_relocations(self):
        base = self.an.layout.DATA_BASE
        self.assertEqual(len(self.an.import_slots), 256)
        self.assertEqual(sorted(self.an.import_slots.values()), list(range(256)))
        self.assertTrue(all(base <= slot < base + len(self.an.data) for slot in self.an.import_slots))
        self.assertEqual(len(self.an.glue), 256)

    def test_field_decoding_of_representative_words(self):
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


class ExtractionTest(unittest.TestCase):
    def test_application_and_courses_are_extracted(self):
        rsrc_path, data_path = H.require_source()
        with open(data_path, "rb") as f:
            self.assertTrue(f.read(12).startswith(b"Joy!peffpwpc"))
        self.assertGreater(os.path.getsize(rsrc_path), 100000)
        courses = os.listdir(os.path.join(H.build_dir, "files", "courses"))
        self.assertIn("Course 1(9_)", courses)
        self.assertGreaterEqual(len(courses), 5)


class RuntimeUnitTest(unittest.TestCase):
    """C tests of the runtime, linked with this game's recompiled code and resources."""

    @classmethod
    def setUpClass(cls):
        cls.exe = H.build_unit(os.path.join(ROOT, "tests", "unit_main.c"))

    def test_unit_suite(self):
        r = subprocess.run([self.exe], check=False, capture_output=True, text=True, timeout=60, cwd=ROOT)
        self.assertEqual(r.returncode, 0, r.stderr[-3000:])
        self.assertRegex(r.stderr, r"\d+ checks, 0 failures", "the suite stopped before its summary")


class GameTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        H.build()

    def assert_no_errors(self, r):
        self.assertEqual(r.returncode, 0, r.stderr[-3000:])
        self.assertNotIn("FATAL", r.stderr)
        self.assertNotIn("warning:", r.stderr)

    def test_startup_reaches_title_and_order_form_without_colour_prompt_click(self):
        title = shot_path("startup_no_colour_prompt_title")
        order = shot_path("startup_no_colour_prompt_order")
        r = run_script("startup_no_colour_prompt", [
            "wait 750", f"screenshot {title}",
            "mousedown 320 300", "wait 5", "mouseup", "wait 80", f"screenshot {order}", "quit",
        ], data_dir=fresh_dir("startup_no_colour_prompt"))
        self.assert_no_errors(r)
        title_counts = pixel_counts(title)
        self.assertGreater(title_counts.get(0x8484FF, 0), 10000)
        self.assertGreater(title_counts.get(0x3939FF, 0), 5000)
        order_counts = pixel_counts(order)
        self.assertGreater(order_counts.get(0xFFFFFF, 0), 100000)
        self.assertGreater(order_counts.get(0x00188429, 0) + order_counts.get(0x66CCFF, 0), 10000)

    def test_startup_title_order_form_and_main_window(self):
        title = shot_path("title")
        order = shot_path("order")
        main = shot_path("main")
        r = run_script("flow", [
            "wait 750", f"screenshot {title}",
            "mousedown 320 300", "wait 5", "mouseup", "wait 80", f"screenshot {order}",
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
            "click 312 303", "wait 400", f"screenshot {game0}",
            "keydown space", "wait 240", "keyup space", "wait 2000", f"screenshot {game1}",
            "menu 132 1", "wait 800", f"screenshot {game2}", "quit",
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
            "menu 132 3", "wait 240", f"screenshot {before}",
            "click 253 205", "wait 80", "screenshot build/test_runs/pref_toggled.bmp",
            "click 366 332", "wait 320", "menu 132 3", "wait 240", f"screenshot {after}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        box = (245, 196, 265, 214)
        self.assertNotEqual(crop(before, *box), crop(after, *box))
        self.assertTrue(os.path.exists(os.path.join(data, "xg")))
        # A second process sees the saved preference.
        r = run_script("prefs2", PRACTICE + [
            "menu 132 3", "wait 240", f"screenshot {reopened}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        self.assertEqual(crop(after, *box), crop(reopened, *box))

    def test_control_key_edit_persists(self):
        data = fresh_dir("controls")
        before = shot_path("ctl_before")
        edited = shot_path("ctl_edited")
        reopened = shot_path("ctl_reopened")
        r = run_script("controls1", PRACTICE + [
            "menu 132 4", "wait 240", f"screenshot {before}",
            "click 318 163", "wait 160", "screenshot build/test_runs/ctl_focus.bmp",
            "key w", "wait 160", f"screenshot {edited}",
            "click 392 378", "wait 320", "menu 132 4", "wait 240", f"screenshot {reopened}", "quit",
        ], data_dir=data)
        self.assert_no_errors(r)
        field = (285, 145, 360, 180)
        self.assertNotEqual(crop(before, *field), crop(edited, *field))
        self.assertEqual(crop(edited, *field), crop(reopened, *field))

    def test_auxiliary_dialogs_and_editor_render(self):
        cases = {
            "gopher": ["menu 132 5", "wait 240"],
            "par": ["menu 133 3", "wait 240"],
            "maxstrokes": ["menu 133 1", "wait 240"],
            "leaderboard": ["menu 132 7", "wait 240"],
            "order": ["menu 132 11", "wait 240"],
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
            "menu 129 7", "wait 240", "click 424 304", "wait 480", "click 314 304", "wait 960",
            "menu 134 1", "wait 240", f"screenshot {ed}", "quit",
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
        with open(EXE, "rb") as f:
            pe = f.read(4096)
        header = struct.unpack_from("<I", pe, 0x3C)[0]
        subsystem = struct.unpack_from("<H", pe, header + 0x5C)[0]
        self.assertEqual(subsystem, 2, "gophergolf.exe is a console program, not a Windows GUI one")


if __name__ == "__main__":
    unittest.main()
