# Kodeck Racing 3.2 · Bay Seven

Open KodeckRacing.ino with its sibling files in Arduino IDE. Read START_RU.md for controls, the ESP32-S3 profile, tuning and benchmarks.

Garage X opens the full-screen studio. The stick orbits and changes height, L/R cycles cars, A hides the interface and B returns. Settings R opens MAX, FAST and adaptive rendering. Main menu Y opens the eight-chapter story and X opens the wireless duel lobby.

The generated models and material maps are checked in. Run tools/generate_models.py and tools/generate_textures.py from the project root after editing the generators. Tests use a host framebuffer with mocked input, persistent storage, hardware and radio.

## Earlier release notes

# Kodeck Racing v3.0 — Cycle profiling and packed road writes

- ENGINEER page selector now cycles TOTAL → STAGES → CYCLES → TOTAL. Toggle CYC ON to collect the last 32 actual race frames (not menu or AUTO TUNE). Both cores have separate columns, in thousands of elapsed processor cycles per frame. Actual CPU frequency is shown using Arduino ESP.getCpuFreqMHz(). Timing uses ESP.getCycleCount() on Xtensa, with wrap-safe unsigned subtraction. Includes interrupts and task preemption; not an instruction count. Host tests use elapsed nanoseconds internally and display microseconds instead. Columns can overlap in real time; do not sum them to derive FPS.
- CYCLES is OFF by default at boot; toggle clears both rolling windows. CLEAR resets the windows too. Run a race for at least 32 rendered frames, pause, open Settings → DIAG → CYCLES. Turn profiling off before ordinary FPS benchmarks. AUTO TUNE is unchanged and does not collect cycle samples.
- Stage boundaries: sky, road geometry/UV prep, road surface (including texturing and fallback), props (walls, start line and roadside scenery), vertex projection loops, face setup (smooth queue and bins or flat sorting), raster (including blocked clear/commit; sequential smooth face prep included), standalone car composite. Not exhaustive of total CPU activity; sync, HUD, physics and display are still in TOTAL/STAGES. Per-core time can overlap; hardware frequency may affect conversion to milliseconds.
- Road texture writes one packed 32-bit word per pair on a 4-byte aligned destination; unaligned destinations use two 16-bit stores. Odd tail handled outside pair loop. Hoisted identical fog/lighting computations for paired lane markings, guard walls and start-line squares. Original UV coordinates, painter order, exact RGB565 and graphics settings retained.
- No new mandatory flags, new PIE instructions or SPI changes. Existing -O3 and IRAM preserved. Physical ESP32-S3 compilation and speed still require verification. See RELEASE_TESTS.md and docs/TEST_OUTPUT.txt.

# Kodeck Racing v2.9 — Parallel road and hardware auto-tune

## v2.9: new controls

- ENGINEER / TOTAL (not STAGES): **ROAD ON/OFF** at the right of Radio. Default OFF until manually enabled or selected by AUTO TUNE. Supported only in non-FLOAT native 320×240, MED/HIGH, when verified raw RGB565 is available. Ground, curbs, sea, asphalt and lane markings are split across cores. Guard walls, roadside scenery, cars and other overlays remain in their original depth order.
- ENGINEER / STAGES: `E` = parallel preparation percent, `R` = successful parallel road percent. Road texture timing is accumulated CPU time of both workers, not strictly wall time. Failed raw-only drawing falls back sequentially; no graphic API on worker, no shared palette/stat counter.
- ENGINEER / TOTAL: **AUTO TUNE** benchmarks the currently selected track and visual quality/resolution/effects with the current car. For each profile it draws three repeatable poses (six warm-up frames, twelve measured frames) and scores a trimmed mean of logic + draw + display/wait. The cap is temporarily 60 and restored afterwards; this is a synthetic benchmark, not live race FPS. The first pass compares raster mode (FIXED/XTENSA/TURBO; existing FLOAT retained as a baseline if selected), ENV/ROAD, and TURBO BLK/OPT. The second pass compares DMA modes for the best render configuration. COPY/OFF are tested, FLIP only if preselected. Actual DMA fallback is excluded from final selection. If every first-pass requested DMA mode falls back, the fastest observed render profile is retested with other DMA modes. Switching requires a 1% score improvement. Not an exhaustive cross-product of DMA with every render profile.
- Winning settings are saved automatically; B/CANCEL during the benchmark restores the original settings and cap without saving temporary choices. No physics steps, credits, lap records or career changes. Existing graphics settings are not changed. For high-quality tests select HIGH, native 320×240, all effects ON, and cap 60 for the subsequent race if desired.
- New persistent key `r29road` defaults to 0. No new asm or mandatory flags. O3 / IRAM settings unchanged. The SPI bus frequency is not changed. Target hardware validation is still required.


TURBO + OPT ON splits large smooth-mesh projection across the existing worker, rounds only the bounds, and uses exact packed R/B modulation. V in STAGES measures projection. See RELEASE_TESTS.md for verification and target limitations.

# Kodeck Racing v2.7 — Parallel road preparation

