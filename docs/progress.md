# Progress

Accomplishments and next steps, per day worked. Issues and concepts live in `encountered_issues_and_concepts.md`.

---

## 2026-10-04 – 10-06

**Accomplished**
- Set up the devkitPPC + libogc2 build; the project links and produces a DOL.
- Removed SDL2 from `main`, `GameWindow`, `Controller`, `SoundPlayer`, `TextHelper`, `MidiOutput`, `Supervisor`; input now goes through PAD.
- Renamed `COLOR_*` to `TH06_COLOR_*` to avoid collisions with libogc2's `color.h`.

**Next**
- Get assets loading and get log output working.

---

## 2026-10-15

**Accomplished**
- Root-caused and fixed the pre-`main` crash (libfat small-data ABI mismatch); the game boots and reaches `main`.
- Wired asset embedding via bin2s: `data/*.dat` → `.rodata`, a static name→bytes table, and an `fmemopen` shim in `FopenUTF8`.
- Audited `AnmManager`: all 32 defined methods were stubs.

**Next**
- Get the display window up, then start on GX textures and drawing.

---

## 2026-10-19

**Accomplished**
- Implemented `platform_initDisplay()` (VIDEO + GX init, idempotent) and `GXBackend::SwapBuffers()`.
- Assigned `g_GfxBackend = GXBackend::Init()` in `InitD3dRendering()`; it had never been assigned.
- Made config-save failure non-fatal without a writable filesystem, and null-checked `GameErrorContext::Flush`.
- `GameWindow::Render()` now runs `RunDrawChain`/`RunCalcChain` and presents.

**Next**
- Implement the `GXBackend` methods (vertex path, textures, state).

---

## 2026-11-11 – 11-12

**Accomplished**
- Replaced the hand-maintained `compile_flags.txt` with a real compilation database.
- Added `.clangd`, `.compdb` persistence outside `build/`, a `make compdb` target, and automatic regeneration driven by a source-list stamp.

**Next**
- Back to rendering.

---

## 2026-11-13

**Accomplished**
- Fixed the Makefile default-goal regression (plain `make` had stopped building).
- Added `SurfaceCreate`/`SurfaceFree`/`SurfaceLoadFromMemory` (stb_image, PNG/JPG → RGBA) and `SurfaceConvertFormat`.
- Corrected `AnmManager::ClearVertexBuffer()` to reset to the real `vertexBuffer` array.
- Ported the SoundPlayer mixer pacing (44.1 kHz deficit calculation) and made `platform_delay` a real `usleep`.

**Next**
- `GXBackend` vertex path: `SetAttributePointer`, `ToggleVertexAttribute`, `Draw`.
- Then texture creation/upload/tiling, then GX state.
- Then `AnmManager`'s surface path to get the title logo on screen.

---

## 2026-12-17

