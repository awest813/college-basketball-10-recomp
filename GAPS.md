# Gap list

Audit of 2026-11-25, at commit 0aedae7; groups 1 and 4 updated the same day. The items run most important first within each group.
"Checked" means it was run and looked at, not only read in code.

What already holds:
- A full Play Now game plays to the post-game menu at about 58 fps.
- Saves, profile and Dynasty load work.
- Both platforms build with 0 warnings.
- The patch files in `patches/` apply to a clean v0.11.0 and produce exactly the `ncaabb10-fixes`
  branch (checked after each patch is added).
- The working tree is clean.

## 1. Before sharing a build with anyone

Worked on 2026-11-25. Each item says what is done and what is still open.

1. **Licenses and notices.**
   - **Done:** the zip carries `THIRD_PARTY_NOTICES.txt`, built by `tools/notices.py` from the
     SDK source the build used. It covers:
     - the SDK and its Xenia portions
     - SDL3, ImGui, spdlog, toml++, xxHash, SIMDe, stb, excrypt, TLSF, the AMD DXBC checksum and
       the RenderDoc header
     - glslang, VMA and Vulkan-Headers
     - FFmpeg and libmspack, the two LGPL libraries
   - The file also says which DLL holds each library, which FFmpeg decoders are built, and how to
     rebuild the two DLLs that hold the LGPL code.
   - **Done:** the repo is under the MIT license (`LICENSE`, also in the zip as `LICENSE.txt`).
     It covers the repo's own files, not the game, the generated code or the SDK. The SDK patches
     are offered under the SDK's BSD 3-Clause license.
   - **Open, the owner's call:** `ncaabb10.exe` contains code translated from the game's
     `default.xex`. The repo holds none, but the zip does. Other static recompilation projects ship
     this way too; it's a legal question to weigh before sharing builds publicly.
2. **Only one GPU has been tested.**
   - **Lower risk than first listed:** on NVIDIA and AMD the SDK already picks the `rtv` render
     path itself (`render_target_cache.cpp`: ROV only on Intel), so the port's default only
     changes Intel. The other defaults don't depend on the vendor.
   - **Open:** never run on NVIDIA or AMD. [HARDWARE_TEST.md](HARDWARE_TEST.md) has the steps.
3. **No physical controller has been tested.**
   - **Open:** only SDL's virtual controller was used. HARDWARE_TEST.md has a five-step pad check
     (launcher, replug, in game, Guide and Game Bar, two pads).