- ENV ON/OFF in ENGINEER / STAGES (next to Road+props) controls parallel preparation of road geometry and exact UV span parameters while the main core draws the sky. The setting persists as r27env and defaults to ON. Available for MEDIUM/HIGH, non-FLOAT and verified raw framebuffer; falls back to sequential preparation when the worker is unavailable. Drawing remains on the original main-core path in painter order. ENV OFF performs the same preparation sequentially for A/B tests.
- Env % counts race frames that actually launched the worker; P is preparation duration in ms, potentially overlapping Sky, so do not sum it with 3D. Road+props includes the non-overlapped preparation time. The precomputed geometry/UV plan uses approximately 11.2 KiB static memory. No extra full-frame buffer is allocated by ENV.
- Reuse road center calculations across adjacent guard wall segments and the start/finish line. Same track geometry, colors, UV sampling and car/prop order. All previous raster/DMA modes retained. See RELEASE_TESTS.md for verified host results and target limitations.

# Kodeck Racing v2.6 — Prepared stripes and SIMD depth rejection

## v2.6 additions
- TURBO: stable per-stripe face bins and up to 32 cached crossing-face setups; the optional internal-memory allocation preserves a 64 KiB reserve. Falls back to existing traversal when unavailable.
- TURBO: conservative eight-pixel occlusion rejection for long aligned SRAM spans. Native PIE unsigned comparison uses sign-bit XOR plus signed 16-bit compare. A one-time native self-test checks the sign boundary and strict depth equality; failed checks disable the new depth path.
- ENGINEER / STAGES: OPT ON/OFF near Sky hit enables/disables both new paths and clears the rolling race statistics. BLK remains independent. K3D_NO_STRIPE_SETUP and K3D_NO_SIMD_DEPTH are build-time fallback flags.
- Host previews match v2.5 exactly; full SIMD vertex transform and general SIMD shading are not implemented. Target execution and FPS still require device verification.


- TURBO: large smooth car models with an external depth tile can use two independent 12–32 row SRAM scratch tiles. Both depth and colour stay in internal SRAM during rasterization, with SIMD clear on S3. Adaptive dual-core partition retained. If the framebuffer layout has been verified, the worker and main core copy finished opaque runs directly into disjoint framebuffer rows; otherwise the ordinary full tile is populated and composited on the main core. A full-size tile allocation is still retained as fallback; redundant full-tile clearing is skipped on the blocked path.
- Automatic fallback to the original contiguous raster if internal depth is already available, free SRAM is insufficient, geometry is small or the prepared queue is unavailable. At allocation, at least 64 KiB internal free memory is reserved. The working buffers are freed when block mode is disabled or TURBO is left.
- ENGINEER 2.6 / STAGES: BLK ON/OFF toggles the new path at runtime in TURBO, persisted as r25block; blk % shows the fraction of sampled race frames using blocks. Direct block writes are included in Cars total / Mesh/lighting/raster, not the separate Car composite timer. Compare Cars total and full frame, not just composite.
- Existing quality, geometry, controls, DMA modes and O3/IRAM unchanged. K3D_NO_BLOCK_TILE compile-time fallback available but not necessary for normal testing. No new full SIMD raster or vertex transform; target build and measured speed still unverified. See RELEASE_TESTS.md.

# Kodeck Racing v2.4 — fused road and adaptive raster

- Native-resolution textured road: composite asphalt texture into the existing scanline before the external framebuffer copy. Same painter ordering, RGB565 and reference fallback. Cache the invariant ground projection (`z`, scale, texture factor) per resolution.
- TURBO: exact incremental perspective UV walker, tracking quotient, remainder and step between consecutive successful depth tests. Large jumps, skipped pixels or out-of-range slopes use the existing exact quotient. FIXED and XTENSA retain v2.3 UV interpolation for A/B testing. `-DK3D_LEGACY_UV` disables the new walker in TURBO if needed.
- TURBO dual-core: prepare each visible face's vertical bounds once and estimate scanline work to select a balanced split, rather than always dividing the tile at its midpoint. Sequential fallback retained. No full vector pixel raster, SIMD vertex transform or additional Z-buffer tiling in this release.
- Build still uses `-O3`; IRAM remains active unless `-DK3D_NO_IRAM` is specified. New diagnostic title ENGINEER 2.4. No changes to geometry, effects, physics, resolution or saved preferences.
- Host tests preserve all 38 v2.3 control images. Host timing is noisy and shows no confirmed gain; device performance and target compilation not verified. See RELEASE_TESTS.md.

# Kodeck Racing v2.3 — road scanlines and memory locality

- Native 320x240 verified RGB565 path combines the opaque road/curb/ground/water layers in a single SRAM row, copying once per row to external framebuffer. Exact integer edges; fallback for degeneracy, lower resolutions and FLOAT. Texture and markings still draw in their original order.
- Exact sky cache enlarged from 4 to 64 variants, lazy allocation (up to 3.75 MiB at 320x240), releases incompatible entries when track, quality or resolution changes; retains 2 MiB PSRAM reserve at allocation.
- Depth buffer can now use internal SRAM separately from PSRAM color; 64 KiB internal reserve. Engineering label Z-SRAM refers to depth only. If allocation fails, contiguous external tile remains available.
- Fast bounded projection rounding, skip fog mixing at zero haze, reuse roadside geometry and fixed palm trigonometry. No new perspective approximation or full SIMD rasterizer in this release.
- ENGINEER total FPS now derives from last race frame average, not menu refresh. DMA COPY/OFF/FLIP cycle unchanged; FLIP remains experimental. No board/library change. `-O3` remains included.
- See RELEASE_TESTS.md for device test and host benchmark limitations.

