# Backend

platform.c/.h -> A plain-C hardware abstraction layer which replaces most of SDL. It is supposed to handle VIDEO/GX display initialization, framebuffer initialization, tick timing, delay support, audio, font, shutdown, and render lifecycle hooks at libogc2's level. Presentation is handled by GfxInterface::SwapBuffers()/GXBackend::SwapBuffers().

platform_controller.c/.h -> Handles pad scanning and button interaction on the libogc2 side. Converts PAD's button bits into a neutral bitmask where the order matches the GCButton enum. It converts the PAD's channel connection bits to a 1 << channel bitmask so that Controller.cpp can read them to use in the actual game, and it also exposes raw stick values.  

platform_utils.c/.h -> Contains low-level util functions (SYS_Report debugging, directory changing, etc.) which don't need to be specific to any of the game's variables, structs, methods, etc.  

GXBackend.cpp/.hpp -> Replaces the FixedFunctionGL backend from the decomp with the GfxInterface rendering backend using libogc2 GX. Handles how the resources initialized in platform.c are to actually get used (Buffer swapping, error handling, drawing, state handling, etc.) 

graphics/GfxInterface.hpp -> Defines the GfxInterface contract used by the graphics backends; Declares enums and handle types for textures, virtual functions for rendering options, primitive types, transform matrices, vertex attributes, and blend/depth/color state.

FileSystem.cpp/.hpp -> Provides file I/O helpers such as UTF-8 file opening, embeddeed asset lookup, PBG3 archive reads, and guarded save-file writes. 

Controller.cpp/.hpp -> Translates the raw inputs from platform_controller.c into the game's input model to perform in-game actions.

GCButtons.hpp -> Defines the GCButton enum and kGCButtonMap table used for GameCube button mapping and rebinding. 

SoundPlayer.cpp/.hpp -> Handles sound-effect and background-music state for WAV (sound buffers, volume/playback queues, background music playback, mixing scaffolding, audio output, WAV decoding) 

MidiOutput.cpp/.hpp -> MIDI file parser, track sequencer, and playback state machine when the config is using MIDI mode. Also contains its own time callbacks and device input handling

midi/MidiDefault.cpp/.hpp -> Provides a no-op MIDI device fallback used when no MIDI api is available - logging unsupported MIDI warnings and returning success until the MIDI api is fully built out in platform. 

TextHelper.cpp/.hpp -> Manages the text buffer Surface, UTF-8/Shift-JIS detection/conversion, alpha gradient and blending helpers, and contains the text-to-texture rendering entry point.

main.cpp -> App entry point. Call order is as follows:

1. mounts libfat
2. change to asset dir
3. initialize display and config
4. constructs game window state
5. initialize rendering
6. initialize sound
7. read controller connection
8. register supervisor chain

GameWindow.cpp/.hpp -> Defines game window dimensions and viewport scaling constraints. Owns the frameloop as well

# Engine

Supervisor.cpp/.hpp -> Defines the global supervisor state machine and configuration structures from each subsystem. Also owns main chain registration and coordinates the game's modes

Chain.cpp/.hpp -> Implements a priority-based chain scheduler for callbacks

ChainPriorities.hpp -> Defines the numeric calc and draw chain priorities used to order supervisor, ASCII, menu, ending, game manager, stage, player, enemy, effect, bullet, GUI, result screen, replay, and screen-effect callbacks.

ZunTimer.cpp/.hpp -> This implements the game's ZunTimer type for integer frame timing with subframe accumulation and interpolation, including popup-style initialization and slowdown-aware frame rate scaling. Its increment, decrement, tick, and conversion helpers are used throughout gameplay and animation code. 

ZunMath.cpp/.hpp -> Provides the vector, matrix, viewport, and math helpers used by the game. It includes ZunVec2/ZunVec3/ZunVec4, matrix operations, bit and rotation helpers, trig wrappers, ZunViewport::Set/Get backed by GfxInterface, and the orthographic inverse-viewport matrix helper.

ZunColor.hpp -> Defines the ZunColor color type, the TH06_COLOR_* color constraints, and the macros for packing, extracting, and combining alpha/RGB components.

ZunEndian.hpp -> Provides endian-safe little endian wrapper types, load/store helpers, and raw vector/struct wrappers. Some of the game data is in little-endian format, and this makes it to where said data can get read properly on the big-endian Gecko processor 

