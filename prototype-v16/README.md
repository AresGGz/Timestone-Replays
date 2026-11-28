# Timestone 0.6.11 Replay V16 (experimental)
Install with the game closed. Back up V15 and replace only Timestone.asi. Existing TSR files and .names sidecars are unchanged. Built over the exact verified V6 base, carrying V15 features forward.

## V16 correction
- V15 guarded duplicate ImGui submissions, but the report shows the old HUD can remain in the frozen backbuffer. V16 uses a reusable clean render-target texture captured before the overlay, on both fresh and cached ImGui submissions. A live gameplay-step marker prevents recapture of paused overlays. The native pause texture slot is reused so the existing D3D9 reset cleanup can invalidate it.
- Restore the clean texture into the backbuffer immediately before the native frozen BeginScene. If that GPU copy fails, attempt the native-style ImGui background image fallback. Preserve the single HUD submission guard. If clean capture itself fails, log the failure and never present a stale capture as valid. No real Windows/D3D9 runtime or performance validation was performed; the GPU copy is driver-dependent. No changes to replay data or input mapping.
- Additional host tests use mock COM surfaces and distinguish clean scene pixels from stale overlay pixels. They verify capture/restore ordering, cached rendering, single step, reset and failure handling. These tests do not prove visual correctness on a physical GPU.

## V15 correction
- Guard HUD drawing by ImGui context and frame counter (+0x1b88; verified from the increment in NewFrame and the read in Begin in the pinned base). Multiple draw callbacks within a GUI frame cannot append a second layout. Latch hidden/full mode for geometry and drawing; changes appear on the next GUI frame even when the game cursor is frozen. Original draw behavior remains unchanged.
- Y/Triangle toggles full/compact HUD, without changing paused state. H remains the keyboard shortcut; the compact bar now explicitly says Y HUD. X/RB/RT retain transport functions. No changes to rewind or recording. Host test exercises actual draw dispatch with mocked ImGui APIs, plus controller edges. In-game validation remains required.

## Earlier changes
- Rewind searches the locally tagged, validated native 16-slot snapshot ring for the deepest usable anchor up to the requested count. An exact eight-frame request is honored when its anchor is retained; otherwise the button displays the maximum available (e.g. -5F MAX) and moves that many frames, never restarting. With no valid anchor the cursor is unchanged. The native restore/redraw routine remains experimental. The history ring was not enlarged. No claim of unlimited rewind or deterministic game-state restoration is made.
- HUD default size 1024x102 px at 1920x1080; 1024x120 when inputs are shown. Hidden HUD 420x36 with a one-line shortcut legend. Same angled ribbons, red highlight and two banks. Metadata is merged into the tab row; messages replace the help footer. Names remain in the match HUD and replay library. All original actions retained. Hidden HUD: A/B reveal, Y toggles visibility both ways, X pause/play without reveal, RB advances one frame, RT rewinds one frame if retained. Visible HUD also accepts RT as a rewind alternative to LB. Native trigger mask 0x0800 (controller.h v0.6.11); XInput right trigger analog threshold 128. Edges only; isolated during Take Over. ImGui rendering, not native game assets. Actual appearance needs in-game verification.
- V12 return-to-library, recording, and controller behavior preserved. GitHub PR untouched.

## Build/test
```
python build_portable.py --base /path/to/V6/Timestone.asi --out ./out
F=$(mktemp -d)
python synthetic_fixtures.py "$F"
gcc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections test_v16.c -o test_v16
./test_v16 "$F"
```
Exact base SHA is checked; tests mock the native functions and cannot establish actual in-game state restoration or visual correctness.

## Review bundle and reproducibility from stock
This folder is the complete V16 experimental payload and build harness, not an upstream C++ port. The existing PR #11 is a separate source-level integration of the basic replay features. `legacy-v6/` contains historical reference C/assembly and port scripts; these were originally written for the development container and are not the supported portable build path. No private logs or real replay files are included. The deterministic binary delta reconstructs the exact V6 baseline from the original, unmodified 0.6.11 ASI (SHA-256 in `base_manifest.json`), so that the entire final build can be reproduced without relying on a previously patched ASI. Use GCC 14.2.0 and GNU binutils 2.44, on x86-64 Linux (Debian 13/trixie). Run `bash verify.sh /absolute/path/to/stock/Timestone.asi` to run the simulations and rebuild/verify the exact V16 binary. With no argument, `bash verify.sh` runs just the host simulations. The generated ASI is `out/Timestone.asi`. This patch does not constitute an upstream release. Upstream licensing is undecided; obtain the original ASI from the maintainer rather than redistributing the upstream binary publicly without permission. The maintainer can receive the compiled prototype directly for review.

### Review checklist
- Test startup and actual pause/hide/show transitions, especially in the frozen frame and at both D3D9 renderer configurations.
- Test rewind state equality against the original replay, repeated rewind and takeover-to-watch; current history remains bounded to eight frames and is not a long seek buffer.
- Test ordinary online rollback, actual spectators, rematches, and recording across different controllers. Host mocks do not establish game determinism.
- Translate the binary-specific hooks into maintainable C++ at the upstream source level. Match upstream formatting and resimulation frame tracking; the V16 UI is styled ImGui, not the actual lobby sprite renderer.