# Kodeck Racing v2.2 — hot-path and shared preparation

- FIXED and XTENSA use bounded native conversion instead of repeated libm floor/ceil/round calls in fixed raster setup. Shared projection coordinates avoid duplicate projection calculations. A 256-entry exact material/normal cache is reused per car, with no change to materials.
- Direct framebuffer triangle edge walking uses integer quotient/remainder increments instead of per-row division. Road texturing writes native RGB565 directly into verified framebuffer rows, with a four-palette modulation cache; unsupported buffer layouts fall back to ordinary row upload.
- Four scalar fixed span kernels are placed in IRAM on ESP32-S3 (optional `-DK3D_NO_IRAM` in `build_opt.h` disables this if instruction-memory pressure or a toolchain issue occurs). Existing PIE zero/fill/copy operations process four 128-bit blocks per batch when aligned and eligible. Full SIMD per-pixel UV and depth interpolation is not implemented.
- TURBO shares a single read-only queue of visible face jobs and their lighting between cores, instead of culling and lighting twice. Allocates at most 512 jobs in spare SRAM (64 KiB reserve at allocation), otherwise falls back to one core. FIXED remains the recommended comparison baseline. `split %` indicates actual parallel jobs, not speedup. No new board clock or API dependencies; all saved settings and quality remain compatible.
- Same DMA COPY/FLIP/OFF modes as v2.1. Test FIXED with FLIP and COPY and TURBO with FLIP at the same HIGH resolution/effects. No device performance result or target compiler verification is claimed for v2.2. See RELEASE_TESTS.md.

---

# Kodeck Racing v2.1 — framebuffer, sky cache and zero-copy presentation

## v2.1 hardware profiling update

- FIXED (recommended) now uses checked native RGB565 framebuffer writes, a direct clipped flat-triangle span rasterizer, exact cached vertex lighting and reciprocal depth, coherent perspective UV quotients, and preferential internal SRAM depth tiles when memory permits.
- Four-entry sky cache preserves the exact parallax offsets, track, quality, resolution, and pixel byte order. The lower ground is no longer cleared where the opaque road pass will replace it. Fully overwritten zero-height distant road strips are skipped.
- In **Settings > X: DIAG > STAGES**, tap the DMA button to cycle COPY → OFF → FLIP → COPY. COPY is the default and preserves the v2.0 behavior. FLIP is experimental: the application alternates two 64-byte-aligned external PSRAM framebuffers and calls `waitDMA()` before reuse. No ongoing full-frame copy is needed in successful FLIP mode; initial attachment copies the frame once. Allocation failure falls back to COPY or synchronous show. Reboot and switch to COPY/OFF if visual corruption appears. `F100` means FLIP was used on all profiled frames, `C` is copy time, `Sky hit` is the sky-cache hit rate, `Direct FB` is direct framebuffer availability, and `Tile` indicates the current depth allocation policy result. These are rolling race measurements, not menu FPS.
- `build_opt.h` supplies `-O3`; the previously reported Xtensa `max(int,int32_t)` mismatch is fixed. Keep existing board, PSRAM, partition and CPU settings.
- No new SPI clock, IRAM placement or SIMD geometry code; the previous TURBO mode is retained but FIXED is the preferred starting point after hardware profiling.
- Target `LovyanGFX` external-buffer API checked against upstream source; actual ESP32 hardware and compiler are not available in this environment. See RELEASE_TESTS.md.


- Settings > HUD+ > RASTER > TURBO: new direct clipped RGB565 rectangle fills, two-pixel byte swapping, aligned internal-SRAM PIE load/store kernels, and exact lazy road texture modulation cache. Existing geometry, textures, game physics and resolution remain unchanged. Other renderer modes are retained.
- Settings > X: DIAG > STAGES > DMA ON/OFF: independent, saved switch (default ON). During races, the presenter copies the native 320x240 sprite into a separate 150 KiB, 64-byte-aligned staging buffer, submits with `lcd.pushImageDMA`, renders the next frame while the transfer is outstanding, then waits before modifying staging. Internal DMA memory only if >=96 KiB reserve remains, otherwise PSRAM. Shared SD bus busy, invalid sprite layout or allocation failure falls back to `kodeck.show()`. Menus use the original path. No modification of installed Kodeck Library; no display clock changes. Kodeck's private frame counter is not advanced by the race-specific presenter; game HUD uses its own measured FPS and calls public `kodeck.update()` once per submitted frame.
- STAGES: DMA percentage is proportion of samples using the DMA submission path (not proof of physical overlap); W = time waiting for previous transfer, C = staging copy, S = submission time, milliseconds. Long S suggests the installed LovyanGFX version or memory path is blocking. SHOW includes waits, copies, submission, inputs and FPS pacing.
- For parallel **PC compilation**, run `tools/build-parallel.sh 'YOUR_FQBN'` or `powershell -File tools/build-parallel.ps1 -Fqbn 'YOUR_FQBN'`. Use your exact installed board options, including flash/PSRAM/partition selection. Requires Arduino CLI, installed ESP32 core and libraries. `--jobs 0` uses available CPU cores. This accelerates building, not in-game FPS. Optional CLI build cache is `.build`.
- For maximum throughput select TURBO, DMA ON, cap 60. First compare with the same graphics/effects at DMA OFF, then choose quality/resolution for your desired FPS. At 40 MHz RGB565 SPI, full-frame payload alone takes 30.72 ms, maximum ~32.55 full frames/s regardless of CPU; actual overhead lowers this. Neither async DMA nor PIE execution has been tested on physical hardware. Some older LovyanGFX releases may block or use a bounce buffer with PSRAM; disable DMA if artifacts or instability appear. See RELEASE_TESTS.md.