ZunMemory.hpp -> Contains small inline wrappers for memory management 

ZunResult.hpp -> Defines the ZunResult enum with the ZUN_SUCCESS and ZUN_ERROR result values used by initialization and loading functions throughout the port

utils.cpp/.hpp -> Provides shared utility macros and functions. Some of them are button-press macros, angle normalization, vector rotation helpers, and debug console printing through passing the `tmpBuffer` to `platform_debugPrint()`

i18n.hpp -> Contains Japanese and English localized string tables and selects the active language through TH_LANG. Used for asset/config filenames, error messages, logging strings, and UI text macros.

GameErrorContext.cpp/.hpp -> Implements the global `g_GameErrorContext` buffer for error and log messages, writing to log.txt and skipping safely when no file is available.

# Animation/Asset Handling

AnmManager.cpp/.hpp -> Defines the animation engine's sprite, script, texture, surface, and vertex-buffer tables. It also provides loading, script execution, state, projection, and drawing. 

AnmVm.hpp -> Defines the animation VM structures, including AnmLoadedSprite, ANM script opcode constraints, AnmVmFlags, and the AnmVm state and initialization helpers used by scripts and draw code. Stores position, rotation, scale, color, timers, script pointers, sprite pointers, and interpolation state for each animated sprite instance.  

AnmIdx.hpp -> Defines the ANM file index constraints and script/sprite offset constraints used by gameplay, menus, states, results, endings, and music room code

Surface.cpp/.hpp -> Handles image pixels. Defines `Surface` and `Rect` pixel-buffer types and TEX_FMT_* format constraints. The source file implements allocation/freeing, Provides PNG/JPEG decoding through a vendored header file shown later on in this list called `stb_image.h` into RGBA, and conversion between RGBA and RGB24 formats.

pbg3/FileAbstraction.cpp/.hpp -> Defines the file abstraction interface and implementaion used by the PBG3 archive parser to handle those files.

pbg3/IPbg3Parser.cpp/.hpp -> A bit-level PBG3 parser base interface and shared helpers for reading varints, magic values, strings, bits, and byte-aligned data from archive streams. Maintains file offset, size, current byte, bit position, and CRC state.

pbg3/Pbg3Parser.cpp/.hpp -> Implements the concrete PBG3 bitstream parser by combining IPbg3Parser with FileAbstraction over an opened archive file providing bit, byte, seek, and aligned-read operations.

pbg3/Pbg3Archive.cpp/.hpp -> Owns PBG3 archive loading and access, which includes header validation, entry-table parsing, filename lookup, entry-size queries, raw reads, and decompression into memory. Also maintains the global archive pointer table `g_Pbg3Archives`.

thirdparty/sjis_converter.cpp/.h -> Converts Shift-JIS encoded strings into UTF-8 using the lookup table data. 

thirdparty/sjis_conv_table.h -> Contains the lookup table mentioned prior for sjis_converter to use

thirdparty/stb_image.h -> Third party code used by Surface.cpp to decode PNG and JPEG data from memory 

# Gameplay

GameManager.cpp/.hpp -> Owns the active game session state (score, high score, bombs, difficulty, etc). Registers its update/draw chain callbacks, manages stage/game transitions, sets up cameras, and exposes scoring and progress helpers to other source files. 

Stage.cpp/.hpp -> loads and parses stage data and scripts, manages stage backgrounds/camera/sky state, updates stage objects and timeline instructions, and renders stage objects and effects. Coordinates stage progression, spellcard state, and stage-specific objects through the chain scheduler. 

Player.cpp/.hpp -> implements the player character, including movement and focus speed, direction handling, shot firing, bombs, character/shot power data use, hitbox and collision checks, invulnerability/death/respawn states, and helper calculations. It updates player state and provides functions used by bullets, enemies, items, and bosses to interact with the player. 

Enemy.hpp -> defines the enemy entity data and related bullet/laser shooter structs, enemy flags, timers, ECL context references, and helper types used by the enemy manager and ECL instruction code.

EnemyManager.cpp/.hpp -> manages the enemy pool and boss list, handles enemy spawning and lifecycle, runs the stage enemy ECL timeline, computes random item drops, tracks active spellcards, and updates/draws enemies through its chain callbacks.