4. **Updating used to lose the player's saves.**
   - **Done:**
     - The README documents updating. The zip holds no `user/`, `game/` or options file, so
       unpacking over the old folder keeps everything.
     - A copy without saves now offers **Bring over saves from an older copy**. It copies the old
       copy's saves and options, and plays from its `game/` when that is set up.
     - A chosen game folder is now saved at once, not only on Play.
   - **Checked:** in a fresh copy, two saves and the options came over. After a restart, Play
     loaded the imported profile (the game's autosave notice). An empty folder gives a clear
     error.
5. **The exe had no icon, version information or signature.**
   - **Done:**
     - An original basketball icon, drawn by `tools/make_icon.py`, sits in the exe resource.
       Explorer and the window use it.
     - Linux sets the same icon on the window through SDL (checked: a 64x64 `_NET_WM_ICON`).
     - Version 0.1.0 is in the exe's Details and on the launcher.
     - The README explains SmartScreen's "Run anyway".
   - **Open:** code signing needs a certificate, which costs money and needs an identity. It's
     the owner's call.

## 2. Platforms not yet covered

6. **Linux has never run on real hardware.**
   - It was tested only under WSL2: llvmpipe at 30-40 fps, with no sound server.
   - Never tried there:
     - a real GPU or a desktop session
     - audio on a desktop sound server (WSLg's PulseAudio opens at 5.1, item 31)
     - a window manager's fullscreen
     - the file picker (the ISO setup was tested through `NCAABB10_TEST_ISO`)
     - holding Shift at startup, which WSL can't send
7. **Linux has no package.**
   - There's no tarball script.
   - There's no stated set of runtime libraries (libstdc++ from g++-13, `libvulkan.so.1`, SDL3's
     Wayland/X11 and audio backends).
   - The `linux-amd64` (stock SDK) preset was never built.
8. **The Vulkan backend on Windows: no longer slow (2026-11-30, see item 27).**
   - **Checked:** `gpu.driver=vulkan` boots into a Play Now game, draws it the same as D3D12 and
     holds 60 fps in game on the A750, at 2.0 CPU cores against D3D12's 1.3.
   - The pipeline cache errors are fixed (item 27).
   - Options still does not offer it: D3D12 costs less CPU, and Intel's Windows Vulkan driver has
     no mailbox present mode, so Vulkan waits for vsync there.
8a. **Renderer audit (Windows, D3D12, 2026-11-25).** Each setting was driven into a Play Now
    game with `NCAABB10_PERF=1`.
    - **Fixed: no shader cache in packaged builds.** The SDK's default `app.cache_root` is
      empty, which stores nothing. Only `run_win.cmd` passed a folder. The port now defaults to
      `cache/` beside `user/`.
      - A cold-cache run had a 161 ms hitch that the warm run did not. That understated it: the
        graphics driver had the shaders in a cache of its own (item 36).
      - Checked: the first run creates the cache, and the second loads from it.
    - **Added:** Options > Anti-aliasing (FXAA, the SDK's swap post effect). It costs no
      measurable fps, and the broadcast text stays sharp.
    - **Measured:**
      - 2x resolution holds 60 fps, with a one-time pipeline rebuild after the change.
      - 3x resolution runs at about 40 fps; the Options tooltip now says so.
      - ROV runs at 13-50 fps.
      - 16x filtering costs nothing measurable.
      - All of them draw correctly.
    - **Open:**
      - Every run holds a steady 30 fps for about 30 s of the pregame presentation, with the CPU
        and GPU idle. This looks like the game's own pacing, but it isn't confirmed against a
        console.
      - Exclusive fullscreen was not tried, since it changes the monitor's display mode.
9. **Real high-resolution and high-DPI displays were not checked.**
   - The 1440p and 4K layouts were checked only on Xvfb virtual screens.
   - Windows was checked at 720p and in an 800x600 window.
   - A real 4K monitor and Windows display scaling at 125-200% were not tried.

## 3. Game coverage

10. **Game modes: toured on 2026-12-14 (item 35).** Checked:
    - Play Now: a full game.
    - Dynasty: a whole simulated season into the next one, saved and loaded back (item 33), and one
      game played from the hub.
    - NCAA Tournament (a full game, saved and loaded), Maui Invitational, NIT Season Tip-Off (the
      final played and lost).
    - Coaches Corner's tutorial movie, Instant Replay, and My NCAA: team management,
      creating, editing and deleting a player, the coach, My Highlight Reel, EA Trax, Credits.
    - Profile, roster saves, the online menus' offline message, and player 2 in a full game.

    Not checked:
    - recruiting by hand, and a second season's postseason
    - winning a tournament, and the other preseason tournaments
    - the ESPN ticker's options, and the practice court's controls
11. **Long runs: two hours, two games (2026-11-30, item 29).** Memory grew 69 MB over the first
    game and 34 MB over the second, flat between them; whether that keeps growing over more games
    is open. A simulated Dynasty season (item 33) took the game from 707 MB to 739 MB.
12. **Audio was checked only by measurement (item 31).**
    - Measured: levels, the stereo fold's headroom, dropouts and underruns, and the latency.
    - Not confirmed by ear: the 5.1 to stereo fold, commentary sync and the fight songs, and
      whether the commentary is as loud against the rest as on a console (it reaches the game's
      own -1 dBFS ceiling; see item 31).

## 4. Polish and code

Worked on 2026-11-25; items 13-16 are done.

13. **Debug logging on every start: done.** The key binding dump and the `FindBySetting` probes
    are gone from `OnTitleLaunch`. Binding parse errors still warn.
14. **Harmless errors in every log: done.** A drive into a game now logs no errors.
    - **Double frees:** `MmFreePhysicalMemory` skips a free of memory that is not allocated.
      With tracing on, there were exactly six such frees, all from `826C066C`, and all were
      skipped. The SDK would have refused them anyway.
    - **`no mount covers`:** logged at debug level now, through the quiet-file-probes patch.
    - **Delete on close:** also at debug level now.
    - **The misleading "opening it for read" warning:** gone.
    - **Still there:** one warning, the `XLiveBaseUnk58046` stub. The five for the `dirinfo` files
      are at debug level since the quiet-read-only-creates patch.
15. **Linux "Open game folder": done.**
    - It now uses `SDL_OpenURL` with a percent-encoded `file://` URL, with no shell and any
      folder name.
    - Builds clean. Not run on a Linux desktop.
16. **Settings only in config files: mostly done.**
    - Options has **Keyboard controls**: each of the 25 pad inputs with its keys, a **Change**
      button that takes the next key, and **Reset all keys**.
    - **Checked:**
      - Rebinding A to G is saved, and after a restart G presses A.
      - Reset removes the changed keys from the options file, and Space is A again.
    - The renderer stays in config files, on purpose (see item 8).
17. **Test hooks ship in the Release exe.**
    - These are the input-file feed, the virtual controllers, `NCAABB10_TEST_ISO`,
      `NCAABB10_TEST_IMPORT` and `NCAABB10_TEST_CRASH`.
    - They're inactive unless an environment variable is set, so this is acceptable, but noted.

## 5. Project upkeep

18. **The work exists only on this disk: mostly done.**
    - The project is on GitHub.
    - The SDK branch `ncaabb10-fixes` still has no remote. Its twenty-three patches are in `patches/`,
      and `tools/setup_sdk.cmd` / `.sh` rebuild the branch's source from them on a clean
      v0.11.0.
19. **There's no regression suite or CI.**
    - `drive.ps1`, `to_game.ps1`, `perf_run.ps1` and `make_test_isos.py` are run and judged by
      hand.
    - Nothing asserts results. For example, there's no check that every bad test ISO is rejected,
      or that a scripted boot reaches the main menu within N seconds.
20. **The fixes are not upstream.**
    - None of these patches was sent upstream, but by ReXGlue 0.15.0 (2026-12-13, 360 commits after
      0.11.0) five of the bugs were fixed there too: the texture-watch race (`36cd208e`), dcbz
      (`d8dbcd56`), the Vulkan stencil bits (`7226fa5`), the physical heap race (`971e765`) and the
      event handoff (`8585745`).
    - **Open:** moving to 0.15.0. It would drop those five patches and has more GPU fixes and speed
      work. It breaks the module API, and it ends a submission without waiting for pipelines
      (`55b0e8c`, `a76ac54`), so `src/pose_redraw.cpp` would need another way to know when the
      picture can be drawn.
    - The nightly's boot stall from its critical-section handoff (`1a8d4199`, `ccc231e9`) is
      unreported.
    - Until these land, the port is pinned to SDK 0.11.0.
21. **The patched SDK built Release only: done.** `tools/build_sdk.cmd 0 debug` (or
    `relwithdebinfo`, `all`) builds it in that configuration too, installed beside Release. The
    patched presets have Debug and RelWithDebInfo builds, so a Debug session runs the same SDK
    fixes as Release.
22. **Build and debug audit (2026-11-25).**
    - **Fixed:**
      - Setting up the patched SDK took seven `git apply` lines, three Vulkan clones and two
        build scripts. `tools/setup_sdk.cmd` / `.sh` does all of it and skips what is done.
        Checked from an empty folder on Windows; on WSL against an already patched copy.
      - A missing tool, `assets/default.xex`, SDK or SDK configuration gave CMake or compiler
        errors. The build scripts now stop first with what to do. `tools/check_tools` finds
        LLVM's default Windows folder and checks for clang 20.
      - The first build of a clean checkout failed to link (4 unresolved externals): the SDK
        learns the generated sources at configure time, and codegen writes them during the
        build. Earlier builds never hit this because `generated/` was always there. The build
        scripts now run codegen first and configure again. Checked: a fresh clone and a fresh
        SDK from `tools/setup_sdk.cmd` built in one run with 0 warnings and booted to 60 fps.
      - The job count was fixed at 12-14; it is now the processor count.
      - The log never said which build wrote it. Its first `ncaabb10:` line, and the launcher,
        now give the version, commit and configuration.
      - Logs piled up forever (320 files in one test folder). The port keeps 50 MB of old ones.
      - Crash reports gave only `module+offset`, and a Release build had no PDB.
        - Release now links `ncaabb10.pdb` (12 MB, about 7 s), and the SDK's Release PDBs are
          installed.
        - `tools/symbolize.py` names each frame, down to `sub_<guest address>` for recompiled
          code.
        - `tools/package.ps1` writes a symbols zip with each package.
        - Checked with `NCAABB10_TEST_CRASH`.
      - A Debug build printed 2675 harmless SIMDe vectorization warnings; now 0.
      - Visual Studio's vcvars printed a `vswhere.exe` error on every build; hidden.
    - **Open:** no CI (it could build the SDK, but not the game, which needs `default.xex`).
      `symbolize.py` is untried on a Linux crash.

## 6. Player experience

23. **UX audit (2026-11-26).** The launcher, Options and the move into the game were driven
    with the keyboard and the test controller, and each screen was looked at.
    - **Fixed:**
      - The window and taskbar said "ncaabb10 [rexglue-v0.11.0.8-dev...-Release]"; they now say
        "NCAA Basketball 10".
      - The SDK never hides an idle mouse cursor, so one stayed over the game in fullscreen. It
        now hides after 3 seconds without moving (`ui.cursor_timeout`). Not looked at by eye:
        the test screenshots don't show the cursor.
      - Options had no way to quit; a fullscreen player needed Alt+F4. It now has **Quit
        game...**, in game only.
      - A setting marked * that waits for a restart said nothing more. Options now lists them
        ("Restart to apply: Anti-aliasing.") with **Restart now**, which goes straight back
        into the game. Render resolution and anti-aliasing take a change at once in the
        settings but use it only from the next start, the launcher included; the list covers
        those too. (Anti-aliasing applies at once since item 37.)
      - Nothing undid a bad combination of options. **Reset all...** empties the options file
        (keeping the game folder and the player name) and restarts.
      - In game, Restart, Reset and Quit ask first, with the cursor on Cancel; B cancels, and
        the cursor goes back to the button that asked.
      - Volume and deadzones showed raw numbers (1.00, 0.00); they show percentages now.
        Aspect ratio, texture filtering, render path, volume and the deadzones have tooltips.
        Render path's says Accurate ran at 13-50 fps.
      - In game, Options says the game keeps running behind it.
    - **Checked:**
      - FXAA changed in game: the line appeared. Cancel, then Restart: a new process about
        1 s later, which skipped the launcher.
      - In that process, Quit game ended it.
      - Reset all from the launcher emptied the options file and opened the launcher again.
      - Linux builds with 0 warnings; it was not run.
    - **Open:**
      - Options can't pause the game: the SDK has no pause for the title's threads.
      - The launcher's Esc quits at once, without asking. Nothing is lost there.

24. **Controllers and graphics cards (2026-11-26).**
    - **Fixed (graphics cards):**
      - The SDK renders on the first hardware adapter Windows lists (Direct3D 12), or on the
        first Vulkan device with the features it wants. On a laptop that is usually the card
        built into the processor. The game now lists the cards before the renderer starts and
        hands it the high-performance one (`src/graphics_cards.cpp`): DXGI's high-performance
        order on Windows, the first dedicated Vulkan device elsewhere. Only that card is probed
        for Direct3D 12, so startup costs about 40 ms more (three warm runs each way: 719-725 ms
        against 754-786 ms to the Direct3D device).
      - Options has **Graphics card** when there is more than one, with the card in use in its
        tooltip. The choice is kept by name, so a card added later or a new listing order
        doesn't move it. A card that is gone or cannot run Direct3D 12 falls back to the fastest.
    - **Fixed (controllers):**
      - Options lists which controller is which player (as the input system assigned them, by
        make), plus the keyboard on player 1.
      - In game, a notice for a controller connecting (with its player) or disconnecting, and
        one for a battery at 10% or less.
      - Options and the launcher name the buttons as the first controller labels them: Cross
        and Circle, Options and Create on a PS5 pad; +, - and Home on a Nintendo pad.
      - **Test** next to Vibration rumbles every controller.
      - **All controllers are player 1** (`hid.shared_pads`, after a restart).
      - Options has a frame rate counter (fps and frame time, top right, in game).
      - Choosing the value a restart-bound setting started with clears it from "Restart to
        apply" again.
    - **Checked (Windows, Arc A750 + UHD 770):**
      - Automatic took the A750. Graphics card set to the UHD 770 by controller: "Restart to
        apply: Graphics card", and the next start rendered on the UHD 770 (log: DXGI adapter
        UHD 770).
      - A card name that isn't there fell back to the A750, with a warning in the log.
      - A second test controller plugged in during the intro: "Controller connected: Test
        controller (player 2)". Options listed players 1 and 2. Unplugged: "Controller
        disconnected".
      - Test rumbled the test controller (log: rumble 40960, then 0 after 400 ms).
      - The counter read 61 fps / 16.5 ms. With it showing, ImGui wants the keyboard for one
        frame as the launcher closes, then never in game, also after Options opened and closed.
      - Linux builds with 0 warnings. Under WSL (llvmpipe only) the Vulkan listing skipped the
        CPU device and left the choice to the SDK; the launcher ran.
    - **Open:**
      - No real controllers were tried: PlayStation and Nintendo names, battery and player
        lights are untested.
      - No laptop was tried; Vulkan on a Linux PC with two cards is untested.
      - The SDK names Vulkan's setting `Config::gpu.vulkan_device` in its log; it is
        `gpu.vulkan.device`. (Fixed in item 27.)

25. **Second pass: review of item 24, startup failures (2026-11-26).** An independent review read
    the item 24 commit; its findings were checked against the SDK and fixed.
    - **Fixed:**
      - The fastest card went in at the title layer on every start, so one F4 "Save to config"
        wrote its index into `ncaabb10.toml`, where it beat any later choice in Options and, if
        that card went, kept the game from starting. A choice from Options now goes in above
        the config file, and the fastest card is set only when the renderer would not take it
        anyway (on this PC it is left at its default).
      - `ncaabb10.graphics_card` is read before the config file and the command line load, so it
        is now left out of F4's save and Options shows the choice the run actually used.
      - The "Controller connected (player N)" notice took N from SDL, which numbers pads its own
        way; it now asks the input system, which assigns the players.
      - With no card that runs Direct3D 12 the SDK aborted, and the player got a crash report
        ("ReXGlue", SIGABRT). New SDK patch (`d3d12-adapter`): the provider fails like the Vulkan
        one does, and a `gpu.d3d12.adapter` index that is gone falls back to a card that works.
      - A failed start showed the SDK's box, titled "ReXGlue", in developer words ("modules
        failed: module 'rexgpu' failed to init, ..."). The game now shows its own box, titled
        "NCAA Basketball 10", saying what is wrong, what usually fixes it, and where the log is.
      - When the audio system can't start (Windows Audio service off, no sound server) the game
        refused to start ("no audio driver is available"). It now runs silent, and a notice says
        so for 10 s.
    - **Checked (Windows):**
      - `--gpu.d3d12.adapter=9`: before the patch, the abort and the "ReXGlue" crash dialog; with
        the patch and the in-between build, the new box (looked at); with the fallback, the game
        starts on the A750 and logs the fallback.
      - `adapter = 0` in `ncaabb10.toml` with the UHD 770 chosen in Options: the game ran on the
        UHD 770.
      - `SDL_AUDIO_DRIVER=nosuchdriver`: the launcher showed the notice, and the game ran past the
        intro with no sound.
      - A second test controller: "Controller connected: Test controller (player 2)".
      - The eight patches apply to a clean v0.11.0 and give exactly the `ncaabb10-fixes` branch.
      - Windows and Linux build with 0 warnings. A system header update had left the Linux
        precompiled header stale; it was rebuilt.
    - **Open:**
      - The SDK's crash dialog is still titled "ReXGlue" (hard-coded in rexbase). (Fixed in
        item 28.)
      - The "no card can run the game" box couldn't be shown with the fallback in place (no card
        here fails); it was looked at with an earlier build of the same text.