---

Historical release notes below describe their respective earlier versions.

# Kodeck Racing v1.9 — TURBO dual-core experiment

Settings > HUD+ > RASTER: FLOAT / FIXED / XTENSA / TURBO. Existing saved modes remain unchanged; FIXED remains the safe default. Select TURBO manually. All effects, resolution, assets and physics are preserved. TURBO adds a persistent worker pinned to the opposite core, splitting only sufficiently large car tiles into disjoint row bands. Both bands preserve original triangle order. The main thread alone composites to the sprite. Single-core fallback if worker creation fails. Prefer internal SRAM for depth + color tiles up to 96 KiB while reserving 64 KiB of internal heap at allocation; fall back to PSRAM or heap. Aligned internal depth clears use ESP32-S3 128-bit PIE instructions; all other arithmetic retains the scalar fixed-point path. Direct framebuffer row writes in race are enabled only after checking rotation, dimensions, buffer length, layout and byte order. No change to display clock or Kodeck Library; its SPI DMA is already configured. No asynchronous LCD frame pipeline added.

Settings > X: DIAG > STAGES displays tile memory location/capacity and percentage of recent frames using the second core. Compare FIXED against TURBO in identical HIGH all-effects settings, with FPS cap 60. If build or runtime problems occur use FIXED; if the toolchain rejects the PIE instructions, report the exact error. See RELEASE_TESTS.md for limits.

---

# Kodeck Racing v1.8 — fixed-point / Xtensa renderer experiment

Settings > HUD+ > RASTER (above the five switches): FLOAT, FIXED, XTENSA. FIXED is default; settings persist. For comparison, set Graphics HIGH, enable Smooth shading, Car textures and Road texture, and keep resolution, track and car the same. LOW and MEDIUM retain the flat geometry path; the raster choice also applies to the smooth showroom. FLOAT preserves v1.7's per-pixel raster, run-by-color composite and two-pixel road draw calls; all modes now share a hoisted, mathematically identical half-vector lighting calculation. FIXED uses scanline coverage with floating-point setup, incremental Q24 inverse depth and perspective UV numerator, Q16 color, and integer division for perspective-correct texels. Extreme slopes use the reference raster. FIXED and XTENSA batch contiguous covered pixels into RGB565 rows, and batch textured road rows while preserving two-pixel sampling. No change to mesh geometry, texture assets, physics or save keys from prior versions.

XTENSA uses scalar inline assembly (`quos`, `slli`, `or`) on ESP32-S3, not 128-bit PIE SIMD. Other platforms use the same fixed-point C++ path (XTENSA*). The compiler may already emit equivalent instructions; no guaranteed ASM-only speedup. See K3DFixed.h and K3DXtensa.h. No change to Kodeck Library or new dependency. Reusable modules remain inside the sketch; moving into the library and SIMD are future work.

Settings > X: DIAG > STAGES: rolling averages over recorded race frames. Road+props includes Road texture (subset); Cars total includes Mesh/lighting/raster and Car composite (subsets). Show+wait still combines LCD transfer and frame wait. Reset via X: CLEAR or changing mode/effects. For target testing, leave FPS cap 60, same track/vehicle/resolution, take the total and stages screens after about 60 frames. See RELEASE_TESTS.md. Desktop benchmark is not an ESP32 FPS prediction.

---

# v1.7 diagnostic build
Settings > HUD+: independently test smooth shading and road texture in HIGH; car textures require smooth shading. All three default off. No geometry changes. Garage unchanged. See RELEASE_TESTS.md.

# Kodeck Racing 1.6 — Steering and textures

- Normal steering is speed-sensitive and filtered. Car yaw follows lateral movement, capped at 0.16 rad (9.2 degrees) relative to the local road before handbrake slip. Removed constant 0.22 rad player yaw. Deliberate handbrake drift remains; nitro is restored only in actual drift. Road-following remains arcade track-relative, not free-world vehicle simulation.
- High quality: perspective-correct face-local UVs on six original 32x32 material modulation maps, with Gouraud lighting and local depth tile. World-space 64x64 asphalt texture, sampled in two-pixel horizontal groups. Original generated assets, 10 KiB texture data. Garage uses textured path. Low/medium race remain flat-shaded. No hand-unwrapped UV atlas or actual environment reflection maps.
- Saved progress, UI and packet format unchanged. Use matching versions for multiplayer for equal driving physics.
- See RELEASE_TESTS.md.

---

# v1.5 — Graphics experiment

