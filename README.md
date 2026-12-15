# GopherGolf for Windows (static recompilation)

`gophergolf.exe` is GopherGolf 3.11 (Bob Mancarella's classic 1990s Macintosh shareware golf game)
translated ahead of time into C and linked with a small reimplementation of the classic Mac OS
Toolbox on top of Win32. No emulator runs at play time: every PowerPC function in the original
application became a C function.

Unlike MacRogue, GopherGolf's application data fork is a PowerPC PEF (`Joy!peffpwpc`), so this
project includes a PowerPC PEF parser/decoder and a static PowerPC-to-C recompiler (`recomp/`)
alongside the Toolbox runtime adapted from MacRogue (`runtime/`).

## Playing

    gophergolf.exe [--scale N] [--data-dir DIR] [--screen WxH]

- Each Mac window is a native Windows window whose client area shows that window's own pixels,
  scaled by `--scale` (default 2). The main window carries the game's native menu bar; dialogs and
  panels are owned pop-up/tool windows.
- Courses are extracted from the archive into `GopherGolfData/courses` next to the executable (or
  under `--data-dir`). Preferences and leader-board data (`xg`) are written in that same folder.
- In windowed mode Open/Save use the normal Windows file dialogs. `--headless` with `--script`
  picks the first extracted course automatically for repeatable tests.
- The game is the original shareware/demo build: unregistered play allows the first three holes,
  shows the Order Form and registration dialogs, and disables saving games/course changes. Both
  the "requires 8-bit color" dialog and the title/Order Form screens can be clicked through as on
  the Mac.
- Default Mac controls are shown in **Game > Controls...** (click a key field to rebind it):
  `D`/`G` turn 90 degrees, `X`/`B` turn quickly, `C`/`V` turn slowly, `F` flips 180 degrees,
  `S` shows slopes, and Space (or Down) swings. The Command key is **Ctrl** for menu shortcuts.
- The Gopher animation speed is under **Game > Gopher...**, sound/player/color options under
  **Game > Preferences...**, and the course editor opens from **File > Edit Course** (in the
  unregistered demo you can try the editor but cannot save).

## Bring your own game files

This repository does not contain GopherGolf. The game is shareware and is not committed here; the
build needs your own copy of the original GopherGolf 3.11 StuffIt archive:

- `GopherGolf_3.11.sit` in the project folder (the default), or
- another copy passed with `python build.py --source PATH_TO_ARCHIVE`.

The archive contains the PEF application, AppleDouble resource fork, course documents and docs.
The build extracts them to `build/` and copies the courses into `GopherGolfData/courses`. Game
files and generated build output are deliberately ignored by Git.

## Working in worktrees

- Worktrees are managed with Buildmesh (default location: `.worktrees/<name>` inside this
  checkout, ignored by Git) or with plain `git worktree add`.
- `.worktreeinclude` lists the local-only inputs a fresh checkout cannot provide:
  `GopherGolf_3.11.sit`, `.venv`, `tools/unar` and `CLAUDE.local.md`. Buildmesh copies each
  listed file or directory from the main checkout into a new worktree (missing entries are
  skipped). Plain `git worktree add` does not copy them: copy them yourself, or build with
  `python build.py --source <path-to-main-checkout-archive>`.
- Everything derived regenerates per worktree: `build/` (extracted PEF/resource fork, generated
  C, objects, test screenshots), `gophergolf.exe` and `GopherGolfData/` (courses copied from
  the archive at build time; preferences and the `xg` leader-board file stay in that worktree).
  Parallel worktrees therefore never share build output or save data.
- `.gitattributes` pins LF line endings (CRLF for batch/PowerShell scripts) so parallel
  checkouts on Windows do not produce phantom diffs.

## Building

Needs Python 3.10+ and MinGW-w64 gcc (found on `PATH`, through `CC`, or at
`C:\ProgramData\mingw64\mingw64\bin`). The build itself uses only the Python standard library;
the tests additionally use `capstone` (`pip install -r requirements.txt`).

    python build.py            # incremental build
    python build.py --clean    # rebuild everything from the archive

If `tools/unar/unar.exe` is missing, `tools/fetch_unar.py` downloads The Unarchiver's command-line
tools and verifies their SHA-256 checksum (StuffIt compression needs `unar`).

The build:

1. Unpacks the StuffIt archive with `unar`, reads the AppleDouble resource fork and extracts the
   PowerPC PEF code fork plus the course documents.
2. Parses the PEF container (sections, pattern-expanded data, loader imports/relocations), decodes
   all 60,173 PowerPC instructions, finds 423 functions, 18 switch tables, 256 import glue stubs and
   the generic TVector call stub, and emits one C function per PowerPC function.
3. Compiles the generated C with `runtime/` (PPC CPU state, import dispatch, QuickDraw incl.
   PICT v1/v2, Window/Menu/Control/Dialog/TextEdit/List/Sound/File managers, Time/Event Manager,
   memory/resources) and links `gophergolf.exe` as a Windows GUI executable.
4. Copies the extracted courses into `GopherGolfData/courses`.

## Testing

    python -m unittest discover -s tests -v

- `tests/test_all.py` checks the PEF analysis/function/import counts, verifies all code decodes
  and cross-checks decodable instructions against capstone, verifies every import has a runtime
  dispatch case, tests archive extraction and course copying, and runs scripted headless and
  windowed game tests.
- Headless runs cover startup/title/Order Form/main window rendering, opening and playing a
  course (PICT separator/dialog rendering, swing scoring and Reset), persistent Preferences and
  Controls edits, auxiliary dialogs (Gopher, Par, Max Strokes, Leader Board, Order Form) and the
  shareware course editor/PICT v1 icon palette. They assert no fatal errors and no unsupported
  graphics warnings.
- A windowed run checks the native main window and menu bar, and another checks that the
  executable is built for the Windows GUI subsystem.
- `tests/unit_main.c` links against the full runtime and generated code to test PPC arithmetic
  helpers, QuickDraw region operations, resource loading, PICT v1/v2 rendering (including the
  PICT 131 patterned separator line and PICT 802 bitmap sheet), number conversion and Gestalt.

Developer options: `--headless` (no window; deterministic virtual time), `--screen WxH`,
`--data-dir DIR`, `--trace-traps` / `--trace-all` (log Toolbox calls to stderr),
`--script FILE` (script commands: `wait TICKS`, `type TEXT`, `key NAME`, `keydown NAME`,
`keyup NAME`, `cmd X`, `click X Y`, `mousedown X Y`, `mousemove X Y`, `mouseup`,
`menu MENUID ITEM`, `close TITLE`, `resize TITLE W H`, `dumpwindows FILE`,
`screenshot FILE.bmp`, `quit`).

## Layout

| Path | Contents |
| --- | --- |
| `recomp/` | StuffIt extraction, PEF loader/relocations, PowerPC decoder, function/switch/glue analysis, C emitter, layout constants |
| `runtime/ppc.h`, `core.c` | PowerPC CPU state, PPC-to-Toolbox import dispatch, TVector/ProcPtr callbacks, startup |
| `runtime/ppc_traps.c`, `ppc_custom.c` | Wrappers mapping all 256 imported Toolbox/MathLib symbols to shared trap implementations or PPC-specific helpers |
| `runtime/qd*.c`, `wm.c`, `menu.c`, `control.c`, `dialog.c`, `te.c`, `list.c` | QuickDraw (1/32bpp, PICT v1/v2, patterns, regions, text), Window, Menu, Control, Dialog, TextEdit and List Managers |
| `runtime/event.c`, `sound.c`, `file.c`, `misc.c`, `mm.c`, `rsrc.c`, `sane.c` | Events, Sound Manager, File Manager + CustomGetFile/PutFile, Time Manager, Desk Manager, memory/resources, SANE floating point |
| `runtime/plat_win32.c` | Native windows, menu bar, input, clipboard, file dialogs, timing, screenshots and script runner |
| `tests/` | Python test suite and C runtime unit tests |
| `tools/` | `fetch_unar.py` (downloads/caches Unarchiver tools) |
