# GopherGolf for Windows (Centris)

GopherGolf 3.11 (Bob Mancarella's classic 1990s Macintosh shareware golf game) is translated ahead
of time from PowerPC into C and linked with a reimplementation of the classic Mac OS Toolbox on
top of Win32. No emulator runs at play time: every PowerPC function in the original application
became a C function.

The recompiler and Toolbox runtime are [Centris](https://github.com/alondero/centris), a generic
static recompiler for classic Macintosh programs (68k and PowerPC). This repository keeps only what
is specific to GopherGolf: its `game.toml` configuration, `hooks.c`, tests and documentation.
Centris is included as a git submodule at `centris/`, pinned to the version this project is tested
against.

## Playing

    gophergolf.exe [--scale N] [--data-dir DIR] [--screen WxH]

- Each Mac window is a native Windows window whose client area shows that window's own pixels,
  scaled by `--scale` (default 2). The main window carries the game's native menu bar; dialogs and
  panels are owned pop-up/tool windows.
- Courses are extracted from the archive into `GopherGolfData/courses` next to the executable (or
  under `--data-dir`). Preferences and leader-board data (`xg`) are written in that same folder.
  Default save files are named `GopherGolf.save`.
- In windowed mode Open/Save use the normal Windows file dialogs. `--headless` with `--script`
  picks the first extracted course automatically for repeatable tests.
- The game is the original shareware/demo build: unregistered play allows the first three holes,
  shows the Order Form and registration dialogs, and disables saving games/course changes. Both
  the title and Order Form screens can be clicked through as on the Mac.
- Default Mac controls are shown in **Game > Controls...** (click a key field to rebind it):
  `D`/`G` turn 90 degrees, `X`/`B` turn quickly, `C`/`V` turn slowly, `F` flips 180 degrees,
  `S` shows slopes, and Space (or Down) swings. The Command key is **Ctrl** for menu shortcuts.
- The Gopher animation speed is under **Game > Gopher...**, sound/player/color options under
  **Game > Preferences...**, and the course editor opens from **File > Edit Course** (in the
  unregistered demo you can try the editor but cannot save).

Developer options: `--headless` (no window; deterministic virtual time), `--screen WxH`,
`--data-dir DIR`, `--trace-traps` / `--trace-all` (log Toolbox calls to stderr), `--list-traps`,
`--script FILE` (script commands: `wait TICKS`, `type TEXT`, `key NAME`, `keydown NAME`,
`keyup NAME`, `cmd X`, `click X Y`, `mousedown X Y`, `mousemove X Y`, `mouseup`,
`menu MENUID ITEM`, `close TITLE`, `resize TITLE W H`, `dumpwindows FILE`,
`screenshot FILE.bmp`, `quit`).

## Bring your own game files

This repository does not contain GopherGolf. The game is shareware and is not committed here; the
build needs your own copy of the original GopherGolf 3.11 StuffIt archive:

- `GopherGolf_3.11.sit` in the repository root (the default), or
- a path named in `game.local.toml` (git-ignored):

      [source]
      archive = "D:/mac/GopherGolf_3.11.sit"

- or another copy passed to the build with `--source PATH_TO_ARCHIVE`.

The archive contains the PEF application, AppleDouble resource fork, course documents and docs.
Centris extracts them into `build/` and copies the courses into `GopherGolfData/courses`. Game
files, `game.local.toml` and generated build output are ignored by Git.

## Getting started

Needs Windows, Python 3.11 or later, and MinGW-w64 gcc (a free C compiler; found on `PATH`,
through the `CC` environment variable, or at `C:\ProgramData\mingw64\mingw64\bin`). Run builds and
tests from PowerShell: gcc fails silently when started from Git Bash.

```powershell
git clone --recurse-submodules https://github.com/alondero/gophergolf
cd gophergolf
python -m venv .venv
.venv\Scripts\python -m pip install -e centris -r requirements.txt
```

If the submodule was not cloned with `--recurse-submodules`, run
`git submodule update --init` first. The editable install points at this checkout's `centris/`
submodule, so the runtime is compiled from the pinned commit.

## Building

The build extracts the archive, recompiles the PowerPC code to C, and compiles and links it with
Centris's Toolbox runtime:

    .venv\Scripts\python -m centris build .

Useful options:

    .venv\Scripts\python -m centris build . --clean
    .venv\Scripts\python -m centris build . --source D:\mac\GopherGolf_3.11.sit

The result is `gophergolf.exe` (a Windows GUI executable) in the repository root, with the course
documents copied to `GopherGolfData/courses`. Centris downloads The Unarchiver's command-line
tools for StuffIt archives on first use if they are not already cached in `centris/tools/unar`
(checked against a SHA-256 checksum).

## Testing

    .venv\Scripts\python -m unittest discover -s tests -p test_game.py -v

The 16 tests in `tests/test_game.py` cover:

- PowerPC recompiler checks: PEF analysis counts and all code decodes, import slots and glue,
  representative field decoding, functions covering the code section, agreement with capstone,
  and every imported Toolbox call implemented.
- Archive extraction: the PowerPC PEF application, resource fork and course documents.
- The C runtime unit suite in `tests/unit_main.c`, linked with the game's generated code and
  resources.
- Scripted headless runs of the real game: startup/title/Order Form/main window rendering; opening
  and playing a course (course dialog and PICT rendering, swing and Reset); persistent Preferences
  and Controls edits; auxiliary dialogs (Gopher, Par, Max Strokes, Leader Board, Order Form); and
  the shareware course editor/PICT v1 icon palette.
- A windowed run that checks the native main window and menu bar, and a check that the executable
  is built for the Windows GUI subsystem.

Headless runs use virtual time, so screenshots are reproducible. Windowed tests use the real
desktop and expect a focusable window.

## Centris updates

Every day the "Update centris" workflow looks for a newer Centris that passed its own checks. It builds and tests the game with
it, and commits it to `main` if everything works. If not, the game keeps its version and an issue links to the failed run. It can
also be started by hand under Actions. Players get the update with the next release.

## Releases

The [releases page](https://github.com/alondero/gophergolf/releases) has ready-made builds for Windows and Android. They leave out the
original's pictures, sounds, text and other data, so you need your own copy of `GopherGolf_3.11.sit`:

1. Unpack the download.
2. Put `GopherGolf_3.11.sit` in its folder, still packed.
3. Start the game. The first start reads your copy, which can take a minute.

On Android (5.0 or later, 64-bit ARM), install the `.apk` instead. It asks for `GopherGolf_3.11.sit` when it first starts. Its icon is the
original's, the only picture from it that the app holds.

v0.0.1 predates these builds and holds only source code.

Maintainers publish a release with *Actions > Release > Run workflow*, which asks for a version tag such as `v1.0.0`. The
workflow builds and tests the game, checks that none of the original's data is in the executable, and checks that the
download plays like the ordinary build once completed. It takes the original from a private repository, which needs the
first two of these settings under *Settings > Secrets and variables > Actions*:

- the variable `ORIGINALS_REPO`: the private repository with `GopherGolf_3.11.sit` in its root, as `owner/name`;
- the secret `ORIGINALS_PAT`: a fine-grained token that can only read the contents of that repository;
- the secret `ANDROID_KEYSTORE`: the key that signs the Android app, as a keystore file in base64;
- the secret `ANDROID_KEYSTORE_PASSWORD`: its password.

Make the keystore once and keep a copy of it: Android installs an update only if it has the same key.

```sh
keytool -genkeypair -keystore release.keystore -storetype PKCS12 -alias release -keyalg RSA -keysize 4096 -validity 20000 -dname "CN=release"
base64 -w0 release.keystore
```

**Do not share the result of an ordinary `centris build`: it contains the original's data.** To make a build you can
share, run `python -m centris package . v1.0.0` (needs `pip install pyinstaller`).

## Layout

| Path | Contents |
| --- | --- |
| `centris/` | Git submodule: the generic static recompiler and Toolbox runtime |
| `game.toml` | GopherGolf's Centris project settings: name, data folder, course files, window settings and hooks |
| `hooks.c` | GopherGolf-specific runtime policy: headless Open Course choice and windowed presentation |
| `tests/test_game.py` | Python test suite: recompiler checks, extraction, runtime unit suite and scripted game runs |
| `tests/unit_main.c` | C unit tests of the PowerPC runtime helpers, QuickDraw/PICT and regions |
| `requirements.txt` | Python test dependency (`capstone`) |

## Working in worktrees

- Worktrees are managed with Buildmesh (default location: `.worktrees/<name>` inside this
  checkout, ignored by Git) or with plain `git worktree add`.
- `.worktreeinclude` lists the local-only inputs a fresh checkout cannot provide:
  `GopherGolf_3.11.sit`, `game.local.toml` and `CLAUDE.local.md`.
  Buildmesh copies each listed file or directory from the main checkout into a new worktree
  (missing entries are skipped). Plain `git worktree add` does not copy them: copy them yourself,
  or build with `--source <path-to-main-checkout-archive>`.
- Each new worktree creates its own virtual environment and installs this worktree's submodule
  (an editable install in another checkout points at that checkout's `centris/`):

      git submodule update --init
      python -m venv .venv
      .venv\Scripts\python -m pip install -e centris -r requirements.txt

- Everything derived regenerates per worktree: `build/` (extracted PEF/resource fork, generated
  C, objects, test screenshots), `gophergolf.exe` and `GopherGolfData/` (courses copied from
  the archive at build time; preferences and the `xg` leader-board file stay in that worktree).
  Parallel worktrees therefore never share build output or save data.
- `.gitattributes` pins LF line endings (CRLF for batch/PowerShell scripts) so parallel
  checkouts on Windows do not produce phantom diffs.

## Licence

The code in this repository is released under the MIT licence; see [LICENSE](LICENSE). The licence does not cover
GopherGolf itself, which belongs to its owners and is not included. This project is not affiliated with or
endorsed by them or by Apple Inc.