**Accomplished**
- Replaced the Rust-like type aliases (`i8`/`u8`/`i16`/`u16`/`i32`/`u32`/`u64`/`iptr`/`f32`/`f64`) with standard fixed-width types (`int8_t`/`uint8_t`/`int16_t`/`uint16_t`/`int32_t`/`uint32_t`/`uint64_t`/`intptr_t`/`float`/`double`) across `source/game/modified/` and `source/platform/`, replaced all direct `inttypes.hpp` includes with `<stdint.h>`, and removed `source/game/modified/inttypes.hpp`.
- Compared `source/game/modified/` against `source/game/original/src/` and converted port-added `//` comments to `/* */` block comments while leaving original decompilation comments intact.
- Reorganized `TODOS.md` into a subsystem component inventory with detailed title-logo subtasks, and updated `th06-gc-project-context.md` to match the current types, toolchain, and code state.
- Removed the unused desktop config editor under `source/game/modified/Config/` and the unused GLSL shader leftovers `graphics/ff.vert`/`graphics/ff.frag`, and cleaned their documentation references.
- Ported the remaining non-graphics `AnmManager` paths from the original source: constructor/destructor and `SetupVertexBuffer()` initialization, `Surface` loading/format conversion (`LoadToSurfaceWithFormat`, `ExtractSurfacePixels`, `FlipSurface`, `LoadSurface`), texture and ANM loading/release (`LoadTexture`, `LoadTextureAlphaChannel`, `CreateEmptyTexture`, `CreateTextureObject`, `LoadAnm`, `LoadSprite`, `SetActiveSprite`, `ReleaseAnm`, `ReleaseTexture`, `ReleaseSurface`, `ReleaseSurfaces`), and the draw/script functions (`ExecuteScript`, `SetAndExecuteScript`, `Draw`, `DrawNoRotation`, `DrawOrthographic`, `Draw2`, `Draw3`, `DrawFacingCamera`, `UpdateDirtyStates`, `FlushVertexBuffer`, `AddSpriteToDrawBuffer`, `TranslateRotation`, and the text-format draw helpers).
- Ported the surface blit path (`CopySurfaceToBackBuffer`, `CopySurfaceRectToBackBuffer`, `ApplySurfaceToColorBuffer`) with `Surface`/`Rect` types, bounds/null checks, RGB and RGBA support, and state restoration.
- Extended `SurfaceConvertFormat` to handle the packed 16-bit ANM formats (`A1R5G5B5`, `R5G6B5`, `A4R4G4B4`), fixed the RGB24 out-of-bounds alpha read, and added a nearest-neighbor resize path when ANM dimensions differ from the decoded image size.
- Audited the current rendering status: the `AnmManager` loading/drawing/script path and blit code are now ported, while `GXBackend` still has texture, state, draw, and viewport/depth getter stubs.
- Verified `make -j` builds `th06-gamecube-port.dol` after the cleanup and `AnmManager` port.

**Next**
- Implement the `GXBackend` texture pipeline and state/draw path needed for the title-logo milestone: choose the GX texture format/tiling/TMEM layout, implement `CreateTexture`, `BindTexture`, `DeleteTexture`, `SetTextureImage`, `SetTextureSubImage`, `SetTextureFilter`, `ToggleVertexAttribute`, `Draw`, and the viewport/depth/clear/matrix/state methods including `GetViewport()`/`GetDepthRange()` used by `ZunViewport::Get()` and `ApplySurfaceToColorBuffer()`.
- Verify a persistent `th06logo.jpg` or `title00.jpg` blit in Dolphin once the GX backend methods work, then test the title ANM sprite path and update the staged title-logo checklist in `TODOS.md`.

---

## 2026-12-19

**Accomplished**
- Removed the desktop MIDI backends (`MidiAlsa`, `MidiCoreAudio`, `MidiWin32`), switched `MidiOutput.hpp` to include only `MidiDefault.hpp`, and removed screenshot APIs, screenshot fields, the `GameWindow::Present()` screenshot call, `Supervisor::lockableBackbuffer`, `StageMenu::menuBackground`, `AsciiManager` pause/retry screenshot background logic, and the capture ANM index constants.
- Isolated libogc2/fat/PAD access to platform files: added `platform_controller.c/.h` (PAD scanning, GCButton-ordered button bitmasks, stick axes), added `platform_utils.c/.h` (`SYS_Report`, `fatInitDefault`, `chdir` wrappers), and updated `Controller.cpp/.hpp`, `GCButtons.hpp`, `Supervisor.cpp/.hpp`, `utils.cpp`, and `main.cpp` so no libogc2/fat calls remain in game code.
- Removed the `platform_swapBuffers()` implementation from `platform.c` while retaining its declaration in `platform.h`, leaving a comment that presentation is owned by `GfxInterface::SwapBuffers()`/`GXBackend::SwapBuffers()`.
- Implemented the GX texture pipeline in `GXBackend.cpp`: fixed 512-slot `GXTextureSlot` descriptor table, slot-based `CreateTexture`/`BindTexture`/`DeleteTexture`, full linear-to-tiled upload conversions for `GX_TF_RGBA8`, `GX_TF_RGB565`, and `GX_TF_RGB5A3`, RGBA8/small-texture vs 16-bit/large-texture format selection, 32-byte aligned `memalign` buffers with `DCFlushRange`, `GX_CLAMP`, `GX_NEAR` filtering, and texture cache invalidation.
- Switched `AnmManager::ApplySurfaceToColorBuffer()` to full texture uploads using exact source dimensions instead of `SetTextureImage(NULL)` + `SetTextureSubImage()`; left tiled `SetTextureSubImage()` as an explicit TODO for later. `GXBackend::Exit()` now frees allocated texture buffers.
- Updated the Makefile source filter to drop the removed desktop MIDI backend names and verified `make -j` builds `th06-gamecube-port.dol`.