EclManager.cpp/.hpp -> defines the ECL timeline and instruction structures, variable identifiers, ECL context state, and parsing helpers used to interpret enemy scripting bytecode. It provides the shared data model consumed by EnemyManager and EnemyEclInstr.

EnemyEclInstr.cpp/.hpp -> implements the enemy ECL instruction handlers, including variable access, arithmetic, directional and timed movement, bullet-shooting operations, and stage or boss-specific special instructions. These functions execute the enemy scripting operations interpreted for each enemy.

BulletManager.cpp/.hpp -> handles enemy bullet and laser pools, including spawn patterns and aiming modes, movement and acceleration, graze/collision checks, and update/draw logic. It manages bullet lifetime and state through the chain scheduler.

BulletData.cpp/.hpp -> contains the per-character and per-shot-type power and shot configuration tables used by Player when firing and scaling player shots.

BombData.cpp/.hpp -> defines the bomb behavior table and implementations for each character and shot type, including bomb calculation logic, bomb drawing, associated sprite scripts, and viewport darkening effects. 

ItemManager.cpp/.hpp -> owns the collectible item pool, spawning, item-type behavior, movement toward targets, collection effects, and update/draw logic. It handles power, point, bomb, life, full-power, and score-related item behavior.

Effect.hpp -> defines the Effect particle-effect instance structure, callback result/type definitions, and EffectInfo data used by the effect manager to drive sprite-based particle effects.

EffectManager.cpp/.hpp -> manages the particle effect pool, registers its chain callbacks, spawns effects at positions with colors and counts, runs effect update callbacks such as splash and attract animations, and updates/draws visible effects.

ReplayData.hpp -> defines the replay file structures, including input records, per-stage replay data, headers, metadata, and score/random-seed fields used for recording and loading replays. 

ReplayManager.cpp/.hpp -> handles replay recording and playback, demo input injection, replay validation, saving and loading replay files, and chain callbacks for updating/drawing playback. It coordinates with gameplay input and replay data structures.

Rng.cpp/.hpp -> implements the deterministic RNG used by gameplay, including 16-bit and 32-bit random values, float conversions, range helpers, and seed/generation-count state. Its algorithm matches the original game behavior, so it is kept deterministic across runs. 

# UI

MainMenu.cpp/.hpp -> implements the title screen and menu state machine, including startup loading, options, key configuration, difficulty/character/shot selection, score/replay menus, practice level selection, and transitions to gameplay or other modes. It loads title ANM files and background surfaces, updates menu VMs, and draws menu elements through AnmManager.

Gui.cpp/.hpp -> implements in-game dialogue and message-box logic, including message instruction parsing, portrait and text display, message timing/waiting, music/stage-result opcodes, and GUI chain update/draw behavior. It works with AnmVm and AnmManager for portrait and text animation.

AsciiManager.cpp/.hpp -> manages on-screen text elements, including strings, popups, FPS/debug text, and formatted text used by menus and HUD. It owns AnmVm text sprite instances, registers chain callbacks, and draws text strings and popups through the animation manager.

MusicRoom.cpp/.hpp -> implements the music room UI, including loading track descriptors, displaying song titles and descriptions, handling cursor/input selection, and playing the selected track through the supervisor. It loads the music room surface and ANM files and updates/draws its sprites through the chain system.

ResultScreen.cpp/.hpp -> implements the result, high-score, spellcard-record, and replay save/load screens, including score file format structures, screen state transitions, name-entry/keyboard handling, and statistics display. It manages score/replay persistence and drawing through animation and text helpers.

Ending.cpp/.hpp -> implements the ending sequence, including ending script parsing/execution, fades, background scrolling, music changes, staff-roll animation, and ending screen state updates/draws. It loads ending assets and runs scripted camera/sprite effects through the chain system.

ScreenEffect.cpp/.hpp -> implements full-screen visual effects such as fade-in, fade-out, and screen shake through chain callbacks. It performs viewport changes, colored rectangle drawing, and clear/color-buffer operations used by menus, gameplay, and transitions.

StageMenu.hpp -> declares the in-game pause and retry menu state (StageMenu), including menu sprites, state/frame counters, and update/draw method declarations used for the pause/retry UI flow.