26. **Third pass: keyboard in Options, 1080p, log noise (2026-11-26).**
    - **Fixed:**
      - In game, the arrow keys and Enter did nothing in Options: the launcher turns keyboard
        navigation off when the game starts (the keys are player 1's controller there). Options
        now turns it on while it is open and off when it closes. Its footer says which keys do
        what.
      - At 1080p the launcher and Options stayed at 1x: a small box with 10 px text on a TV. They
        now go 2x from a window 1000 pixels tall (1080p fullscreen or maximized), 2x at 1440p and
        4x at 4K.
      - Options grew past the display at that size, and at 720p with Keyboard controls open its
        buttons scrolled out of view. Its sections now scroll in a region of their own, the
        window follows what is open, and the buttons and hint stay in view.
      - Every boot logged five warnings for `dirinfo` files the game tries to create in the read
        only game folder (as on the console). New SDK patch (`quiet-read-only-creates`): debug
        level. A boot into the game now logs one warning (an unimplemented Xbox Live call).
    - **Checked (Windows):**
      - In game, Down three times in Options moved the focus to Aspect ratio; Esc closed it.
      - A 1920x1080 window (1061 tall inside the screen): the launcher and Options at 2x, Options
        scrolling with its buttons in view. Down 26 times with the test controller went through
        the scrolled sections to Close.
      - 720p: as before, the hint wrapped to two lines.
      - The nine patches apply to a clean v0.11.0 and give exactly the `ncaabb10-fixes` branch.
      - Windows and Linux build with 0 warnings (SDK and game).
    - **Open:**
      - The disc setup progress and saves import screens were not looked at at 2x.
      - 4x at 4K was not looked at (no 4K display here).

27. **Renderer audit, Vulkan and the log (2026-11-30).**
    - **Fixed:**
      - Vulkan (all of Linux) tore with vsync off: the SDK picks the immediate present mode
        then, while D3D12 was already set never to tear. The port now disallows immediate, so
        Vulkan uses mailbox: the newest whole frame on each refresh, like D3D12's flip model.
      - D3D12 and Vulkan shared `<title>.xsh` with different versions, so a start on one
        renderer emptied the other's shaders. The next Vulkan start logged 450
        `vertex_shader_not_found` errors and rebuilt every pipeline; a D3D12 start after a Vulkan
        one lost its shaders too. New SDK patch (`vulkan-shader-cache`): Vulkan keeps
        `<title>.vk.xsh`, and a stored pipeline without its shaders is skipped quietly, as on
        D3D12. The same patch logs the Vulkan device list as information under its real setting
        name, and the one-time "frame skipped while shaders compile" note as information.
      - A read that succeeded but took over 50 ms (a cold disk cache, WSL's `/mnt/c`) was logged as
        a warning by the port's read timing; it is information now. Failed reads still warn.
    - **Checked:**
      - Windows, alternating Vulkan, D3D12, Vulkan, D3D12 starts on one cache folder: 0 errors in
        each, and each loaded its own pipelines from the cache.
      - Windows, a Play Now game with warm caches: Vulkan and D3D12 both hold 60 fps in game; each
        log has 0 errors and one warning (the unimplemented Xbox Live call).
      - Linux (WSL, llvmpipe): Vulkan presents in mailbox mode; two starts, 0 errors, and the
        second loaded its pipelines from the cache.
      - Minimizing the window leaves the game running at the same cost (10% GPU at the menus), as
        a console keeps running; not changed.
      - The ten patches apply to a clean v0.11.0 and give exactly the `ncaabb10-fixes` branch.
      - Windows and Linux build with 0 warnings (SDK and game).
    - **Open:**
      - Mailbox on a real Linux GPU, and a Linux driver without it (FIFO relaxed then FIFO,
        which waits for vsync), are untested.
      - The only upscale filter was bilinear (720p to a 1080p display looks soft). Done: CAS
        sharpening (item 32).
      - The 30 fps pregame stretch (item 8a) and exclusive fullscreen remain as before.

28. **Fourth pass: an independent review, the crash dialog, the setup screens (2026-11-30).** A
    review of the four commits since 998455d found four defects; three are fixed, one is left as
    harmless.
    - **Fixed:**
      - In game, Options held F1, F11 and F4 back from their hotkeys: keyboard navigation claimed
        the keyboard. F1 did not close Options and F11 did not toggle fullscreen (its label says
        it does). Options now leaves the keyboard unclaimed, as the launcher does; the game still
        gets nothing, as Options blocks its input.
      - A graphics card index in `ncaabb10.toml` (F4's "Save to config" writes one) or on the
        command line overrides Automatic, while Options named the fastest card as in use. It now
        says "Automatic: overridden, see tip", and the tip names the card in use and the setting.
      - On Linux the "renderer's own pick" shortcut compared a list position with a device index;
        with Mesa's software renderer as device 0 Automatic set nothing, and the SDK, which keeps
        the loader's order on a tie, could take llvmpipe. Automatic now always sets the device on
        Linux, and takes the first other GPU when there is no dedicated one.
      - The crash dialog was titled "ReXGlue" and said "ncaabb10 crashed. The log file has the
        details." New SDK patch (`crash-dialog`): titled and worded "NCAA Basketball 10", with
        where the log is. Shown on the crashed thread it closed by itself within seconds in four
        of six test crashes (the process then ended); on its own thread it stayed for 40 s in four
        of four.
      - Esc closed Options outright even with a list open or a question asked ("Quit to the
        desktop?"), where B backs out first. Esc now closes the list or cancels the question
        first, as B does.
    - **Left:** re-picking a saved card that cannot run Direct3D 12 shows Automatic again with no
      restart flagged. True to what runs; that card is never used.
    - **Checked (Windows):**
      - In game: F1 opened Options, Down three times moved the focus, F11 went fullscreen with
        Options open (2x there) and back, F1 closed it.
      - In game at the title screen: Enter in Options opened the Aspect ratio list and the game
        stayed on "Press Start" (Enter is Start on the keyboard controller). Esc closed the list,
        a second Esc closed Options.
      - Linux (WSL): two starts, 0 errors and 0 warnings.
      - `--gpu.d3d12.adapter=1`: the game ran on the UHD 770, and Options said "Automatic:
        overridden" with the UHD named in the tip.
      - `NCAABB10_TEST_CRASH=1`: the dialog is titled "NCAA Basketball 10", says it crashed and
        gives the log folder.
      - The disc setup progress (the real ISO, stopped part way) and the saves import screens at
        1920x1080: 2x, nothing clipped.
      - The game window is per-monitor DPI aware (v2), so Windows display scaling does not blur
        it; the launcher and Options scale by window size.
      - The eleven patches apply to a clean v0.11.0 and give exactly the `ncaabb10-fixes` branch.
      - Windows and Linux build with 0 warnings (SDK and game).
    - **Open:**
      - Linux Automatic on a PC with a real GPU and llvmpipe both listed is untested (WSL lists
        only llvmpipe).
      - Display scaling at 125-200% was not tried on a real display setting.

29. **Build and run stability (2026-11-30).** A from-scratch setup and build on each platform, in
    a fresh clone with nothing set up, and a two-hour run.
    - **Fixed (three setup bugs, none seen before because the working setup was built once and
      kept):**
      - Windows: CMake took an extension-less `python3` shell shim on PATH (a Git Bash setup
        has one) for Python; cmd cannot run it, and glslang stopped configuring with "list GET
        given empty list". `check_tools.cmd` now finds the first `python.exe` on PATH (not the
        Microsoft Store alias), says to install Python when there is none, and `build_sdk.cmd`
        hands it to CMake.
      - Both: a second run of `setup_sdk` failed. Each patch was checked alone with a reverse
        `git apply`, and `quiet-file-probes` no longer reverses once `quiet-read-only-creates`
        has changed the same lines; an update that adds patches would hit it too. The scripts
        now build v0.11.0 plus every patch in a scratch index and compare the whole source with
        it: equal does nothing, clean v0.11.0 applies them, the tree the last run applied (kept
        in the SDK's `.git`) starts over from v0.11.0 with the current set, and anything else
        (edits of your own) stops with how to start over. Checked on a throwaway clone with both
        scripts: applied already, an older set replaced, a local edit refused with nothing
        changed, a clean v0.11.0 patched; the development branch reads as applied already.
      - Linux: `build_vulkan_deps.sh` built in one fixed `~/.cache` folder, and CMake refuses a
        build folder made for another source path, so a second checkout (or a moved one) failed.
        The folder is now keyed by the deps folder's path.
    - **Checked:**
      - Windows: a clone at the fix commits, `tools\setup_sdk.cmd` (SDK and Vulkan clones from
        GitHub, eleven patches, SDK build) then `build_win.cmd`: 0 warnings, and the exe booted
        to the title with 0 errors. A second `setup_sdk.cmd` said the patches are applied and
        finished.
      - Linux (WSL): the same with `tools/setup_sdk.sh` twice and `build_linux.sh`: 0 warnings;
        the second setup said applied already; the game booted with 0 errors and 0 warnings
        (mailbox present mode).
      - A two-hour run (`NCAABB10_PERF=1`): a Play Now game to the post-game menu, Rematch, a
        second full game, then 19 minutes on the post-game menu, in one process. 0 errors; one
        warning in 4407 log lines (the unimplemented Xbox Live call). Handles about 1430 and 68
        threads throughout. Private memory 1705 MB at tip-off, 1774 MB after the first game,
        1808 MB after the second, flat on the menus. The second game, with nothing else
        running, averaged 58.3 fps; 20 of its 38 five-second windows under 45 fps sat at 30, the
        game's own pacing of presentation scenes (item 8a). The post-game menu held 60.7.
    - **Open:**
      - Whether memory keeps growing by about 34 MB a game over more games (texture and
        pipeline caches filling, or a leak); a three-game run would tell.
      - The first hour of the run shared the CPU with the two from-scratch builds; its frame
        times are not a clean measurement.
30. **Game build audit (2026-12-01).**
    - **Found and fixed:**
      - The SDK's configurations install side by side but share one set of headers, the last
        install's. After an SDK change, `build_sdk.cmd` rebuilt Release only, and the Debug
        build left from before still passed `build_win.cmd`'s check. Here the Debug libraries
        were from 2026-11-25 and the headers from 2026-11-30: the Debug game built and linked
        with no warning, then crashed 0.2 s after start (an access violation, before the
        launcher). `build_sdk.cmd` and `build_sdk.sh` now stamp each configuration with the SDK
        source it was built from (the commit and a hash of the uncommitted changes), and
        `build_win.cmd` and `build_linux.sh` refuse a configuration whose stamp differs from the
        headers' and say which to rebuild. An SDK installed before the stamps has none and is
        not checked.
      - A running game holds its exe open, so the build ran to the end and failed at the link
        with a linker error that did not say why. `build_win.cmd` now checks first and says to
        close the game.
      - `tools/package.ps1` ran `python` from PATH, which may be the Microsoft Store alias; it
        now picks a real `python.exe` as `check_tools.cmd` does.
    - **Checked:**
      - Windows: a no-op Release build takes 9 s (configure, codegen's up-to-date check and
        the git stamp). The stale Debug SDK was refused; rebuilt, the Debug game booted into
        the game with 0 errors over 90 s. A build with the game running was refused before
        anything ran, and the probe leaves the exe's timestamp alone. The packed zip unpacked
        elsewhere started with 0 errors and opened the launcher.
      - Linux (WSL): no stamps, matching stamps, a faked mismatch (refused) and restored, with
        0 warnings.
    - **Not changed:** the Debug SDK build's own warnings (glslang's CMake deprecation and dev
      warnings, and four LNK4255 for duplicate object names in FFmpeg and rexgpu-xenos-base)
      are upstream and Debug-only. The Linux build folder also holds `libTracyClient.so`, which
      nothing in a Release build loads; there is no Linux package script to leave it out of.
31. **Audio audit (2026-12-01).**
    - **Added:**
      - Every log names the output device at start: its name, the SDL driver, channels, rate,
        buffer, and whether the game's 5.1 mix goes out as 5.1 or folded to stereo. Nothing in
        the log said this before, so a report of crackling or of no sound could not be read.
      - `NCAABB10_PERF=1` adds a "perf audio" line every 5 s: underruns, latency from the
        game's submit to the device, queue depth, channels out.
      - `tools/audio_check.py` rewritten. The old one looked at three channels and counted
        sample-to-sample jumps over 0.5, which in this capture were all loud speech, not clicks.
        It now gives all six channels, samples held at a ceiling, the stereo fold with the
        `apu.gain` headroom left, dropouts (silent frames inside a sound), a 10 s timeline and an
        optional time range; 14 s for a 3.5-minute capture.
    - **Measured (Windows, Realtek speakers through WASAPI, stereo, a boot into a Play Now game):**
      - Underruns: 94 at boot, before the game's first frame, then 0 through boot, menus, the
        30 fps cutscenes and a 157 ms frame hitch. The same on Linux under WSLg.
      - Latency from submit to device 42.5 ms, steady: the queue sits at its limit of 8 frames
        (`apu.max_queued_frames`), plus the device's 480-sample (10 ms) buffer. Left as is: the
        picture has its own two to three frames of latency, so sound trails it by tens of
        milliseconds at most.
      - In game the front channels average -19 dBFS and the commentary channel -15. The stereo
        fold peaks at -2.0 dBFS with nothing clipped, so `apu.gain` up to 1.27 is safe there
        (Options warns above 100%).
      - The commentary channel sits on a hard ceiling at exactly 0.891251 (-1 dBFS) for 506 ms
        of 113 s; no other channel reaches it (they peak at 0.86-0.88). The XMA decoder's
        conversion is standard (scale by 32767, saturating), so this is the game's own output
        clamp. Whether the commentary runs as hot on a console is open (item 12).
      - No dropouts in the capture.
      - The SDK tells the game "analog surround" for a stereo device and "Dolby Digital" for a
        5.1 one; the game mixes 5.1 either way.
    - **Found and fixed: Linux stopped at the first loading screen under WSL.** It stayed on
      "LOADING...", silent, reading nothing after its first 5 s (on 2026-11-24 it reached the
      title). Not audio: the same with `--apu.driver=none` and with no device.
      - Ruled out: the 11-24 game source builds and stops the same way against today's SDK; so
        do fresh `user` and `cache` folders, the old Vulkan present mode and no shader cache.
      - The cause, under gdb: the loading screen's main loop (`sub_827A91A8`) holds the critical
        section at guest `0x831FC6C8`. Every 500 ms of guest time it leaves it, draws a frame
        and enters it again (`sub_82779F38`); gdb counted 14 of these in 7 s. A loader thread
        (`XThreadF31FD6C0`) waits on that section and never got in. The SDK's POSIX auto reset
        event left a set signal for whichever thread checked first. Leave set it for the queued
        loader, then the main thread, entering again at once, took it first, every time. Windows
        (native events) and the console hand the signal to a thread already waiting. 11-24 was
        luck of timing: nothing in the race changed since.
      - Fix: `patches/rexglue-sdk-0.11.0-event-handoff.patch`, `threading_posix.cpp` only.
        Setting an auto reset event hands its signal to the longest registered waiter that one
        object satisfies. A thread that stops waiting before taking it passes it on. Waits that
        do not register (non-alertable single waits) can no longer take a signal handed to
        another. A new unit test checks that a newcomer's wait times out while the queued
        thread wakes. The 12 `[posix_wait]` tests pass five runs out of five. Without the change
        the new test fails, as it should. The rest of the SDK suite gives the same results with
        and without the change for three fixed test orders (`--rng-seed 1`, `2` and `3`, the same
        binary with either `librexbase.so`). Under WSL that suite fails either way:
        - 9-52 failed cases, depending on order;
        - a SIGSEGV in the kernel title tests (`title_runtime_test.cpp:90`), which Catch2 then
          reports without end: 45 GB of log in 10 minutes.
        That is upstream's to look at (it does not touch the game).
      - After it: the game loads past that point (`HDDCache` and the movie threads start, 23
        threads against 14) and shows the title screen with PRESS START at 45 s and 70 s. The one
        error in its log ("indirect buffer failed to execute a packet") came as `timeout`
        ended the title. Windows is unaffected: it does not build this file.
32. **Renderer: sharpening (2026-12-01).** The game draws 720p, and the SDK scaled that to the
    window plain bilinear, so a 1080p display looked soft (item 27).
    - **Added:**
      - SDK patch `cas-sharpening`: a third present effect beside bilinear and dithered bilinear,
        the scaling filter of AMD FidelityFX CAS (MIT; its notice is in the packaged
        `THIRD_PARTY_NOTICES.txt`), written as an HLSL shader for Direct3D 12 (`fxc`, SM 5.1) and a
        GLSL twin for Vulkan (`glslangValidator`; the Windows SDK's `dxc` has no SPIR-V output).
        `tools/bytes_to_header.py` writes the bytecode headers. It shares the bilinear effect's
        bindings, with one more constant. `gpu.xenos.present_sharpness` (0-100) picks it and is
        read every frame.
      - Options > Display > Sharpening, a slider that applies at once; the port defaults it to
        50%. Off is the old bilinear.
    - **Checked:**
      - Windows, 1920x1061 window, title screen, 0 against 80: edges, text, hair and lettering
        crisper with no halos; 80 brings out grain in dark gradients, hence 50.
      - D3D12 and Vulkan on Windows at 80 match (mean difference 0.16 of 255).
      - Into a Play Now game at 1080p at 0 and 50: the same frame times (the pregame stretch at
        30 fps, then play), the score bar clean at 2x zoom, no errors.
      - Options: the slider shows 50% by default; typing 0 (Enter, 0, Enter) turned it Off on the
        next frame and saved `present_sharpness = 0`.
      - Linux (WSL, llvmpipe, 1280x720 at 1:1): builds with 0 warnings and reaches the title.
    - **Open:** a real 4K display (a 3x upscale, where CAS is past its design range) and how the
      sharpening looks to players over a full game.
33. **Dynasty audit (2026-12-01).** Windows, Direct3D 12, Release, the virtual controller.
    - **Checked, all working, no errors or new warnings in the log:**
      - Loading the saved Dynasty (North Carolina, 2009-10, week 1) from Game Modes > Load.
      - The hub, the Dynasty menu, the calendar, Today's Games, the ESPN.com stories.
      - Simulating the whole 2009-10 season from the calendar, a month at a time:
        - the in-season prompts (recruiting ending, the end of the season period, the contract
          extension);
        - the conference tournament and the CBS Selection Show (65 teams, seeds, bids, the tip
          sheet);
        - the NCAA Tournament through the final;
        - the offseason calendar to its end, Start New Year, and the 2010-11 preseason (Maui
          invitation, ESPNU preview, roster aged a year, new schedule).
      - Saving to a new slot through the game's own name keyboard, the autosave, and a cold start
        that loads the 2010-11 save back to week 1 with its schedule.
      - Memory 707 MB to 739 MB over the season (item 11).
    - **How long it takes:** the regular season simulates in about 3.5 minutes of calendar sims,
      postseason and offseason about 2 more. The game sims at its own pace: 0.8 cores busy against
      0.68 idle, so it is not waiting on the CPU and a faster PC will not shorten it.
    - **The game's own behavior, not the port's:**
      - The calendar pages ahead only one month past today (LT/RT). Moving the cursor past the
        last row turns the page, which also reaches a sixth week (31 January 2010) the five-row
        grid cannot show.
      - Crossing into the offseason and into the new year deletes the old season's mail, box
        scores and tournament results, after a prompt.
      - Each save, the autosave too, gets a new folder (`DYNASTY_0 <UTC time>`) and the old one is
        removed.
    - **Fixed since (2026-12-13):** a "LOADING" box under the bottom ticker stayed on every
      screen for the rest of the session in some boots. It is the shootaround's status box, which
      should change to "PRESS START FOR MENU" when the front end has loaded and go away on the
      menu. The game's bootflow UI handler (`sub_828AD200`) shows the box on message 12 (the
      shootaround starts while the front end load is flagged as running) and ends it on message 13
      (the load is done), but message 13 does nothing unless the box is already up, and nothing
      orders the two. When the load finishes first, 13 is dropped and 12 puts up a box nobody
      takes down. Boots go either way: 12 about 120 ms before 13, or 13 about 10 ms before 12.
      What tips it is not known. An early START press was suspected at first and is not it: boots
      with and without one have had both orders.
      `src/bootflow_fix.cpp` remembers a 13 that found no box and sends it again right after 12,
      the order the handler expects; the log says `bootflow loading box shown after the load
      completed` when it does. `NCAABB10_BOOTFLOW_FIX=0` turns it off. Checked with both orders:
      the menus and the Dynasty hub, no box. The cache and online leads were wrong: the
      `FileCopier` thread ends at once because its copy list is empty, which is the game's normal
      path.
    - **Fixed since (2026-12-14):** the Load screen's heading read "NCAA BASKETBALL 10 PROFILE" over
      a list of exactly two Dynasty saves. A bug in the game's own menu script (`updateListDone` in
      `saveload/load.big`): with more than one file it asks the row control which row is selected
      before it fills it, gets nothing, and looks up the name of an undefined save type, which the
      game reads as 0, the profile. Moving the highlight corrects it only with more than two files.
      `src/save_list_fix.cpp` answers an undefined type with the first save's type. Only the heading
      was wrong; loading always used the right save. Checked with two saves: "MY DYNASTY".
    - **Fixed since (2026-12-14):** the first ESPN.com story after a first Dynasty load had a black
      picture. The picture (a posed player over a background) is drawn into a texture for a single
      frame, and the SDK skips draws whose pipelines are still compiling
      (`gpu.xenos.async_shader_compilation`), so with no pipelines stored from an earlier run
      nothing was ever drawn in it. Not rare: every run tried with an empty shader cache had it,
      on Direct3D 12 and on Vulkan, so a fresh install should too. `src/pose_redraw.cpp` has the game draw the picture twice more before using it
      (about 40 ms), which is enough because both renderers finish the waiting pipelines at the end
      of a frame's submission; `NCAABB10_POSE_REDRAW=0` turns it off. Checked on Windows with an
      empty shader cache, both renderers: black with it off, drawn with it on; and a second story
      after simulating two weeks (Direct3D 12). On Linux only the boot was checked.
    - **Open:** other pictures the game draws only once would have the same problem on a first
      run; none is known.
34. **Three SDK fixes from NCAA BB Forever (2026-12-14).**
    [NCAA BB Forever](https://github.com/dcmpbass/ncaabb_forever) by dcmpbass is an independent
    Linux port of the same game. Its `sdk-patches/` (BSD 3-Clause, for ReXGlue 0.10.1) fix three
    bugs that 0.11.0 still had. Ported here with credit; its other SDK fixes were already covered
    by patches of ours.
    - **`physical-view-read`** (its 0003): a file read failed when its pages were committed through
      another view of physical memory, and the game answers that with its disc error. The
      `physical-heap-release-race` patch had already removed the one cause seen here, so this is a
      second line of defense. Such a read now logs `pages not committed in this physical view`.
    - **`vulkan-stencil-bit`** (its 0002): without `VK_EXT_shader_stencil_export`, copying a depth
      buffer set every stencil bit. The game makes such copies all the time, about 700 a second.
    - **`content-aggregate-common`** (its 0001, the half about content): a list of the content of
      no profile had every item twice. Never seen in this port's menus.
    - **Checked:**
      - The first and the last have SDK unit tests, which fail without the fix and pass with it.
        The SDK's kernel, XAM, file and GPU tests otherwise fail on the same 30 checks, and crash at
        the same test, with and without the three patches.
      - The stencil fix on an Arc A750 with the extension switched off in a throwaway build: the
        copy shader had no bit test and discarded nothing without the fix, and has both with it. A
        Play Now game drew right, but it looked right without the fix too.
      - Windows and Linux build with 0 warnings. Windows, both renderers: two Dynasty saves listed
        once each, loaded to the hub, no errors and no read warnings. Linux (WSL): the title.
    - **Open:** a real GPU without the extension. Other uses of the stencil may show a difference.
35. **Tour of the game modes, and two fixes (2026-12-14).** Windows, Direct3D 12, Release, the
    virtual controller. No run logged an error.
    - **Fixed: photos and clips saved from Instant Replay were noise.** The game has the GPU copy
      the picture into a texture and reads that with the CPU. The SDK leaves such copies on the
      graphics card (`gpu.xenos.readback_resolve` is `none`), so the encoder got stale memory.
      `src/capture_readback.cpp` sets it to `full` from the moment a picture is asked for until it
      has been read, so nothing else pays for it. `NCAABB10_CAPTURE_READBACK=0` turns it off.
      - Checked: a photo and a clip saved on Direct3D 12, on Vulkan, and on Direct3D 12 at 2x
        resolution, and the pictures taken out of the saved files. The ones at 1x on
        Direct3D 12 also open in My Highlight Reel, where the clip plays; the other clips were
        judged by their thumbnail only. The setting is `none` again after a photo and
        after a canceled clip.
      - Photos and clips saved before the fix stay noise.
    - **Fixed: My NCAA > EA Sports Extras > Achievements did nothing.** It asks the console for its
      achievements screen, and the SDK's export is empty. It now opens a list of the port's own (also
      on F7, in place of the SDK's), with the game's icons, that a controller can scroll and close.
    - **Not faults of the port:** Rival Challenge and ESPN On Demand need Xbox Live and say so; Xbox
      Live Marketplace opens nothing. The dark blue spot in the top left corner of the legal screen
      has exactly the color of the Notre Dame logo's border there, and is one texel of a texture
      stretched over the screen: most likely the game's own art. Not compared with a console.
    - Linux (WSL) builds with 0 warnings and reaches the title. Neither fix was tried there.
36. **First start without shader hitches, and two smaller fixes (2026-12-14).** Windows, A750,
    Release.
    - **How a first start was measured.** The graphics driver keeps its own shader cache per
      program, so an empty `cache/` alone is not a first start. These runs used a copy of the game
      under a name the driver had not seen, with a new cache folder: boot, menus, team select,
      tip-off and the first plays.
    - **Fixed: freezes while shaders compile.** A first start compiled 155 to 163 pipelines in the
      middle of things. `src/shader_seed.cpp` now fills a new cache before the game starts, from the
      player's own files (README, "app.cache_root"), and the SDK compiles it all at the launch.
      - Direct3D 12, same build, one after the other while another program used the computer: the
        long frames after the boot were 505, 739 and 531 ms without it, and 132, 94 and 94 ms with
        it. No pipeline was compiled during play.
      - The cost is a 2.4 to 2.8 s wait at the first launch with nothing else running, about 11 s
        on Vulkan (Intel's Windows driver), with a message on screen. Later starts take under
        0.1 s for it.
      - The list has 325 shaders and 222 pipelines for Direct3D 12, and 198 for Vulkan. A tour of
        the menus, the player and coach editors and a full game at another arena needed nothing
        more on Direct3D 12. Not toured since: the tournaments and Dynasty games. A shader that is
        not in the list compiles when it is drawn, as before.
      - Audited: the list holds where each shader is, checksums, the pipelines' hashes and render
        states, and the words Direct3D fills in, all in vertex fetch instructions except three zeros
        of padding. One shader whose nearest copy in the files differed in four arithmetic words
        (shader code) was left out; the tool now refuses such a match, and
        `tools/shader_seed.py --check` proves the list from the game files alone. A run of a copy
        with default folders wrote only `cache/`, and left a copy of the saves and the options file
        byte for byte the same. A cache file it cannot read, such as one another copy of the game
        has open, is left alone.
      - Checked: a second start adds nothing; caches from older runs, and ones cut short by a crash,
        are completed; 2x resolution; `NCAABB10_SHADER_SEED=0`.
      - Left: one long frame, 106 to 363 ms over three runs, during the first load into team
        select. Most likely the SDK compiling its own depth copy shaders on demand; not confirmed.
        A warm start does not have it.
    - **Fixed: the launcher could miss a quick controller press.** It drew 10 frames a second, and a
      button held for 80 ms fell between two of them in about one start in four. Now 60 (SDK patch
      `idle-overlay-rate`); 8 starts of 8 took the press.
    - **Fixed: the game's clock could run fast** (SDK patch `guest-clock-rate`). 18% with eight
      threads reading it without pause, in a unit test. How far it was off in the game was not
      measured.
    - **Fixed: play ran at 60.7 fps, not 60, and motion stuttered.** With `gpu.vsync=false` the
      SDK signalled the vblank every millisecond, so the game paced play on its own timer (60.7
      even with a 50 Hz refresh set). Against a 60 Hz display frames landed anywhere in the
      refresh: a probe of present times against DWM's vblank found 60-130 refreshes in 5 s
      without a new frame in long stretches of a CPU game, and the variable refresh monitor
      wandering between 61 and 67 Hz. SDK patch `real-vblank-option` adds
      `gpu.xenos.unlock_vblank_without_vsync`; the port sets it off, so the game gets the
      console's 60 Hz: 39 of 39 play windows had 300 frames for 300 refreshes, presents within a
      tight band of the refresh. Cost, in three pairs of CPU games: 0.7-1.5% of play frames over
      33 ms against 0.2-0.8%, since a frame over 16.7 ms now waits a refresh. Options > Graphics
      > Steady 60 Hz pacing switches it. Timing the vblank from the monitor instead was worse (11
      refreshes per 5 s without a new frame: the variable refresh followed the game). The timer
      drifts slowly against the display (about 7% of a refresh in 30 s), so its frames cross the
      refresh edge every few minutes; not seen to cause more than a hitch or two.
    - **Play after the change, measured from inside the renderer** (temporary probes, not
      kept). 900 game frames copied at the swap: no frame repeated, and on every panning frame
      the camera moved within 3% of its neighbours' step, so the game steps motion evenly.
      Timing of the GPU command thread per frame in a 4 minute CPU game: about 3.3 ms of draws,
      2.3 ms of other packets, under 1 ms for the swap, and about 10 ms waiting on one word of
      memory the game writes (`1FC9B006`, its flip go-ahead; the normal pacing wait). Only two
      play frames ran long on their own, 50 and 67 ms, each with 34-45 ms spent in draws (one
      off work inside a draw, probably a new texture). Every other long frame was a loading
      screen or one of the game's 30 fps scenes. Spinning GPU waits instead of sleeping them
      changed nothing measurable (1.39% against 0.72-1.49% of frames over 33 ms).
    - **Open: the first team-select visit stalls about 250 ms** on a new driver cache: the SDK
      builds 14 of its own render target transfer and dump pipelines in one frame, 15-22 ms
      each (timed with a temporary log). They are SDK shaders, so the game's list cannot carry
      them; building them in parallel needs `GetOrCreateTransferPipelines` split from its shared
      scratch buffer. Later starts take them from the driver's cache.
    - Linux (WSL, software Vulkan): builds with 0 warnings, fills a new cache with the Vulkan
      list, and reaches the title. Not played further there.

37. **Post-processing audit (2026-12-15).** Windows, A750, Direct3D 12, Release. The path from the
    game's frame to the window: the gamma ramp (a compute pass), FXAA when on (another), then the
    picture scaled to the window, with sharpening by default.
    - **Read and checked:**
      - The game presents 8_8_8_8 at 1280x720 (a temporary log at the swap, not kept), so the
        256 entry gamma table applies, and the frame is 8 bit before scaling. Sharpening takes
        the place of dithering, but there are no extra bits to dither here: nothing lost.
      - The sharpening shader against AMD's CAS scaling filter: the same taps, lobe, contrast
        thinning and weights.
      - Both renderers create the FXAA pipelines at start and the FXAA input texture when first
        needed, so the effect can change between frames.
    - **Fixed:** Options > Anti-aliasing waited for a restart (marked *): the SDK read the setting
      once, at start. SDK patch `swap-effect-live` reads it at every swap, as the sharpening is.
      The Options label loses its * and its place in the restart list. Also drops a Direct3D 12
      swap call whose result was unused.
    - **Checked:** a CPU game, paused (a still picture). FXAA on in Options: edge contrast down
      9% on the next shot, while two shots without a change differed by 0.02 of 255; FXAA off
      again: back to the first shot's edge contrast (19.61 against 19.57). The log
      recorded the option set to `fxaa`, then `none`; no errors. 22 patches rebuild the SDK
      branch's tree exactly.
    - Not built on Linux after this change; it touches no Vulkan or platform code.

38. **CPU audit, and what other ports offer for animation and timing (2026-12-15).** Windows, A750,
    Direct3D 12, Release. CPU-vs-CPU games with `NCAABB10_PERF=1`, 4 minutes measured each; "play"
    is the 5 s windows that average under 25 ms a frame.
    - **CPU:** about 0.25 cores of real work in play; the rest is GPU emulation and waiting. The
      sampler credited every cycle of a thread to the wait it was found parked in; it now counts
      those apart (`src/sampler.cpp`: "N% more sampled waiting").
    - **Fixed (SDK patch `wait-without-spin`):** the GPU's register-wait poll no longer ends each
      sleep with a 250 us busy wait, and the guest thread CPU time is read from the OS at most every
      4 ms (it was a quarter of a yielding thread's CPU). Play: 1.21 to 1.12 cores, no loss of
      smoothness. New setting `runtime.precise_guest_sleep` (default on): off, the game's own
      sleeps drop the busy wait too, about 0.05 cores less, but the frame p95 rose 0.27 ms, so it
      stays on.
    - **Fixed (`src/present_flip.cpp`):** the game's Direct3D present flips a late frame at once
      only if it is less than 8% of a vblank late; otherwise it waits for the next vblank, and a
      frame a little slow shows for 33 ms. `NCAABB10_IMMEDIATE_FLIP=0` turns it off.
      **Corrected the same day:** the first count (2 to 4 hitch windows in every game without the
      fix, none with it) took the edges of the game's 30 fps cinematics for hitches in play: a 5 s
      window that is partly cinematic averages under 25 ms and holds 35 to 51 ms frames at the
      switch. Counting only windows with no 30 fps neighbour,
      seven games without the fix had four hitch windows (about 30 frames over 33 ms, up to 39 ms)
      and three games with it had none. The fix stays on: it is right in principle and costs
      nothing measurable, but real hitches in play were already rare, so it is not the answer to
      the freezes reported after scores.
    - **Checked, nothing to do:**
      - The game asks for interval 2 (30 fps) in some presentation scenes, 10 to 45 s at a time.
        Forcing interval 1 there (the NCAA BB Forever port's other switch) kept them at 30.2 to
        30.4 fps and the same length: a second limit in the game holds them, not the vblank.
      - The animation database's load-on-demand bank call (named in the NCAA BB Forever decomp):
        one call over 1 ms in a game, 1.6 to 1.8 ms at the start, so it causes no stalls in play.
      - With a filled shader cache, no draw was skipped for a pipeline still compiling (a
        temporary counter at the Direct3D 12 draw, not kept).
      - The NCAA BB Forever port's six SDK patches are all in this port's set already (dcbz,
        texture watch race, physical heap release race and the three it credits). Windows' timer
        resolution: the SDK asks for 1 ms at start, so the 15.6 ms timer grid LARecomp reported
        does not apply.
    - 23 patches rebuild the SDK branch's tree exactly. Options file and saves unchanged by the
      tests. Not built on Linux; the SDK change has a POSIX side (the polling sleeps call the
      existing ones).

39. **Animation and rendering check (2026-12-15).** Windows, A750, Direct3D 12, Release, CPU-vs-CPU
    games. Looking for the player freezes after scores and the "subtle rendering issues".
    - **Rendering against the exact path:** in-play shots with the default `rtv` path, with
      `depth_float24_convert_in_pixel_shader` and `depth_float24_round` on, and with `rov` (the
      SDK's exact EDRAM emulation). The speckled shadows around players' feet and the dot pattern
      on the painted floor look the same in all three, and the shoes have no contact shadow at
      tip-off in all three: that is the game's own dithered shadow, not an emulation fault. The
      title and attract screens under `rtv` and `rov` differ only in their animated flares and
      blinking text (the static art matches to the pixel; `rov` runs a screen behind, being slow).
    - **Draws skipped while pipelines compile:** none in play with a filled cache, and one in a
      whole game with a brand-new cache (the shader list seeds 222 pipelines at start). So a
      player is never left undrawn or unposed for that reason.
    - **Memexport (vertex shaders writing posed vertices to memory):** this game draws none, so a
      skipped skinning pass cannot freeze a player in a stale pose.
    - **The 30 fps scenes** (shots every 3 s matched to the switches): the pre-game intro and
      tip-off setup, a stoppage with a player card, and halftime (stats and recap screens). The
      switch in or out holds a frame or two of 35 to 51 ms, which may read as a stutter.
    - **Not found:** a cause for single players freezing for a few frames after a score. The whole
      picture holds 60 fps in play, the shaders and the posing are ruled out above, and the
      on-demand animation loads take under 2 ms. A clip from a player would show whether it is
      the game's own animation behaviour (reviews of the original mention odd animations) or
      something here.
40. **Second animation and rendering pass (2026-12-15).** Same setup. Still after the post-score
    freezes, with no clip yet.
    - **Disc reads in play:** about 10 a second, 2 to 11 ms of reading in all per 5 s. The game
      is not waiting on the disc in play.
    - **CPU:** 0.4 to 1.3 cores in play, so no guest thread is starved.
    - **Occlusion queries:** the SDK answers each one by submitting the GPU work so far and, when
      the card has not finished, a fixed 1000 samples. A probe counted none from this game, in menus
      or in play, so that path does not touch it.
    - **Memory the GPU watches:** read the SDK's write watches and its recovery of stale page
      protection (10 to 20 thousand recoveries a game). A page the GPU watches stays read only in
      each view, so a game write always reaches the GPU's invalidation; the recoveries are pages
      left read only after the watch ended, which cost under half a second a game. No path found
      that would draw a player from stale bone data.
    - **Shots in play:** 900 shots of the game window back to back (about 9 a second, 100 s of
      play) in each of two games, around the baskets. One basket in the first game was followed by
      an 861 ms frame, and the shot taken over it took 3.1 s; the second game had several baskets
      and nothing over 72 ms. About 40 minutes of earlier CPU-vs-CPU play without the shots never
      had a play frame over 170 ms, so the shots themselves (PrintWindow with full content) are the
      likely cause. Players at 9 shots a second showed nothing frozen.
    - **Long frames are now logged** (`src/perf.cpp`, always on): a frame over 100 ms after at
      least 2 s of steady 60 fps gives "a N ms frame after S s at a steady 60 fps". The 5 s perf
      lines show only each window's worst frame, and the 861 ms one showed there only as
      "1 frames over 33.4 ms". Checked by pausing the game three times for 300 ms in play: three
      lines (323 to 343 ms), and none from menus, the load, the intro or 3 more minutes of play.
      A player who sees a freeze can now find it, or its absence, in the log by the time.