HIGH: local per-car depth buffer, Gouraud shading, approximate material highlights. Revised Vortex GT geometry, lamps, spoiler, sky, palms and asphalt details. See RELEASE_TESTS.md for limits and testing. LOW/MEDIUM retain the flat race renderer; garage uses smooth shading.

# Kodeck Racing v1.4 — Race View Overhaul (prototype)

- Vortex GT is rebuilt toward the approved red racing coupe concept: rounded rear, broad fenders, integrated red/amber lights, twin racing stripes, revised cabin and rear wing. Other four models remain based on v1.3.
- New low chase camera, larger player model, detailed player mesh even in low quality. Distant opponents retain low LOD. Existing race and collision distances unchanged.
- Race HUD: position, lap, timer, analogue-style tachometer, gear, speed, touch pause, schematic lap progress and nitro. Optional battery and FPS indicators retained. Main menu shares a red/dark theme; other menus retain their layouts.
- Coastline: sunset palette, distant city, water and decorative guard walls. Walls are visual only and do not change collision physics.
- Native 320x240 HUD. All three internal resolutions still supported. No new dependencies.
- Current renderer still uses flat-shaded untextured triangles and painter depth sort. This is not a reproduction of the concept art. ESP32 FPS and compilation are not verified; v1.4 may increase render cost.
- Run tests/run.sh --preview on desktop to regenerate frames. Mock uses approximate 5x7 text for standard labels, large HUD glyphs are drawn by game code.

---

# Kodeck Racing v1.3 — new car geometry

Five original rounded car bodies with distinct wheelbases, rooflines and fenders, wheel arch cutouts, integrated fascia and stripes, glass highlights and separate showroom/race/distance meshes. The 12-sided showroom wheels have bevelled shoulders; race wheels use eight sides. On HIGH nearby rivals use the race mesh; on MEDIUM only the player does. On LOW all use the distance mesh. No new dependencies. Mesh data lives in K3DMeshes.cpp; do not copy it into the header. Arduino IDE compiles this file automatically. Existing save keys and network protocol retained.

Hardware performance not measured. More polygons can cost FPS. Desktop test renderer uses flat material shading, no texture mapping or depth buffer; some overlap artifacts remain possible. Preview images are mock renderer output, not on-device screenshots.

---

# Kodeck Racing v1.2 - Model Distinction Update

This iteration improves the actual in-engine car meshes again, focusing on making the five cars read as different vehicle types rather than the same base shell with altered proportions.

---

# Kodeck Racing v1.1 — Graphics Overhaul

This iteration focuses on the actual in-engine car models. The previous detailed cars were too boxy compared with the intended art direction. v1.1 improves the player/near-opponent meshes, narrows the greenhouse, increases wheel detail, and adjusts the renderer scratch budget accordingly.

Key changes:
- improved detailed car meshes with less boxy side profile and narrower roofline
- higher-detail wheels on near cars
- improved in-engine race look using the same renderer and tests
- renderer scratch budget raised from 320/240 to 384/320 vertices/faces to fit richer tuned cars
- no gameplay-system changes; saves remain compatible with v1.0.2

Hardware note: expect a small FPS cost versus v1.0.2 at the same quality settings. If FPS is low, use Graphics MEDIUM or LOW and/or 160x120 internal resolution.

---

# Kodeck Racing 1.0.2 — battery HUD update

## Build
Extract the ZIP. Open `KodeckRacing/KodeckRacing.ino` in Arduino IDE with Kodeck Library 0.2.0 and LovyanGFX installed. ESP32S3 Dev Module, 16 MB flash, OPI PSRAM, USB CDC On Boot enabled, normal Kodeck partition scheme. No modifications to Kodeck Library are needed. No PsyZ or PS1 code/assets.

## Controls
- A: accelerate; B: brake; analog stick X: steer (Y also controls throttle/brake). Y: pause/resume. L: handbrake/drift; R + accelerator: nitro.
- Main menu: stick up/down and A, or touch. Five circuits, three laps each, seven persistent AI opponents, countdown, collisions, race positions and personal bests.
- Garage: stick left/right or the arrows select a vehicle; up/down chooses a row; A buys/equips or upgrades; B returns. Tap the price/action to buy. Vortex GT is free; unlock four more cars with credits earned by finishing races. Four basic parts (engine, turbo, tires, brakes) each have five levels per car; ADVANCED TUNING opens the additional workshop. Tires affect off-road speed, braking and traction are model dependent. Credits, unlocks, equipment and upgrades persist via Kodeck save/load.
- Settings: nine main rows plus two battery HUD switches; use stick/touch, A to change, B to save. Volume, graphics, actual internal rendering resolution, FPS cap, brightness, FX, engine audio, FPS/3D render time overlay, menu music toggle.

## v1.0.2 battery HUD
- SETTINGS > HUD opens the battery options; MAIN returns to the original settings. Two independent checkboxes: Battery voltage and Battery charge. Tap either row, or use stick navigation and A/left/right. Moving vertically beyond the nine main rows also reaches the HUD page. B saves and returns.
- Both default OFF for previous installations. Saved independently as `rbatv` and `rbatpct`; all older save keys and the network protocol remain unchanged.
- Values appear under the upper-right race HUD, in volts to two decimal places and/or integer percent. Battery readings are cached for 1 second; no readings are requested when both options are off. Uses existing `kodeck.battery.volts()` and `kodeck.battery.percent()`; percent is the library's approximate charge estimate, not a calibrated fuel gauge. The text changes to orange at 15% or lower when percent is enabled.
- Host regression tests verify all four display combinations, independent persistence, reload, and reading rate. No actual ESP32 compilation or battery measurement yet.