**Next**
- Finish the remaining `GXBackend` methods for the first title-logo render: renderer initialization (`GX_SetNumChans`, tex coord generation, TEV setup, vertex descriptors), `ToggleVertexAttribute`, `Draw`, matrix transforms, viewport/depth getters/setters, clear color/depth/clear, color ops/texture factor, blend/depth state, fog, and state caching.
- Run the DOL in Dolphin to verify texture upload/tiling/orientation, fix the `ApplySurfaceToColorBuffer()`/`ZunViewport::Get()` dependencies, then verify `th06logo.jpg`/`title00.jpg` and title ANM sprites; implement tiled `SetTextureSubImage()` later when partial updates are needed.

---

## 2026-12-30

**Accomplished**
- Removed the unused `platform_swapBuffers()` declaration from `platform.h` and its explanatory comment from `platform.c`, along with stale references in the architecture docs. Frame presentation remains owned by `GfxInterface::SwapBuffers()`/`GXBackend::SwapBuffers()`.
- Adapted the Wii port's GX backend logic into `GXBackend.cpp/.hpp`: direct vertex streaming, fixed vertex descriptor setup, TEV color/alpha combiners for constant-factor and diffuse paths, `ZunMatrix` transpose/projection depth remap, viewport/scissor conversion, blend/depth state mapping (including Wii's `BLEND_ONE` mapping), alpha compare, and clear-after-present flag.
- Switched the texture pipeline to `GX_LINEAR` filtering for the initial run and made `SetTextureFilter()` a no-op since textures are created with linear filtering. Will explore nearest filtering later on to experiment with how it would affect pixel quality. Kept the existing GameCube texture-format/table pipeline instead of copying Wii's RGBA8-only implementation so I can preserve memory space.
- Restored the missing `GameWindow::InitD3dRendering()`/`InitD3dDevice()` setup from the Wii/original flow: dummy 1x1 texture, initial view and perspective matrices, viewport query, blend/depth enable, fog defaults, and `ScreenEffect::SetViewport(0)`. Added `platform_getFramebufferWidth()` and `platform_getEfbHeight()` for viewport conversion.
- First Dolphin run displayed the `th06logo.jpg` splash screen upside down. Confirmed the geometry was upright and the texture upload needed vertical row conversion for GX's bottom-up texture layout. Added row flipping in `UploadTiledTexture()`; a headless Dolphin capture then read the logo screen text upright.

**Next**
- confirm that the actual title screen (title00.jpg + title ANM sprites) renders upright and are properly scaled
- verify title ANM scripts/sprites, alpha blending, depth ordering, and perspective/orthographic matrix behavior
- Validate GX_TF_RGBA8, GX_TF_RGB565, and GX_TF_RGB5A3 uploads across real ANM textures
- Test current GX_LINEAR filtering against the existing half-texel UV inset in `AnmManager::LoadSprite()`
- Check Draw() behavior for very large batches (>65535 vertices) and add chunking if needed 
