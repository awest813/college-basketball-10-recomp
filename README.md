# ncaabb10-recomp

Static recompilation of **NCAA Basketball 10 (Xbox 360, USA)** with [ReXGlue](https://github.com/rexglue/rexglue-sdk) 0.11.0,
targeting Windows and Linux. No game files or code generated from them are in this repository:
you supply your own disc.

The repository's own code is under the MIT license ([LICENSE](LICENSE)). That covers neither the
game nor code generated from it, nor the ReXGlue SDK and its libraries, which keep their own
licenses (the SDK patches in `patches/` are offered under the SDK's BSD 3-Clause license). See
[Credits](#credits) for the work this port builds on. Not affiliated with or endorsed by EA or
the NCAA.

Status (Windows, Direct3D 12 Xenos backend, patched SDK): a full Play Now game plays from tip-off
to the post-game menu in a Release build; menus, profile, saves and the in-game broadcast overlays
work. Linux builds and runs too (see Linux below).

## The game copy

Only this executable is supported (the analysis config is tied to it):

| Field | Value |
| --- | --- |
| Title ID | `454108C3` |
| Media ID | `78162526` |
| Version | `0.0.0.1` |
| `default.xex` SHA-256 | `3201c28392f73af9c969a740181996e954d3c894a7117eb81f8ff50362de79ef` |

The launcher sets the game up for you: start `ncaabb10.exe`, choose **Set up from disc image**
(the large button until the game is set up; **Set up again from a disc image** below it after) and
pick your `.iso`; it copies the game into `game/` next to the build's `user/` folder (6.2 GB, about a
minute on an SSD; the launcher shows the speed and time left), checks `default.xex` and enables
Play. Setup checks for that much free space before it copies anything (the old `game/` stays until
the new copy verifies, so a reinstall needs the space again). **Use an extracted folder** accepts a folder you extracted yourself
(the folder with `default.xex`, or the one above it). The copy goes into `game.partial` first and
replaces `game/` only once `default.xex` verifies, so Cancel (Esc, or B) leaves an existing setup
untouched. A damaged or altered image (a looping or oversized file list, file names a real disc
never has, a short read) stops the setup before anything is written, and if swapping in the new
copy fails (a file held open by another program), the old `game/` is put back. Files of your own
in `game/` that the disc does not have, such as the disc image itself if you keep it there, move
into the new copy instead of being deleted with the old one. Game folders with names in any
language work: the Windows exe runs with UTF-8 as its code page (Windows 10 1903 or later).

Building from source needs the disc extracted into `assets/` as well: code generation reads
`assets/default.xex`, and `run_win.cmd` plays from that folder:

```
python -I tools/xiso.py extract "NCAA Basketball 10 (USA).iso" assets
```

## Playing

| Key | Controller | Launcher | In game |
| --- | --- | --- | --- |
| Enter, Space | A | Press the highlighted button (Play to start with) | (game) |
| Arrows | D-pad, left stick | Move between buttons | (game) |
| Esc | | Quit (or cancel disc setup) | (game) |
| | B | Cancel disc setup | (game) |
| F1 | Guide, or hold Back and press Start | Options | Options |
| Esc | B or Start | Close Options | Close Options |
| F11, Alt+Enter | | Fullscreen | Fullscreen |
| F4 | | All SDK settings | All SDK settings |
| F7 | | | Achievements (also under My NCAA > EA Sports Extras) |

Any XInput, PlayStation, Switch Pro or other controller SDL knows works, and can be plugged in at
any time; the launcher names the connected ones, Options says which player each one is, and in
game a short notice says when one connects or disconnects or its battery runs low (10%). Each
controller is a player of its own (up to four); "All controllers are player 1" in Options makes
any of them player 1's. The launcher and Options name the buttons as the first controller labels
them (Cross and Circle on a PlayStation pad). In Options a controller moves with the D-pad, the
bottom face button (A, Cross) opens a list or toggles a box, the right one (B, Circle) backs out
of a list and then closes Options. On the keyboard the arrow keys move, Enter or Space chooses
and Esc closes, in game too. A button
that opens or closes Options never reaches the game. Windows' Game Bar also opens on the Xbox
button unless it is turned off in Windows settings; Back + Start avoids it. For a rare controller
SDL lacks, put the community `gamecontrollerdb.txt` next to the executable (or, when that folder
is read only, beside `ncaabb10_options.toml` in the user settings folder).

The keyboard is also player 1's controller, alongside any pad (Options, "Keyboard as controller"):

| Keys | Controller |
| --- | --- |
| Return, X | Start |
| Space, `;` | A |
| Backspace, `'` | B |
| L | X |
| P | Y |
| Tab, Z | Back |
| W A S D | Left stick |
| Arrows | Right stick |
| Shift + arrows | D-pad |
| 1, 3 | Left, right shoulder |
| Q, E | Left, right trigger |
| F, K | Left, right stick press |

Options (F1) has:
- **Display:** fullscreen, aspect ratio, render resolution, anti-aliasing (FXAA), sharpening, and
  a frame rate counter for the top right corner.
- **Graphics:** the graphics card (when the computer has more than one), texture filtering, vsync,
  steady 60 Hz pacing, render path.
- **Audio:** volume, mute.
- **Controls:** which controller is which player, keyboard as controller, vibration (**Test**
  rumbles every controller), all controllers as player 1, and stick deadzones. Under **Keyboard
  controls**, each pad input's key: **Change**, then press the new key (hold Esc to cancel);
  **Reset all keys** goes back to the table above.
- **Profile:** the player name the game shows on its menus and save screens (patched SDK).
- At the bottom: **Restart now** when a change waits for a restart, **Reset all...** (every
  option back to its default, keeping the game folder and player name, then a restart) and, in
  game, **Quit game...**. In game, restarting and quitting ask first, since progress since the
  last save is lost; a restart goes straight back into the game.

The game keeps running behind Options, so pause it first (Start). Changes apply at once and are
saved to `ncaabb10_options.toml` beside the executable. Settings marked * apply after a restart:
Options shows the new choice and lists them under "Restart to apply". The options file wins over
the same setting in `ncaabb10.toml`, which F4's "Save to config" writes; `REX_*` environment
variables and the command line win over both.

Untick "Show this launcher at startup" to go straight to the game; hold Shift while starting to
see the launcher again. From 1080p up (a window at least 1000 pixels tall) the launcher and
Options scale up in whole steps, 2x at 1080p and 1440p and 4x at 4K, so they stay readable from a
couch; Options scrolls its sections when they don't fit, with its buttons always in view. The mouse cursor hides after 3
seconds without moving.

On a computer with two graphics cards (most gaming laptops) the game renders on the faster one,
the dedicated card, where the SDK alone would take the first one the system lists, usually the
one built into the processor. Options, Graphics card, picks another; the choice is kept by the
card's name, and a card that is gone or cannot run Direct3D 12 falls back to the fastest. The log
lists the cards at startup. `--gpu.d3d12.adapter=<n>` (Windows) or `--gpu.vulkan.device=<n>`
(Linux), on the command line or in `ncaabb10.toml`, overrides Automatic (Options then says
"Automatic: overridden" and names the card in use); a card chosen by name in Options wins over it.
On Linux, Automatic takes the first dedicated card, else the first other GPU, never Mesa's
software renderer while a GPU is there.

### Saves

The game saves through its own My NCAA > Load/Save screens and autosaves the profile when you
leave a settings screen. Everything goes under the build's `user/` folder:
`user/B13EBABEBABEBABE/454108C3/00000001/` holds one folder per save (`USERPROFILE_0 <date>`,
`ROSTERS_0 ..`, `DYNASTY_0 ..`), with the headers the save lists show in `Headers/`. Saves belong
to the profile's ID, not its name, so renaming the player keeps them. Checked: saving, overwriting,
loading and deleting the profile, a roster set and a Dynasty; the profile autosave; loading a
Dynasty back to the same week; and a Dynasty simulated through a whole season, its postseason and
offseason into the next year, saved and loaded back (GAPS item 33). Online menus (Xbox Live,
Dynamic Update Hub, ESPN on demand) say you must be signed in to Xbox Live, as the console does
offline.

### Updating to a newer version

The zip holds no `user/`, `game/`, `cache/` or options file, so unpacking a newer one over the
old folder (replace the files it asks about) keeps the saves, the options, the shader cache and
the game. Unpacked into a
folder of its own instead, the new copy starts without saves: its launcher then offers **Bring
over saves from an older copy**, which copies the old copy's saves and options (the old copy keeps
them) and, when the game is set up there, plays from that copy's `game/` folder. Choosing a game
folder (this way or with **Use an extracted folder**) is saved at once, not only on Play.

### First start on Windows

The exe is not code signed, so Windows SmartScreen may say it protected your PC from an
unrecognized app; **More info**, then **Run anyway**, starts it. The exe carries the port's version
(Properties > Details, and the line under the title in the launcher).

If the game cannot start, a box titled "NCAA Basketball 10" says why and where the log is. With
no graphics card that runs Direct3D 12 (feature level 11_0) it says so; the card maker's latest
driver usually fixes that. When the computer's audio system does not start, the game runs without
sound and says so for a few seconds; with no speakers or headset plugged in it keeps trying, and
sound starts when one is.

## Building on Windows

Needs:

- Visual Studio 2022 or later, any edition, or its Build Tools, with the **Desktop development
  with C++** workload (MSVC and the Windows SDK).
- clang 20 or newer from LLVM: `winget install LLVM.LLVM` (tested with clang 22). Visual Studio's
  own clang is 19, too old.
- CMake 3.25 or newer and Ninja: `winget install Kitware.CMake Ninja-build.Ninja`, or Visual
  Studio's **C++ CMake tools for Windows** component.
- Git, and Python 3 (`python.exe` on PATH; the Microsoft Store alias does not count) for the SDK's
  glslang and the scripts in `tools/`.
- The disc extracted into `assets/` (see above).

From a fresh clone:

```
tools\setup_sdk.cmd
build_win.cmd
run_win.cmd
```

`tools\setup_sdk.cmd` runs once. It puts the patched SDK beside this folder (see Patched SDK below)
and builds it, which took about 20 minutes from an empty folder here. `build_win.cmd` builds the Release game into
`out\build\win-amd64-patched\Release`, and `run_win.cmd` starts it.

Each script stops early with a message that says what to do: when a tool is missing
(`tools\check_tools.cmd`, which also finds LLVM in its default folder when it is not on PATH), when
`assets\default.xex` or the SDK is missing, when the SDK has no build of the configuration asked
for or only one from older SDK source (see Patched SDK below), and when the game is still running
from the folder the build writes to (Windows cannot replace a running exe). The presets make clang target `x86_64-pc-windows-msvc` and link with `link.exe`,
because the SDK binaries use the MSVC ABI. `tools\vcvars.cmd` finds Visual Studio with vswhere.
The build uses every processor unless the second argument says otherwise
(`build_win.cmd release 8`).

`build_win.cmd debug` and `build_win.cmd relwithdebinfo` need the SDK built in that configuration
too (see Debugging below). `build_win.cmd debug 0 win-amd64` and `run_win.cmd stock debug` use the
stock SDK 0.11.0 instead, unpacked beside this folder as `rexglue-sdk-0.11.0-win-amd64/win-amd64`
from its [release page](https://github.com/rexglue/rexglue-sdk/releases/tag/v0.11.0). It still has
the bugs the patches fix. Anything after the build words goes to the game unchanged, for example
`run_win.cmd --ncaabb10.show_launcher=true --hid.keybind_a=Space,J`.

Saves go to `out/build/win-amd64-patched/Release/user/` (see Saves above); the console's utility
drive (`cache:`) is backed by `user/cache/`.

Codegen runs as part of the build (50k functions, ~270 MB of C++). On a clean checkout here (20
threads) it took about 11 minutes and the compile about 8. Codegen runs again only when
`default.xex`, the manifest or the SDK changes; a change to the port's own code rebuilds in under
two minutes. `build_win.cmd` runs codegen on its own before the first build of a clean checkout,
because the build files only list the generated sources once they exist.

The build copies the Visual C++ runtime DLLs the exe and the SDK import (`vcruntime140*.dll`,
`msvcp140*.dll`) next to the exe, so the build folder runs on a PC without the VC++
redistributable. `tools/package.ps1` packs a Release build into `out/ncaabb10-windows-x64.zip`
(exe, DLLs, README, `LICENSE.txt`, `THIRD_PARTY_NOTICES.txt`; about 30 MB) without logs, saves, options or linker
leftovers. The notices file is built by `tools/notices.py` from the SDK source the build used
(`..\rexglue-sdk-src`, or `-Sdk <folder>`): the license of every library inside the shipped
binaries, and where the source of the two LGPL ones (FFmpeg in `rexkernel.dll`, libmspack in
`rexfilesystem.dll`) comes from. The port's version is in `CMakeLists.txt` (`project(... VERSION)`);
`tools/make_icon.py` draws the icon (`src/ncaabb10.ico`, `src/window_icon.inc`). Windows runs
no PowerShell scripts by default, so start this one and the `tools/*.ps1` test scripts as
`powershell -ExecutionPolicy Bypass -File tools\package.ps1`. It holds no game files: on
first start the launcher says the game is not set up and offers to set it up from a disc image or
an extracted folder.

## Patched SDK (recommended for Release)

Twenty-three patches fix SDK 0.11.0 bugs, cut this game's cost, or add what it needs:

- `patches/rexglue-sdk-0.11.0-texture-watch-race.patch`: the texture cache could stop watching a
  texture the CPU was still filling, leaving the broadcast text (score bar, lineups, rankings)
  blank in about 1 game in 4. (Fixed upstream the same way after 0.11.0, in `36cd208e`.)
- `patches/rexglue-sdk-0.11.0-physical-heap-release-race.patch`: freeing physical memory on one
  thread could clear an allocation another thread had just made in the same pages; the game's
  next disc read into it failed and it froze on a dirty-disc error while loading a game.
- `patches/rexglue-sdk-0.11.0-overlay-self-close.patch`: an overlay closed with its own Close
  button or Esc stayed counted as visible, keeping its input block (the project's Options overlay
  also works around this, so the stock SDK is fine for it).
- `patches/rexglue-sdk-0.11.0-profile-name.patch`: the profile was always named "User" and the
  storage device "Dummy HDD" on the game's menus and save screens. Adds `kernel.gamertag` (the
  project sets "Player"; Options changes it) and names the drives Hard Drive and Disc Drive.
- `patches/rexglue-sdk-0.11.0-register-write-lookup.patch`: every GPU register write looked the
  register up in a switch over the whole register table, only to warn about unknown ones; this
  was 3-6% of the GPU command thread. Checks a bitset built once instead.
- `patches/rexglue-sdk-0.11.0-dcbz-cache-block.patch`: the generated code for `dcbz` cleared 32
  bytes, but the Xenon cache block is 128 bytes and every `dcbz` in this game sits in a clear loop
  that steps 128 bytes (its memset among them), so 96 of every 128 bytes stayed uncleared
  (upstream issue #627, fixed after 0.11.0 in `d8dbcd56`). Changes code generation, so the game
  build regenerates.
- `patches/rexglue-sdk-0.11.0-quiet-file-probes.patch`: every file the game looks for and does
  not find (about 70 optional `.db` and `dirinfo` files per load) was logged as a warning,
  burying real ones. Not found now logs at debug level; other failed opens still warn. A path on a
  device nothing is mounted at (`UPDATE:\`, `rmcsave:`, a debug dump device) and setting delete on
  close log at debug level too instead of as an error and a warning, and a missing file the game
  asks to create in a read only disc folder is refused (as before) without first a warning that
  it opens for read. Nothing the game gets back changes.
- `patches/rexglue-sdk-0.11.0-d3d12-adapter.patch`: with no graphics card that runs Direct3D 12
  at feature level 11_0, the renderer aborted the process, so the player got a crash report. It
  now fails startup with an error the game puts in words (see First start). A `gpu.d3d12.adapter`
  index that is gone or cannot run it falls back to the first card that can, as a Vulkan device
  index does, instead of not starting.
- `patches/rexglue-sdk-0.11.0-quiet-read-only-creates.patch`: the game tries to create five
  `dirinfo` cache files beside its disc files at every boot; the read only game folder refuses
  them, as the console does. Each was logged as a warning; now at debug level, like the probes
  above.
- `patches/rexglue-sdk-0.11.0-vulkan-shader-cache.patch`: Direct3D 12 and Vulkan kept their
  shaders in one file with different versions, so a start on one renderer emptied the other's;
  the next Vulkan start then logged an error for each stored pipeline (450 here) and rebuilt them
  all. Vulkan now keeps its own `<title>.vk.xsh`, and a stored pipeline whose shaders are gone is
  skipped quietly, as Direct3D 12 does. The Vulkan device list is logged as information, not
  warnings, and names its setting right (`gpu.vulkan.device`).
- `patches/rexglue-sdk-0.11.0-crash-dialog.patch`: the crash dialog was titled "ReXGlue" and
  named the exe; it now carries the game's name and says where the log is. Shown on the crashed
  thread it closed by itself within seconds in four of six test crashes, taking the process with
  it; it now runs on a thread of its own and stays until closed.
- `patches/rexglue-sdk-0.11.0-cas-sharpening.patch`: the picture was scaled to the window plain
  bilinear, soft at 1080p. Adds `gpu.xenos.present_sharpness` (0-100), which scales it with AMD
  FidelityFX CAS's contrast adaptive sharpening instead, on Direct3D 12 and Vulkan (shader sources
  beside their bytecode; `tools/bytes_to_header.py` writes the headers). Read every frame, so
  Options changes it at once.
- `patches/rexglue-sdk-0.11.0-event-handoff.patch` (Linux and macOS): setting an auto reset event
  left the signal for whichever thread checked first, where Windows and the console hand it to a
  thread already waiting. The loading screen's main loop leaves a critical section and enters it
  again at once, so it took the signal meant for the loader queued on that section every time:
  the game stayed on its first "LOADING..." screen. The event now hands its signal to the
  longest waiting thread, and passes it on if that thread stops waiting first.
- `patches/rexglue-sdk-0.11.0-physical-view-read.patch`: a file read into physical memory failed
  when its pages were not committed in the view the buffer's address belongs to, though the same
  memory was committed through another view; the game answers a failed read with its disc error.
  The read now goes ahead with a warning, and only pages committed without write access refuse it.
  Adapted from NCAA BB Forever (see Credits).
- `patches/rexglue-sdk-0.11.0-vulkan-stencil-bit.patch`: on a Vulkan device without
  `VK_EXT_shader_stencil_export`, copying a depth buffer to another layout left every stencil bit
  set instead of copying the stencil. Adapted from NCAA BB Forever.
- `patches/rexglue-sdk-0.11.0-content-aggregate-common.patch`: a title that asked for the content
  of no profile (xuid 0) got each item, such as a save, twice. Adapted from NCAA BB Forever.
- `patches/rexglue-sdk-0.11.0-manifest-stamp.patch`: code generation rewrote
  `ncaabb10_manifest.toml` even when nothing in it changed, so every build ran it and CMake again.
  Adapted from NCAA BB Forever.
- `patches/rexglue-sdk-0.11.0-parallel-host-pipelines.patch`: the SDK compiled its own compute
  shaders (texture loading, resolves) one after another at the start, over a second on a first run.
  They now compile on every core.
- `patches/rexglue-sdk-0.11.0-idle-overlay-rate.patch`: with no game running, as in the launcher,
  the window drew 10 frames a second and missed a controller button held for less than that. It now
  draws 60.
- `patches/rexglue-sdk-0.11.0-guest-clock-rate.patch`: the game's clock could run fast, since a
  slice of time was counted twice when two threads read it at once, and on Linux each read lost a
  fraction of a tick. It now keeps the computer's rate (two new SDK unit tests).
- `patches/rexglue-sdk-0.11.0-real-vblank-option.patch`: without vsync the SDK signalled the
  game's vblank every millisecond, so it paced itself at 60.7 fps. A new setting,
  `gpu.xenos.unlock_vblank_without_vsync` (on by default, as before), keeps the 60 Hz vblank when
  off. A GPU wait cut short by closing the game no longer logs an error (one new SDK unit test).
- `patches/rexglue-sdk-0.11.0-swap-effect-live.patch`: anti-aliasing (`gpu.xenos.swap_post_effect`,
  FXAA) was read once at start, so a change in Options waited for a restart. The swap now reads it
  every frame, as it does the sharpening.
- `patches/rexglue-sdk-0.11.0-wait-without-spin.patch`: cheaper guest waits. The GPU's
  register-wait poll sleeps without the busy wait the SDK ends every sleep with, and the thread CPU
  time the kernel keeps for each guest thread is read from the OS at most every 4 ms instead of on
  every wait and yield. Together about 0.09 cores less in play. A new setting,
  `runtime.precise_guest_sleep` (on by default), drops the busy wait from the game's own sleeps
  when off: about 0.05 cores less again, with frame times a quarter of a millisecond less even.

`tools\setup_sdk.cmd [jobs] [release|debug|relwithdebinfo|all]` sets them up beside this folder.
It skips any step that is already done, so after a failure fix the cause and run it again:

1. Clones the SDK at `v0.11.0` with its submodules into `..\rexglue-sdk-src`.
2. Applies the patches with `git apply`, or says they are applied already: it compares the SDK
   source with v0.11.0 plus every patch, as a whole. After an update that adds or changes
   patches it starts again from v0.11.0 and applies the new set, as long as the source is just
   what its last run left (it keeps that in the SDK's `.git`). With changes of your own in the
   SDK source it stops and says how to start over.
3. Shallow-clones Vulkan-Headers and Vulkan-Loader `v1.4.363` and VulkanMemoryAllocator `v3.3.0`
   into `..\vulkan-deps`, and builds them into `..\vulkan-deps\prefix`
   (`tools\build_vulkan_deps.cmd`). Skipped when `VULKAN_SDK` names a LunarG SDK.
4. Builds and installs the SDK into `..\rexglue-sdk-src\out\install\win-amd64`
   (`tools\build_sdk.cmd`). Release is the default.

After a change to the SDK source or to a patch, `tools\build_sdk.cmd` alone rebuilds it. Any of
Release, Debug and RelWithDebInfo can be installed side by side. They share one set of headers,
the last install's, so after an SDK change rebuild each configuration you build the game in:
`build_win.cmd` refuses one built from older SDK source than the headers and says which to rebuild
(`tools\build_sdk.cmd` stamps each configuration with the SDK commit and its uncommitted changes).

Upstream's development branch (nightly `44b7fdc5`, 2026-11-22, 66 commits after 0.11.0) was
tried with these patches and dropped. Its critical section handoff (`1a8d4199`, `ccc231e9`) leaves
the game's main thread spinning on a lock while the loader thread barely runs: boot took several
minutes. With those two commits reverted it boots, but it still stalls at 11-40 fps for about 30 s
during the intro, where 0.11.0 holds 60, and it had more long hitches over a 20 minute run.

`src/diagnostics.cpp` logs the game's disc-error callback and any failed or slow file read (with
the guest page state of the buffer); set `NCAABB10_TRACE_PHYS=1` to also log physical allocations
and frees.

A normal run on the patched SDK logs no errors and one harmless warning, `unimplemented:
XLiveBaseUnk58046` (an Xbox Live call that the SDK answers with success); opening an online menu
adds `XNetUnregisterKey stub`. The stock SDK also warns about files the game looks for and does not
find. Each game load also frees six small buffers twice in a row (from `826C066C`); the project's
`MmFreePhysicalMemory` hook skips a free of memory that is not allocated, which the SDK would refuse
anyway, and logs it at debug level instead of the SDK's two errors per free.

## Debugging

### Logs

- Each start writes `logs\ncaabb10_<run>.log` beside the exe. The port keeps the newest 50 MB of
  older runs; set `--log.folder_budget=<bytes>` to change that, or 0 to keep every one.
- The first `ncaabb10:` line names the build that wrote the log, for example
  `PC port 0.1.0, commit 9ef275f, Release build of Nov 25 2026`. The commit ends in `-dirty` when
  the build had uncommitted changes. The launcher shows the same commit under its title.
- `--log.level=debug` (or `trace`) logs more from everything.
  `--log.categories.<category>=debug` does it for one category: the column after the level letter
  in each line (`core`, `gpu`, `kernel`, `xam`, `hid`, ...).
- A frame over 100 ms after at least 2 s of steady 60 fps is logged as
  `a N ms frame after S s at a steady 60 fps`, so a freeze seen in play can be found by its time.
  Loads, menus and the 30 fps scenes don't log it.
- With a debugger attached, the log also goes to its output window.

### Crashes

A crash ends the log with a crash report and shows a dialog that says so and where the log is
(on Linux the same text goes to the terminal). The report has the
exception, the registers, and a backtrace whose frames are `module+offset`. To name them:

```
python -I tools\symbolize.py out\build\win-amd64-patched\Release\logs\ncaabb10_321.log
```

It prints the report with each frame named, using llvm-symbolizer from LLVM:

- A recompiled game function comes out as `sub_<guest address>`.
- The port's and the SDK's own code come out with file and line.

A Release build keeps what this needs beside the exe: `ncaabb10.pdb`, with every recompiled
function's name and the port's code, and the SDK's Release PDBs. The SDK build installs them and
the game's build copies them over. With them the Release link takes about 7 s, and
`ncaabb10.pdb` is about 12 MB. They are not in the zip.

For a crash on someone else's PC, they send the log. `tools\package.ps1` writes
`ncaabb10-windows-x64-symbols.zip` beside each zip it packs: keep it with that build. Unpack both
zips into one folder and pass it as `--bin <folder>`. `NCAABB10_TEST_CRASH=1` crashes on purpose
in the game's first physical allocation, to check all of this end to end.

On Linux the binaries keep their symbols, and the script reads the report the same way. It needs
llvm-symbolizer (`sudo apt install llvm-20`), which `tools/fetch_toolchain.sh` does not fetch.
It has not been tried on a Linux crash yet.

### Debug builds

The SDK builds in Debug or RelWithDebInfo as well, and installs beside Release:

```
tools\build_sdk.cmd 0 debug
build_win.cmd debug
run_win.cmd debug
```

The first line takes about 11 minutes. `all` builds all three configurations.

- **Debug:** the port's code unoptimized, the recompiled code at `-O1` with line tables. The
  game build takes about 8 minutes. On the A750 it reached the title screen at 60 fps, at 32-42
  fps while the intros load. It was not measured in a game.
- **RelWithDebInfo:** optimized, with line tables everywhere. It runs close to Release, which
  makes it the one to use under a debugger.

Debug and RelWithDebInfo each build into their own folder under `out\build\win-amd64-patched\`, so
each keeps its own `user\` saves and options.

To debug in Visual Studio, open the exe with
`devenv /debugexe out\build\win-amd64-patched\Debug\ncaabb10.exe --title.game_root=<assets>`
(`run_win.cmd` passes the same arguments). WinDbg or VS Code's C++ debugger work the same way.

Generated code is in `generated\default\ncaabb10_recomp.*.cpp`. Each function is named
`sub_<guest address>`, and each PowerPC instruction is a comment above the C++ it became, so a
breakpoint can go on the game's own instructions.

### Environment variables

| Variable | Does |
| --- | --- |
| `NCAABB10_PERF=1` | Logs fps, frame times, CPU, the busiest threads and audio underruns every 5 s |
| `NCAABB10_PROFILE=1` or `callers` | Windows: a sampling profile of guest functions every 10 s (see Performance) |
| `NCAABB10_TRACE_PHYS=1` | Logs every physical memory allocation and free |
| `NCAABB10_AUDIO_DUMP=<file.wav>` | Records the game's 5.1 mix as it submits it, before the SDK's mix |
| `NCAABB10_GPU_WAIT_SPIN=1` | The game's GPU wait spins, as the SDK does, instead of sleeping |
| `NCAABB10_IMMEDIATE_FLIP=0` | A late frame waits for the next vblank, as the game asks, instead of flipping at once |
| `NCAABB10_BOOTFLOW_FIX=0` | Turns off the fix for the shootaround "LOADING" box that could stay up for the session |
| `NCAABB10_POSE_REDRAW=0` | Draws the ESPN.com story picture only once, as the game does: black when its pipelines are not compiled yet |
| `NCAABB10_CAPTURE_READBACK=0` | Turns off the fix for saved replay photos and clips, which are noise without it |
| `NCAABB10_SHADER_SEED=0` | Leaves a new shader cache empty, so shaders compile as they are first drawn |
| `NCAABB10_IMAGE_DUMP=<file>` | Writes the loaded game image, which `tools/shader_seed.py` needs |
| `NCAABB10_INPUT_FILE=<file>` | Follows the file for test input (see Automated testing) |
| `NCAABB10_TEST_ISO=<iso>` | Starts the disc image setup on that file |
| `NCAABB10_TEST_IMPORT=<folder>` | Starts **Bring over saves** from that folder |
| `NCAABB10_TEST_CRASH=1` | Crashes on purpose, to check the crash report |
| `NCAABB10_SKIP_LAUNCHER=1` | Skips the launcher once. Options sets it for the new process when it restarts a running game |

A restart from Options starts the new process with the same command line and environment, so a
test's `NCAABB10_INPUT_FILE` follows it: start that file over (empty it) once the restart is under
way, or the new process plays every line again.

Each is read only when set, so a normal run is not affected.

## Performance

Live play holds 60 fps on an Intel Arc A750 (Release, patched SDK). The `dcbz` patch matters for
long sessions: over 21 minute games the build without it averaged 53.9 fps with 19 five-second
windows holding a frame over 150 ms (up to 448 ms, more often as the game went on), and two runs
with it averaged 57.8 and 57.7 fps with no frame over 150 ms. A whole game with it (51 minutes,
through halftime and the final buzzer to the post-game menu) averaged 58.0 fps with no frame over
111 ms. The project's own defaults (`src/main.cpp`; the config file, environment and command line
override them) matter as well:

- `gpu.d3d12.render_target_path` defaults to `rtv` (set in `src/main.cpp`). The SDK would pick
  `rov` on Intel GPUs, which runs this game at 12-20 fps. Override with
  `--gpu.d3d12.render_target_path=rov` if a scene renders wrong.
- `src/gpu_wait.cpp` makes the game's Direct3D GPU wait sleep instead of spinning a core
  (`NCAABB10_GPU_WAIT_SPIN=1` restores the spin).
- `src/present_flip.cpp` flips a late frame at once. The game flips one only if it is less than 8%
  of a vblank late, so a frame a little slow became a 33 ms one. Such frames are rare in play:
  seven CPU-vs-CPU games without it had four 5 s windows with frames over 33 ms (up to 39 ms),
  three games with it had none. `NCAABB10_IMMEDIATE_FLIP=0` keeps the game's rule.
- The game itself drops to 30 fps for its cinematics (the pre-game intro, some stoppages with a
  player card, halftime), and the switch in or out holds a frame or two of 35 to 51 ms. Forcing
  every vblank there leaves them at 30 fps: another limit in the game holds them.
- `gpu.xenos.execute_unclipped_draw_vs_on_cpu` defaults to `true` (Xenia's default; the SDK's is
  `false`). The practice court behind the main menu draws an unclipped rectangle with an 8192
  scissor into a 4x MSAA view of its depth buffer. Without running that vertex shader on the CPU
  the SDK sizes the target to all of EDRAM, it wraps over the color buffer, and the court went black
  for 5 to 10 seconds whenever no light flares were on screen. It costs about 1 fps in game
  (57.1 against 58.4) and lowers GPU use (57% against 70%).
- `gpu.vsync=false` (with `gpu.d3d12.allow_tearing=false`): waiting for the display's vsync tied
  presents to a second clock, and frames were missed whenever the two drifted into phase (12 of 24
  five-second windows at a clean 60 with vsync). Frames still do not tear: the swap chain shows
  the newest one on each refresh.
- `gpu.xenos.unlock_vblank_without_vsync=false`: without vsync the SDK signalled the game's
  vblank every millisecond, and the game paced play on its own timer at 60.7 fps, out of step
  with a 60 Hz display. Frames landed anywhere in the refresh; in a CPU game, stretches had 60 to
  130 refreshes in 5 s without a new frame (motion stuttered), and a variable refresh monitor
  wandered between 61 and 67 Hz chasing it. With the console's 60 Hz vblank every play window
  was 300 frames for 300 refreshes. The cost: a frame that runs over 16.7 ms waits a whole
  refresh, about 1% of play frames against 0.2-0.3% before. Options > Graphics > Steady 60 Hz
  pacing switches it.
- `gpu.vulkan.allow_present_mode_immediate=false`: the same for Vulkan (Linux). Without vsync the
  SDK picked the immediate present mode, which tears; now it picks mailbox, which shows the newest
  whole frame on each refresh (Mesa and NVIDIA offer it). A driver without mailbox falls back to
  FIFO relaxed, then FIFO.
- `gpu.anisotropic_override=-1`: the game's own texture filtering, as on the console, instead of
  the SDK's forced 4x (Options, Texture filtering, raises it).
- `ui.aspect_ratio=16:9`: the game renders 16:9, and keeps that shape on 16:10 and ultrawide
  displays.
- `app.cache_root={app.root}/cache`: compiled shaders and pipelines are kept in `cache/` beside
  `user/` and loaded on later runs (`run_win.cmd` uses `out\cache`). The SDK's default is no
  cache folder, which keeps nothing: every run compiled each shader again as it first appeared.
- A new cache is filled before the game starts (`src/shader_seed.cpp`): the shaders are taken from
  your own game files, and the list of where they are and what they are drawn with is in
  `src/shader_seed.inc`, which has no shader code. The first start then spends a few seconds on
  "Preparing the game's shaders" (about 10 on Vulkan on Windows), instead of freezing for up to
  0.7 s at a time in the menus and at the tip-off. To add shaders to the list, play with a cache
  folder and run `tools/shader_seed.py` (its header says how); `--check` proves that the list
  still rebuilds every shader and holds no shader code. Only `cache/` is written: the saves and the
  options file are not touched.
- Render resolution 2x (1440p) held 60 fps in game on the A750 and 3x (2160p) about 40; the first
  start after a change spends a second or two rebuilding pipelines. FXAA (Options, Anti-aliasing)
  costs no measurable fps and applies at once. Neither does Sharpening (`gpu.xenos.present_sharpness`, 50% by
  default): contrast adaptive sharpening as the 720p picture is scaled to the window, where the SDK
  scaled it plain bilinear and a 1080p display looked soft (SDK patch `cas-sharpening`). It
  applies at once; 0 is Off, the old bilinear. Every run, at any setting, drops to a steady 30 fps for about 30 s of
  the pregame presentation with the CPU and GPU mostly idle; it looks like the game's own pacing
  of that sequence and returns to 60 when play starts.
- D3D12 on Windows. `--gpu.driver=vulkan` also runs there, draws the game the same and holds
  60 fps in game on the A750, but uses more CPU (2.0 cores against 1.3), and Intel's Windows
  Vulkan driver has no mailbox mode, so it waits for vsync there. Options does not offer it.

Measuring: `NCAABB10_PERF=1` logs fps, frame times, CPU and the busiest threads every 5 s; `NCAABB10_PROFILE=1` (Windows only) adds a sampling profile of guest functions every 10 s (it
costs fps while on), and `NCAABB10_PROFILE=callers` also names the game or SDK function behind
time spent in the C runtime, the OS or the GPU driver; `tools/perf_run.ps1 -Out <folder>` runs a
game and prints in-game fps and GPU use.

Audio: every log names the output device at start ("audio output Speakers (...) through wasapi: 2
channels at 48000 Hz, 480-sample buffer; the game's 5.1 mix goes out folded to stereo"). The game
always mixes 5.1; the SDK sends it as 5.1 to a device with more than two channels and folds it to
stereo otherwise (center and surrounds at -3 dB, the LFE left out, scaled by 0.586 so that nothing
clips). With `NCAABB10_PERF=1` a "perf audio" line every 5 s gives the underruns (5.3 ms periods
the device got silence because the game was late: a crackle or a gap), the latency from the game's
submit to the device and the queue depth. `NCAABB10_AUDIO_DUMP=<file.wav>` records the game's 5.1
mix as it submits it, and `python -I tools/audio_check.py <file.wav> [start_s [end_s]]` summarizes
it: levels per channel and samples held at a ceiling, the stereo fold and how much `apu.gain` it
leaves before clipping, dropouts (silent frames inside a sound) and a 10 s timeline.

Where the time goes in game (4 runs, A750): live play averages 58-60 fps and the busiest host
thread is the GPU command processor, at 0.4-0.6 of a core on average and close to a full core in
the heaviest stretches, where a 5 s window can dip to about 50 fps. Its time splits into the GPU
driver recording the frame's D3D12 commands (15-19%), copying guest memory the game rewrites every
frame into the GPU's copy (12-16%, about 700 MB/s), page protection for those watches (about 5%)
and register writes (about 9%). Tried and left off:

- Timing the game's vblank from the monitor's own (`IDXGIOutput::WaitForVBlank`) instead of a
  60 Hz timer, to stop the timer's slow drift against the display: on a variable refresh monitor
  the refresh follows the game, the two waited on each other, and play had 11 refreshes in 5 s
  without a new frame against 0.1 with the timer.
- `gpu.xenos.clear_memory_page_state=false`: the SDK re-uploads every CPU-supplied page each frame
  by default (Xenia only does this for a few games); off cuts the copies from about 700 to 480 MB/s
  but did not change fps (58.4-59.5 against 58.9-59.1), and it would let writes the watches miss
  go stale, so it stays on.
- `gpu.xenos.readback_memexport=false`: the per-frame uploads are the game's own writes, not
  memexport readback; no change.

## Linux

Builds and runs on x86-64 Linux with the Vulkan driver (tested on Ubuntu 24.04 under WSL2). The
patched SDK and the `vulkan-deps` clones go beside this folder as on Windows:

```
tools/fetch_toolchain.sh    # or: sudo apt install clang-20 lld-20 libx11-xcb-dev
tools/setup_sdk.sh          # SDK v0.11.0 + patches, Vulkan 1.4.363 headers and loader, VMA; builds them
./build_linux.sh            # out/build/linux-amd64-patched/Release/ncaabb10
```

`tools/setup_sdk.sh` does what `tools\setup_sdk.cmd` does on Windows and takes the same
arguments. It builds the Vulkan pieces with `tools/build_vulkan_deps.sh` and the SDK with
`tools/build_sdk.sh`. `tools/check_tools.sh` says which tool is missing.

- `tools/fetch_toolchain.sh` needs no root: it downloads clang-20, lld-20 and libx11-xcb-dev (about
  31 MB) from the system's own apt archive with `apt-get download`, unpacks them under
  `~/.local/ncaabb10-toolchain` and writes an `env.sh` there that the build scripts source.
- Ubuntu 24.04's `libvulkan-dev` (1.3.275) is older than the 1.4.313 the SDK needs, hence
  `tools/build_vulkan_deps.sh`. The game itself loads the system's `libvulkan.so.1`.
- Also needed (already on a desktop Ubuntu): cmake, ninja, g++-13's libstdc++, and the Wayland,
  xkbcommon, libdecor, ALSA, PulseAudio and PipeWire development packages SDL3 builds against.
- Under WSL, build from copies on the Linux file system (for example `~/ncaabb10/`, with
  `REXGLUE_SDK_SRC` pointing `tools/build_sdk.sh` and `build_linux.sh` at the SDK copy if it is not
  beside the game's, and `assets` linked to the
  Windows folder); building under `/mnt/c` is much slower. The game build takes about 3.5 minutes
  with 16 jobs; it regenerates the recompiled code first, so it needs `assets/default.xex`.

Run it like the Windows build: `ncaabb10 --title.game_root=<assets>`. Checked under WSL2 on
2026-11-24: boots through the intros to the title screen and into the first-run profile screens
with a controller (the input feed works the same way), and renders the same as on Windows. WSL has
only Mesa's CPU Vulkan driver (llvmpipe), so it runs at about 30-40 fps there on 8 cores. On
2026-12-01 it stopped at the first "LOADING..." screen: an SDK event bug starved the loader thread
(the event handoff patch above, GAPS item 31). With that patch it reaches the title screen again.
The Linux build needs the SDK rebuilt with the patch. WSLg's PulseAudio server gives it sound output
(5.1, "RDP Sink"; SDL3 is built with PipeWire, PulseAudio and ALSA). Not yet tried on a Linux
machine with a real GPU.

## Automated testing

`tools/drive.ps1` starts the game, feeds it keys through a file (the game follows the file named by
`NCAABB10_INPUT_FILE` and injects the keys in process, so nothing goes to the desktop's focused
window), and screenshots the game window with PrintWindow:

```powershell
& tools\drive.ps1 -Exe out\build\win-amd64\Debug\ncaabb10.exe -OutDir out\shots `
  -GameArgs "--title.game_root=`"$PWD\assets`" --ui.fullscreen=false --hid.mnk_mode=true" `
  -Steps "wait:36","key:RETURN","wait:10","shot:after_start"
```

`NCAABB10_TEST_ISO=<path>` makes the launcher start the disc image setup on that file, as if
chosen in the file dialog (which a script cannot drive); the log reports the outcome.
`NCAABB10_TEST_IMPORT=<folder>` does the same for **Bring over saves from an older copy**.
[HARDWARE_TEST.md](HARDWARE_TEST.md) lists the checks that need hardware the port has not run on
(physical controllers, other GPUs, 4K and display scaling, Linux on a real PC).
`python -I tools/make_test_isos.py <dir> assets/default.xex` writes small images for it: a good
one, the wrong version, not a disc, no `default.xex`, a looping and an oversized file list,
escaping and invalid names, a Windows device name, names that differ only in case, and short reads.

A virtual SDL controller stands in for a real one: `pad:<BUTTON>[:<ms>]` presses a button
(A B X Y BACK GUIDE START LS RS LB RB UP DOWN LEFT RIGHT), `padhold:<BUTTON>` and `padup:<BUTTON>`
hold and release one, and `axis:<LX|LY|RX|RY|LT|RT>:<value>` sets a stick or trigger
(-32768 to 32767). It attaches on the first such step; `drive.ps1` sets
`SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1` so it works while the window is in the background.
`<BUTTON>@1` and `<AXIS>@1` (for example `pad:A@1`) drive a second controller, which the game
sees as player 2, and `unplug:<0|1>` pulls one out; its next step plugs it back in. The log
records the vibration the game sends to each (`test controller 0 rumble low .. high ..`).
`text:<text>` types into the focused text field (Options' player name).

`-Keep` leaves the game running after the steps, and `-Attach` (with the same `-OutDir`) runs more
steps against that running game, so a long menu walk such as a Dynasty season can go one screen
at a time:

```powershell
& tools\drive.ps1 -Exe out\build\win-amd64-patched\Release\ncaabb10.exe -OutDir out\shots -Keep `
  -GameArgs "--title.game_root=`"$PWD\assets`"" -Steps "wait:6","ui:RETURN","wait:45","shot:title"
& tools\drive.ps1 -Attach -OutDir out\shots -Steps "pad:START","wait:8","shot:next"
```

Steps also include `ui:<KEY>[+ALT]`, which pushes the key through the window's own event queue so
it reaches the launcher and the F1/F11/Alt+Enter binds, `winsize:<name>`, and
`resize:<width>x<height>`, which sets the window's client size (Windows keeps it within the
screen, so a 1080p monitor cannot show the UI's 2x step this way). For example, the
launcher check is
`-Steps "wait:8","ui:F1","wait:2","ui:ESCAPE","wait:2","ui:RETURN","wait:30","shot:title"`.

`tools/to_game.ps1 -Out <folder>` drives a Release build from boot into a Duke at North Carolina
game and screenshots it (it needs a profile save with autosave on in the build's `user` folder).

Steps are `watch:<seconds>:<interval>:<prefix>`, `wait:<seconds>`, `key:<System.Windows.Forms.Keys name>` and `shot:<name>`. Waits are
fixed, so leave margin: loads take 30-60 s in a Debug build. Waits take fractions (`wait:0.4`);
a `ui:` press takes the game about 0.2 s to deliver, so leave at least that between presses.

## Credits

- The [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) by Tom Clay and contributors, and
  [Xenia](https://xenia.jp) by Ben Vanik and contributors, which it derives from: the recompiler
  and the runtime this port stands on.
- [NCAA BB Forever](https://github.com/dcmpbass/ncaabb_forever) by dcmpbass and contributors, an
  independent Linux port of the same game (copyright (c) 2026 dcmpbass and ncaabb_forever
  contributors). Four of the SDK patches above are adapted from its `sdk-patches/`
  (0001, 0002 and 0003, under the SDK's BSD 3-Clause license): `physical-view-read`,
  `vulkan-stencil-bit`, `content-aggregate-common` and `manifest-stamp`. The late-frame flip in
  `src/present_flip.cpp` follows its `force_interval.cpp` (MIT): the layout of the present's
  argument and the idea of raising its threshold. None of its decompiled source is used here.