## v1.0.1 touch controls
- Main menu, track picker (choose any of five tracks directly), garage, advanced tuning, career, wireless lobby, results, pause and settings can be navigated by touch. All physical controls remain available. Track row now opens a list instead of cycling; tap a track or use stick + A. Back cancels without changing the saved track.
- Settings have visible +/- buttons for volume, graphics, resolution, FPS cap and brightness; tap ON/OFF for the four audio/FPS switches. Values apply immediately and are saved when leaving Settings. DIAG, overlay and clear are visible touch buttons. Tap the labeled PAUSE area in the race HUD; in wireless the same area is LEAVE, as wireless cannot pause. Racing itself uses physical controls.
- Garage and tuning have visible arrows and purchase/equip targets; touching a label selects it without buying. In career, tap an unlocked championship (when no cup is active), difficulty arrows, and START CUP. Back buttons appear on submenus. Wireless lobby uses the existing 1.0 protocol and remains compatible with 1.0 peers.
- One action per new single-finger contact. Holding or sliding does not repeat; initial multitouch is ignored until release; concurrent physical menu actions are suppressed during contact to avoid duplicate purchases. These are touch-down actions, not drag sliders.
- All previous desktop regression tests and dedicated touch tests pass. No ESP32 build or physical touchscreen validation yet. Verify tap accuracy and readability on the 320x240 display. No new dependencies or save-key changes.

## v1.0 integration and hardware diagnostics
- Original geometry is projected directly from immutable meshes; all renderer targets share one 7,680-byte static workspace. Desktop object-symbol comparison against v0.9: 31,040 → 7,680 bytes of mesh scratch (23,360 bytes saved, excluding the new diagnostic window). Stable depth ordering by depth and original face index. Actual ESP32 memory and performance must be measured on the board.
- SETTINGS > X: DIAG (or tap the header) opens the engineering panel. A toggles the detailed race overlay, X clears the sample window, B returns. Pause after running a race to review the last 60 race frames. Window resets for new races and graphics/resolution/FPS-cap changes. Reports frame average/worst, game+draw, show+wait (includes display transfer and frame pacing, NOT pure SPI time), 3D including upscale, submitted world triangles (not GPU-visible pixel count), framebuffer budget, allocation fallback, free/minimum heap, free/total PSRAM, radio status and receive-queue drops. Host mock reports no physical heap figures or actual elapsed time. Overlay setting is saved as r10diag; old keys remain intact.
- v1.0 network game tag KRACING10 and magic KR10: both consoles must use 1.0. No new dependencies or upstream changes. Single renderer thread only; no general-purpose Z buffer, near-plane clipping, texture mapper or async LCD path. Hardware validation is the next stage; this is a feature-complete candidate, not a certified hardware release.
- Host regression: C++11 suite and separate network suite pass; actual .ino syntax checked against the mock Kodeck API. 16 reference PPM renders from v0.9 and v1.0 were byte-identical (five stock cars, five tuned cars, five tracks and one race frame). This does not guarantee hardware image parity. See RELEASE_TESTS.md at ZIP root for verification and hardware checklist.

## v0.9 presentation and additional circuits
- Alpine Pass: snowy shoulders, pine trees, snow-capped silhouettes, distinct periodic curves and reduced off-road traction. Redwood Run: forest palette, tree silhouettes and faster alternating bends. Both have separate three-lap records and are available in quick race and wireless duel. The existing career events and saved progression are deliberately unchanged.
- Refreshed menu buttons with animated selection markers and checkered header detail; medium/high graphics add bounded speed streaks in races (more when boosting). No new textures, assets or dependencies.
- Original 32-step monophonic menu loop, non-blocking sequencer using KodeckSound. Menu music can be independently switched off in Settings; existing master volume still applies. Menu button FX get a short priority window. Music stops during races to leave the single sound channel to engine/FX. No polyphonic mixer.
- Network game tag and packet magic changed to KRACING09 / KR90: both consoles must run v0.9; v0.8 peers are intentionally incompatible. Packet size and rate unchanged. Track IDs 0–4 validated. Save keys for old records and career unchanged; new r4best3/4 and r9music keys.
- Desktop regressions cover 45 track/quality/resolution combinations, periodicity and AI on all five circuits, snow traction, track selection wraparound, unique record keys, music toggle/reload, scheduling/FX priority, and wireless duel on Redwood with packet loss. No ESP32 build or physical testing yet.

## v0.8 wireless duel
- On both consoles install the same v1.0 sketch. On host select the desired track in the main menu, then press X or tap X: NET. Choose CREATE ROOM. On the other console open X: NET and choose the host room. Host presses A or START DUEL after PLAYER 2 READY. Both consoles enter the same three-lap race after a synchronized four-second countdown. Y leaves during the duel; B leaves the result screen. No pause in network races.
- Uses the existing KodeckRadio ESP-NOW API on Wi-Fi channel 1, game tag KRACING10. No router, Internet or external server. Up to four open rooms shown; one guest per room, no AI. Tuned player vehicles retain their local driving characteristics and transmit model, paint, rim finish, kit, wing, brake state, steering yaw, distance, speed and finish time. 40-byte versioned state packets at up to 12.5 Hz, ordered sequence filtering, session token, sender/target checks, repeated start acknowledgement, interpolated remote rendering and extrapolation capped at 200 ms. Network clock sync is approximate, not a precision timing system; finish times within 80 ms are treated as a draw.
- Network races are non-contact (ghost) to avoid divergent collision states and do not award career credits or update solo records. Local progression is not modified. Final time is resent while waiting for the rival; leaving early or a missing connection after 4 s can cancel the result. No anti-cheat, encryption or authoritative simulation. Network mode currently supports two consoles, not eight; radio remains initialized after leaving because upstream provides no stop API. Hardware timing, range and ESP32 compilation remain unverified.
- `sh tests/run.sh` additionally exercises two simulated radio endpoints, loss of every third packet, discovery, handshake, countdown, state validation, cosmetic data, ranking, finish retransmission, stale packets, wrong sender, leave and timeout. These tests do not model actual wireless jitter, interference or display timing.

## v0.7 career and championships
- Main menu > CAREER: Rookie Cup (2 Coastline races, target 10 points), Desert Tour (Desert / Coast / Desert, target 18), World Series (Night / Desert / Coast, target 24). Each event has three laps. Finishing positions 1–8 earn 12/9/7/5/4/3/2/1 championship points respectively. Clearing a cup unlocks the next; first clear bonuses on Normal are 450/850/1500 credits. Failure allows a retry; cleared cups may be replayed for normal race rewards but not their first-clear bonus. Cup results use a points target, not a cumulative opponent standings table.
- Career screen: up/down selects cup, difficulty or Start/Continue; left/right or the arrows change the selected cup/difficulty; A starts the selected event. Touch the corresponding rows. Difficulty Easy/Normal/Hard scales AI target speeds by 0.86/1/1.12 and payouts by 0.8/1/1.25 in both quick race and career. Cup and difficulty are locked while a championship is underway. After finishing an event, NEXT EVENT advances to the next track, CUP CLEARED or RETRY CUP returns to career. Pausing and leaving a career race abandons only the unfinished event.
- Career stage, points, difficulty and cleared cups are stored as a packed integer under r7career. Reopening the game resumes the next unfinished event, not the exact position on the track. Existing credits, tuning, best times, graphics and selected quick-race track are preserved. All five tracks remain available in quick race; unlocking is restricted to career. Career state and credits are separate NVS writes, not power-loss atomic.
- Host regression tests cover failed/repeated cups, first-clear bonus, difficulty scaling, reload and stage locking, all three cup unlocks, and a complete career event through the UI. No actual ESP32 compilation or console test yet.

## v0.6 advanced tuning
- Garage > ADVANCED TUNING: gearbox, suspension and weight reduction, each with five paid levels per car. Gearbox shortens shift delay and improves acceleration; suspension improves grip, steering response and off-road cap; weight reduction improves acceleration and braking.
- Six paint and six wheel-finish options (including factory), street body kit and GT wing. Select a row with up/down, browse cosmetic choices with left/right, A purchases or equips; B returns to garage. Touch the option arrows and price/action column to do the same. Preview updates before purchase; the car must be owned before buying any parts. Owned styles can be refitted at no cost.
- Actual car-specific indexed geometry for side skirts, splitter, diffuser and replacement GT wing. The wing replaces the original wing faces rather than stacking wings. Both are rendered in the same depth sort as the car, with the selected paint and wheel finish. Applies to showroom and player's car, both LODs. Cosmetic choices are independent for each car; body kit adds 1 m/s to top speed, wing adds .035 grip (arcade balance). No additional dynamic allocation in mesh rendering; static scratch expanded for up to 320 vertices and 240 faces. Factory car colors remain available.
- Existing save keys remain unchanged. New technical keys extend rcXu4–6; visual keys rcXs0–3 pack selected option and ownership mask. No automatic save migration required. Persistence uses existing separate NVS writes; power-loss transaction atomicity is not implemented.
- Host regression tests verify tuned mesh budgets, changed pixels at all tested angles and LODs, purchasing, free re-equipping, reload, rejection for unowned cars, shift delay, suspension response, and all prior tests. Wheel options currently change rim material/finish, not wheel geometry; suspension is a physics adjustment, not visual ride height. No hardware FPS or actual ESP32 compilation yet.

## v0.5 vehicle dynamics
- New independent `K3DPhysics.h`: arcade longitudinal acceleration, drag, braking and lateral inertia with traction and handbrake slip; physics integrates in at most 20 ms substeps. Existing road and AI modules are retained; this is not a rigid-body simulator.
- Six automatic gears, shift delay, RPM and RPM-based engine tone. The Kodeck sound interface is monophonic; audio is synthesized with short tones, not samples or a multi-channel mixer.
- L activates handbrake; steer into a slide to drift, release L to recover. R with gas (A or stick up) activates nitro above 7 m/s, on pavement, while not braking or in collision cooldown. Each race starts with 100% nitro; continuous use consumes 23 percentage points/s, drift restores 12 points/s. Maximum boosted speed +19%, subject to surface and acceleration. No extra credits for drifting yet.
- Asphalt, wet asphalt (Night City, 900–1450 m of every lap, darker road tint), grass (Coastline shoulder), sand (Desert Run shoulder), gravel (Night City shoulder). Grip, drag, braking and speed vary; engine/turbo/tires/brakes continue to affect the physics. Tires improve off-road cap; rally remains strongest off-road.
- HUD shows gear, RPM, nitro, active surface and cumulative drift duration; smoke and exhaust flames in medium/high graphics. Race finish includes drift time. Existing AI remains v0.4 and does not use player nitro or drift.
- All garage, credit, graphics and record keys unchanged; old lap times remain readable but may not be comparable after the physics change. No new allocations in physics and no new dependencies.
- Host regression tests include gear shifts, braking on wet vs dry, tuned vs stock acceleration/braking, nitro gain/drain/lockout, drift recharge, surface selection, off-road speed and equivalence of 20 ms substeps. Previous geometry, garage and full-race tests still pass. Hardware validation and driving balance remain for the later integration cycle.

## v0.4 race mechanics
- Eight participants including the player, standing start and three-second countdown; no movement or race timer during countdown.
- Three laps of 2.4 km each (7.2 km total). Road center and tangent are periodic; scenery repeats each lap. The course is a repeating parametric road, not a fully spatial closed-loop map.
- Seven opponents with different target speeds, curve-dependent speed, lane choice, following and overtaking behavior. They are never teleported ahead of the player. AI uses the previous-frame snapshot for decisions.
- Player/AI collisions use swept longitudinal distance to reduce tunneling, with speed loss, lateral push and a cooldown. AI/AI uses avoidance and following rather than a full rigid-body collision solver.
- Rank based on cumulative progress and interpolated finish timestamps. Lap time, fastest lap, total progress and live race position are shown; the finish panel reports final place and credits (900/700/550/450/350/280/220/180).
- Old 2.4 km records are intentionally retained under their old keys; new three-lap records use r4best0–r4best2. Garage, credits and graphics settings retain v0.3 keys.
- K3DRace.h contains independent race logic; rendering and Kodeck API stay unchanged. No new dependencies.

## v0.3 graphics iteration
- Stable world-space roadside scenery: coastal palms, desert cacti, city lamps and illuminated windows; layered parallax mountains and skyline.
- Ground-projected car shadows, distance fog, different day/night lighting and braking lamps; car and prop depth ordering.
- Road segments reuse projected world endpoints and split at world-space marking boundaries. High quality adds procedural tire marks; no image textures or general Z-buffer yet.
- Cached camera center and slope per frame, screen-space mesh rejection, no new per-frame heap allocations.
- Preserves all v0.2 save keys and garage/upgrade behavior. No changes to the Kodeck Library.

## Rendering
Five distinct indexed 3D vehicle meshes with polygon wheels, glass, lamps, spoilers, hood details, precomputed quantized face normals and flat lighting. Full models 262–298 triangles; far models 56–58 triangles. All geometry is original and generated offline; use `python3 tools/generate_models.py` from the extracted project to regenerate the header after editing the model specifications. No Python needed on the console.

Native 320x240 uses the existing framebuffer. 160x120 and 240x180 allocate an additional RGB565 sprite (37.5/84.375 KiB), render world geometry to it, then scale it to the native framebuffer with LovyanGFX `pushRotateZoom`. HUD and menus always use native resolution. If allocation fails, fall back to native. Allocation only on resolution change; no per-frame mesh heap allocations. Quality is independent of resolution. Backface culling, painter depth sorting, distance-based mesh LOD. Existing race renderer is specialised for curved roads; no general mesh importer, textures, Z-buffer or near-plane triangle clipping. Polygon overlap can still produce sorting artifacts.

## Test and measurements
`sh tests/run.sh` from extracted project with a desktop C++ compiler. The host mock tests geometry indices and visibility at 12 angles, all resolution switches, allocation failure fallback, garage purchase and upgrade cap, entering/pausing a race, 45 combinations of track, graphics quality and internal resolution, periodic road geometry, AI lane changes and finishing on every track, interpolated lap/finish timing and rank, a full three-lap game with a pause and a single reward payout. `sh tests/run.sh --preview` writes PPM mock-rendered frames to the current directory. The mock omits text rendering and does not model actual display/SPI timing. No ESP32 Arduino toolchain or physical Kodeck verification was available. Real FPS and audio must be checked on the console.

Turn FPS counter ON to see FPS and 3D time (includes upscale, excludes HUD and display transfer). Benchmark the same track with graphics LOW/MEDIUM/HIGH at each resolution. Current Kodeck LCD configuration is 40 MHz SPI; a full RGB565 transfer has a theoretical minimum of 30.72 ms, so reduced rendering resolution does not reduce bytes sent to display. The v1.0 engineering screen provides profiling. Higher SPI speed, clipping and pipelined transfers are next steps only after measurements.

## License
MIT, see LICENSE. Original code and geometry; no third-party game assets.
