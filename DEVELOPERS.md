# Dragon Quest VI - native PS Vita port: developer documentation (end-user README: README.md)

Android "Dragon Quest VI" (Unity 4.7 + Mono front end, `libdq6core.so` game logic) rebuilt as a **native Vita app**:

* `libdq6core.so` (NEON build, all game logic) and `libsdlib_android.so` (audio, OpenSL ES) are loaded with the so-loader and driven
  through their narrow C interface (`GameUpdate(pad)` + int/float packet arrays + the MenuPort mailbox).
* Everything Unity/Mono did - ~22k lines of C# (22 165 in the DQ6 decompile) that turn those packets into scenes, UI and effects - is ported line by line to C++20 on top of a
  small **mini-Unity** engine (`include/miniunity*`) that renders with vitaGL.
* Assets come from the converted pack (`tools/convert`), not from Unity files.

The design reference is [`docs/arch-dq5/`](docs/arch-dq5/README.md) (indexes 01..07). It was written for the DQ5 port, whose engine this repo inherits: DQ4/DQ5/DQ6 on Android are the same engine family, so the frame loop, packet protocol, mini-Unity contract, shaders and landscape design described there still apply, with the DQ6 deltas listed below and in [docs/DQ6_TODO.md](docs/DQ6_TODO.md). How this repo was derived and the working rules are in [docs/PORTING_FROM_DQ5.md](docs/PORTING_FROM_DQ5.md).

## Status (DQ6, 2026-10-30)

Checked in Vita3K only (no real hardware, ever):

* so-loader: `libdq6core.so` + `libsdlib_android.so` load, link and run; the converted DQ6 pack (44 229 objects) opens; the boot reaches the title screen and the English start menu, which render in landscape (development log and screenshots of 2026-10-30). Audio callbacks ran without underruns in that log.
* UI: every MenuPort screen id 1-113 builds and renders (see "DQ6 re-run" in the UI section); the table is complete (no `UNPORTED` screen).
* The Python converter and the web converter produce the same pack (checksums below); the Release build compiles and links (`dqvin.vpk`).

Ported from the DQ6 C# but **not verified in play** (what the Coverage table in `README.md` has not reached counts as unverified): `FldObject`, `Chara`, `Field`, `FieldSymbol`, `Endroll`, `Capture` and the new shaders, `SlimeCurling`, the DQ6 `InputName` keyboards. Disabled until re-derived: `WarpTest`, `BattleTest`, `DevCheats` gold/party. Open: Portal command, "Extra Button", landscape screen mask. Details and the grep key (`TODO(devtools)`) are in [docs/DQ6_TODO.md](docs/DQ6_TODO.md).

### Data layout and development machine layout

* **On the Vita** (`ux0:data/dqvi/`, `DATA_PATH` in CMake; produced by `tools/make_data.py` or `web/`): `lib/*.so`, `main.obb`, `assets/{filelist.bin,ct.inf}`, `pack/` (index.bin 3.2 MB, meta.pak 3.8, mesh.pak 43.3, tex.pak 157.4, blob.pak 19.4: about 227 MB; about 432 MB with the OBB), `cg/*.bin` (5 blobs), `config.txt`; written at run time: `saves<slot>/`, `dqvin<slot>.log`, optional `dqvin<slot>.cfg`, `trace.on`, `trace/`.
* **On the development Mac** (everything under `work/` is gitignored; worktrees live in `work/wt-*`): `work/extract/apk` (extracted APK), `work/extract/cache/com.square_enix.android_googleplay.dq6/main.112...obb`, `work/extract/unity` (staged serialized files), `work/extract/pack` (the reference pack), `work/re/bin/*.so`, `work/re/cs_out/{Assembly-CSharp,Assembly-CSharp-firstpass}` (ILSpy output), `work/re/proj_game` (Ghidra). `tools/setup_data.sh` symlinks these into Vita3K's `ux0:data/dqvi` (`--copy` for hardware staging). The DQ5 reference (read-only) is `/Users/frangar/Fun/dqv/`.
* **Reference checksums** (`tools/make_data.py`, `web/src/pipeline.ts`): APK md5 `fad02fbb1bd3342a2cc43c33cb0e168b`, OBB md5 `58c3765a843d63a46163cbe21926cf4f`; pack sha256 in those two files. The pack header magic is `DQVI` (the 4-byte truncation of `b"DQVIP"` in `dqvi_convert.py`, which is what `dqvi_pack.c` compares); `web/src/pack.ts` writes the same. (`DQVI_MAGIC_INDEX` in `dqvi_pack.h` says `DQVP` but is not used by the loader.)

### DQ6 vs DQ5: native interface and packets

The native core is not the same binary (12 972 exports vs 13 088); the full list is in [docs/DQ6_TODO.md](docs/DQ6_TODO.md) and `docs/PORTING_FROM_DQ5.md`. What differs in the host <-> native protocol, as ported:

* `DevInit(assetsPath, savePath, lang)` has no `deviceInfo` argument (no GPU name probing in `Boot`); `FieldSet(Vector2[] dst, int opt)` reads the world map itself (`fld::FieldData::setMeshInfo`), so the tile list no longer comes from the host (`field_patch` re-derived: four sites).
* `NativeManager`: bit 16384 of the character command carries a hue (one float) instead of the shadow position vector; `mesh_on_off` has one operand (slot | visible << 12); map-object animations report the displayed position every frame; an event-camera move re-billboards everything for that frame.
* MenuPort: the item table has 114 ids (`makeFuncList`), frame ids are mostly +20 against DQ5 (`FRAME_ENUM`, 547 ids); new screens ChangeName, MenuSelect, Status_Detail, Dama, BlackSmith, Contest, Curling (category 5), BattleSlime; port-0 command 6 (Portal) is ignored. Removed vs DQ5: `CgController`, `SlimeTouch*`, `Volcano`, MonG/MonsG screens, Sugoroku, SlimeRace_BetC.
* Debug entry points: `DebugSetValue` is a different switch (0x11..0x16 / 0..3) and the debug map names / `Global::start*` names differ, hence the disabled harness tools.

> **End users**: see `README.md` (`tools/make_data.py` builds `ux0:data/dqvi` from an APK+OBB; Release builds have no developer tools, `-DDQVI_DEV_TOOLS=ON` / Debug enables test scenes and scripted UI).

## Build / run

```sh
export VITASDK=/usr/local/vitasdk PATH=$VITASDK/bin:$PATH
git submodule update --init           # lib/vitaGL (pinned at 76f43e6)
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Debug .. && make -j10     # -> build/dqvin.vpk, eboot.bin
cd .. && tools/setup_data.sh          # once: libs/filelist/obb/pack into Vita3K's ux0:data/dqvi (symlinks; --copy for hardware staging)
tools/run_vita3k.sh 40 "300,600"      # install VPK, run 40 s, screenshots at frames 300 and 600
```

`run_vita3k.sh` leaves `build/dqvin.log` (our log), `build/vita3k-run.log` (emulator log), `build/vita3k-stdout.log`, `build/shots/dqvin_fNNNNN.jpg`. **Always read both logs.**
Several agents share one Vita3K install: the script never `pkill`s; it starts the emulator with `exec -a v3k-dqvin` so another agent's `pkill -f MacOS/Vita3K` does not hit it,
and screenshots are requested by the app itself at the given *frame numbers* (`ux0:data/dqvi/dqvin.cfg`, `VITA3K_SCREENSHOT` printf) so file names are unique.

* Debug builds log everything (`l_debug/info/warn/success`, file reopened per line so a crash loses nothing); Release only errors. `-DDQVI_FAST_BOOT=OFF` restores the real logo timing (1 s / 3 s / 1 s).
* Packet trace: create `ux0:data/dqvi/trace.on`, run, then `tools/pktdump.py <fs>/ux0/data/dqvi/trace` (per-frame summary, flags desynchronised streams).
* `tools/check_imports.py` checks `source/loader/dynlib_table.inc` against `refs/imports_*.txt`. `tools/convert/` = pack converter (Python; `tools/make_data.py` creates `tools/.venv`, on the development Mac use `/Users/frangar/Fun/dqv/tools/venv/bin/python -I tools/make_data.py --no-venv ...`), format in `tools/convert/FORMAT.md`; `web/` = TypeScript port of the same converter that runs in the browser (end-user setup page, see `web/README.md`; it must stay byte-identical to `tools/convert`: after changing either, run `node web/test/convert_node.mjs` and compare), `make -C tools/convert test PACK=...` validates a pack with the runtime loader.
* Data layout: see "Data layout and development machine layout" above.
* Constants (paths, load addresses, 408x544 logical size, language, device info) are in `source/config.h`.

### Screen layout (landscape, docs/arch-dq5/07_LANDSCAPE.md)

Runtime setting `layout=landscape|split|portrait` in `ux0:data/dqvi/config.txt` (read through `platform/cfg`, a per-slot `dqvin<slot>.cfg` overrides it; `ui_side=left` puts the panel on the left). Default **landscape**: the 960x544 surface is the world (cameras keep the vertical extent of the
game's 0.75 "tablet" layout and widen the horizontal one), the UI is the unchanged 408x544 tablet layout in a rect-clipped `MenuCamera` panel on the right; while a menu/message window is shown the world slides left by half a panel (`Layout::ShiftNdc`) so the party stays visible.
`split` = world in the 552 px left of the panel (nothing overlaps), `portrait` = the old 408x544 pillar-boxed surface. CMake `-DDQVIN_LANDSCAPE=OFF` is a kill switch (portrait only). All layout code goes through `game/Layout.hpp` (`Layout::Aspect(cameraAspect)` replaces every
`Camera.aspect` read of the C#; `UiRect/WorldRect`); **never read `Camera.aspect`/`Screen.width` directly in ported UI/camera code**. Things that must cover the whole surface although the MenuCamera is only the panel (fades, battle clear plane, Capture effects) live on the full-surface cameras of `Fade::FullCamera`.
Input scripts: touch coordinates are UI-panel pixels (`tools/newgame_script.txt` works in every layout).

## Layout and file ownership

Work packages are the ones of `docs/arch-dq5/05_PORTING_MAP.md` §3. **One owner per directory/file; headers are contracts** (change them with a note at the top of the header and tell the owner).
`CMakeLists.txt` globs `source/**.c|cpp` (`CONFIGURE_DEPENDS`): adding a file under your directory needs no CMake edit.

| path | owner | content |
|---|---|---|
| `include/miniunity.hpp`, `include/miniunity/{math,coroutine,object,assets,components,statics,engine}.hpp` | WP1 owns the file set; WP2 may extend `components.hpp`(Camera/Renderer/TextMesh) and `assets.hpp`(Shader/Font/RenderTexture) | the mini-Unity API (docs/arch-dq5/03_MINI_UNITY.md contract, split by owner) |
| `source/engine/math.cpp object.cpp coroutine.cpp statics.cpp engine_core.cpp pack_glue.cpp stubs.cpp engine_internal.hpp` | **WP1** engine core | Transform/GameObject/lifecycle/Destroy, coroutine runner, Time/Screen/Input/Debug, `Resources` over the pack, stubs for colliders/Animation/Instantiate (TODO) |
| `source/engine/renderer.cpp backend.hpp backend_vitagl.cpp shaders.cpp assets_gl.cpp` | **WP2** renderer | Camera/Renderer/Material/render loop, vitaGL backend (logical FBO, present, FFP draw), `ShaderDesc` table (FFP subset), Texture2D/RenderTexture GL glue |
| `source/shaders/` (empty) | WP2 | CG programs (`*.cg`, docs/arch-dq5/04_SHADERS.md §4) |
| `source/native/` (`native_bridge`, `sdlib_bridge`, `packet_recorder`, `asset_manager`) | **WP3** | typed `so_symbol` bindings of libdq6core/libsdlib, trace recorder, NDK asset shim |
| `source/platform/vita_input.*` | **WP3** | SceCtrl/touch -> pad bits, Unity touches, logical coordinates (06) |
| `source/game/{GameMain,GameLoop,Global,Boot,MainLoop,NativeManager,TouchPad,Levels,Sound,Cleaner,ApplicationQuit}.*` | **WP3** | boot orchestration, frame loop, the C# glue classes (Sound and ApplicationQuit are mostly stubs) |
| `source/game/{MenuPortSystem,MenuParts,MenuMessage}.*` (+ future MenuPort*, MeshMaker, eIndent, TapToStart, InputName, MenuPortItemTable...) | **WP4** UI | MenuPort mailbox, UI framework, 68 screens |
| `source/game/{SceneCamera,BackColor,Fade,BillboardObject,Chara,Riseup,MeshChara,ParticleSystem}.*` | **WP5a** sprites/camera | |
| `source/game/{FldObject,FbxObject}.*` (+ ChunkFile) | **WP5b** map models | |
| `source/game/Field.*` (+ FieldSymbol, Volcano, BlinkMapSymbol) | **WP5c** world map | |
| `source/game/{Capture,Spotlight,Sepia,NetConnectionStub}.*` (+ Endroll*, CgController, SlimeTouch*) | **WP6** effects | |
| `source/game/DemoOverlay.*` | WP2 (dev aid) | copyright quad + colour clear; delete when the real UI draws |
| `source/loader/`, `source/compat/`, `source/jni/`, `source/utils/`, `source/main.cpp`, `source/config.h`, `lib/` (except vitaGL) | **WP3** platform | so-loader, bionic<->newlib shims, FalsoJNI tables, logger |
| `source/pack/dqvi_pack.{h,c}` | converter owner | runtime pack loader (C99), identical to `tools/convert` output format |
| `tools/convert/` | converter owner | pack writer + docs (`dqviconv`, identical to the DQ5 converter apart from names) |

Header-first rule: a package's public API (`game/X.hpp`, `include/miniunity/*`) is committed with stub bodies before anyone depends on it; stub bodies call `DQVI_STUB()`
(`game/stub.hpp`), which logs `STUB <signature>` once - so the dqvin.log of any run lists the unimplemented API that the native side actually used.
`NativeManager.cpp` already calls every WP5/WP6 entry point listed in 05 §3 "interfaces (2)".

### Frame loop (game/GameLoop.cpp)

`vita_input::Poll` -> `Engine::BeginFrame` -> `RunUpdate` (Start queue, `TouchPad.Update` (pad word), `MainLoop.Update` (`NativeManager.Update` = `GameUpdate`), then coroutines (Boot logos, `MainLoop.Start`))
-> `RunLateUpdate` (`MenuPortSystem.LateUpdate` = `UnityRenderEvent(1)` first) -> `Render` (cameras by depth into the logical FBO) -> `Present` (centred blit, `vglSwapBuffers`, interval 2) -> `EndFrame` (deferred Destroy, deferred `LoadLevel`).
Level builders (`game/Levels.cpp`) stand in for scene loading ("mainData": Main Camera + Boot; "dq6sp"/level0: MenuCamera + TouchPad, MainCamera + MainLoop; MPad meshes are not built).

## Conventions (keep ports diffable against the C#)

* Same class, member and method names as the C# (`NativeManager::cmd_fld_load`, `Chara::SetPattern`, `m_fld`, `s_camera_pos`...), same static/instance split, same control flow; the C# file is the spec and is named in the header comment of every ported file
  (`work/re/cs_out/Assembly-CSharp/<Class>.cs`). **Never improve game logic**: the native core expects the exact C# reaction (frame counts, flag bits, message formats).
* C# -> C++: properties are public fields (`localPosition`, `layer`, `enabled`, `color`) except where Unity computes (`position()/setPosition()`, `rotation()`, `eulerAngles()`);
  `null` -> `nullptr`; `List<T>` -> `std::vector`; `IEnumerator` -> `Coroutine` (`yield return 0` -> `co_yield 0`, `WaitForSeconds` -> `co_yield WaitForSeconds{s}`);
  `Debug.Log` -> `Debug::Log(fmt, ...)`; `Object.Destroy` is deferred to the end of the frame.
  Full table in the header comment of `include/miniunity/object.hpp`; Unity 4.7 semantics that the game relies on: docs/arch-dq5/03_MINI_UNITY.md §2.
* Header-first stubs never silently succeed on semantic APIs that return data; they return neutral values and log once.
* Everything runs on **one** thread (the game thread, 4 MiB stack); libsdlib's update thread and the OpenSL callback are the only others. GL only on the game thread.
  Do not cache GL state across `UnityRenderEvent` (it binds its own texture): the backend re-binds and sets full state in every draw.
* Native packet arrays (`NativeManager`, `MenuPortSystem`, `ParticleSystem`) are file-static and never freed: libdq6core keeps raw pointers.
* Floats crossing into libsdlib (`SdLib::SoundCtrl_SetVolume`...) go through softfp trampolines (`loader/softfp_wrappers.hpp`); libdq6core's entry points take only ints/pointers (called directly).
* Commit messages end with a blank line and the Co-Authored-By trailer; never commit game binaries, the pack or build dirs (`.gitignore`).

### UI framework (WP4a) and the WP4b recipe

`game/MenuPortSystem` (LateUpdate = `internalUpdate`: `UnityRenderEvent(1)` first, then port-0 commands, push-state machine, per-port `NoticeReceive`/`Update`) -> `MenuPort` (`Param` view of one
native->host message, `Send/SendInts/SendBytes` variadic like the C# `params`) -> `MenuPortItem` (category 1: parts list + id tables) / `MenuMessage` (category 2) / WP6 ports (weak factories in `ui_weak_stubs.cpp`).
`MenuParts` + `MeshMaker` + `MeshList` + `eIndent` + `FRAME_ENUM` are line ports of the C#; `IBase` changers are `std::shared_ptr`, delegates are `std::function`; `new GameObject().AddComponent<T>()` -> `(new GameObject())->AddComponent<T>()`.
**DQ6 UI delta**: `game/MenuPortItemTable.hpp` (header = workflow). The table is the DQ6 `makeFuncList` (114 ids, `MenuPortItemTable.cpp`); no `UNPORTED` screen is left. A screen's DQ5->DQ6 delta is carried with `tools/menu_merge.py Make_X` (3-way merge of the DQ5 C#, the DQ6 C# and the ported C++, both through `tools/menu_cs2cpp.py`); screens new in DQ6 are in `MenuPortItemTable_Town.cpp` / `_Curling.cpp`. `FRAME_ENUM.hpp` is generated from the DQ6 C# (547 frame ids; the screens use the numeric literals of the C#, mostly +20 against DQ5). `PortalButton` (JA-only start-menu banner), `InputName` (JA hiragana/katakana + dakuten keyboard, 16-letter campaign-code keyboard; frames 305-309), `SlimeCurling` (`game/SlimeCurling.*`, MenuPort category 5; pad play = virtual stylus: d-pad/stick move, L slow, R fast, Cross = stylus down).
Languages (`GetLangages`): JA 0, EN 1, KO 2, zh-TW 3, zh-CN 4 (DQ6 reads `ja`; DQ5 had no JA branch and defaulted to 1). Fonts (pack names, lowercase): `menu/gmarugopro-m/gmarugopro-m` (JA), `menu/se-garrir/se-garrir` (EN), `menu/fotk-ydhopel/fotk-ydhopel` (KO), `menu/fzhtk_tl/fzhtk_tl` (zh-TW), `menu/fzhtk_sl/fzhtk_sl` (zh-CN); atlases `menu/menutexture`, `menu/button`, `menu/framedata`; large maps `menu/map/dq6ds_ulmap0|dlmap0` (RGB24 1024x1024 + the 8 "explored" patches after byte 3145728).
Test without playing through the game: `CFG_EXTRA='ui_open=150:53\nui_press=450:16,520:16\nui_tap=640:13002' tools/run_vita3k.sh 100 "700,900"` (`game/UiSelfTest.hpp`: scripted pad presses, screens built on spare ports, simulated button taps).

### Map models (WP5b)

`game/FldObject` (line port of FldObject.cs + `ChunkFile.hpp`): `Load("map/c/ca/out/caout1")` instantiates `<name>.fld` (prefab: one child per model, grandchildren = vertex-animation shapes) and parses `<name>.map` (FMAP/FMDL/FETC/FSEQ/FSQD/FPMV/FEMV/FPAM/FPLP/FEAN/FCAN/FSRA chunks); shaders are chosen per material from the texture name / `Texture2D::origFormat` (`set_shader`, 04_SHADERS 3.2). The title screen background is map `map/ev/ev17/out/ev17` (event camera 1). `game/FbxObject` = `fbx/cNNNN` skinned models + `Animation` ("Take 001"...).
Viewer without the game: create `ux0:data/dqvi/fldtest<slot>.on` with one line per map `"<path> [dispScale] [frames] [mapCamera, 0 = free orbit] [elevation]"` (or `fbx/c0003 1 100 <animNo>`) and run `tools/run_vita3k.sh 40 "60,200,340"`; `tools/hosttest/run.sh <pack> --fld <map>...` loads/animates/sweeps maps under ASan on the host.

### World map (WP5c)

`game/Field` (Field.cs): `Field::Init` (op 29) builds the 25 x 40 quad grid + an orthographic `FieldCamera` (layer 9, mask 512, disables MainLoop's camera); `SetIndexList` (op 30) calls the native `FieldSet` (needs `DevInit`: PowerVR half-texel bias comes from deviceInfo) to fill the tile UVs; `FieldSymbol` = the atlas icons (DQ6: 53 symbols, `SetInfo`/`ChangeMesh`; `Volcano` does not exist in DQ6, so a plain quad is used; DQ6 `Field` also has `Init(type)`, two `MeshField`s, `Field/field0..3`, `Field/symbol`, camera y 850 / far 950); `BlinkMapSymbol` is the red blinking dots of the city map (MenuPortItemTable ICityMap code 3).
Viewer: `ux0:data/dqvi/fieldtest<slot>.on` with lines `"<col0> <row0> [scale] [frames]"` (atlas block shown in the grid, all symbols beside it) boots normally but holds NativeManager paused; `tools/run_vita3k.sh 40 "150,270,390"`.

**UI visual checklist (DQ5 baseline, WP4, Vita3K, `ui_tour`, 2026-10-27; the DQ6 re-run is below the table)** - every screen was built, filled by `MenuPortItem::DebugFill` (sample text, visibility codes) and screenshotted; result = layout/atlas/text sane unless noted.
Run: `CFG_EXTRA='ui_tour=150:57,150:58,...' tools/run_vita3k.sh 75 ""` -> `build/shots/dqvin<slot>_ui<ID>.jpg`.
| family | ids | result |
|---|---|---|
| title / start | 52 53 54 (+55 74 WP3) | OK (real flow verified with native: labels, grey disabled entries, back button) |
| main menu | 1 2 3 4 5 6 7 8 9 10 11 13 14 18-23 | OK; 12 Chapter shows a grey 450x450 box: `Menu/map/hyodai1` does not exist in the original resources (C# would NRE) |
| shop / inn / church / bank / museum | 57-72 | OK (frames, +/- buttons, paging arrows, item panels) |
| battle menus | 29-43 | OK (status bars, command icons, target frames, battle-IM tabs); 38/42 partially empty until native fills codes |
| maps | 24 ShopMap, 25 CityMap, 26 WorldLargeMap, 28 Encyclopedia | 24 shows the shop interior picture, 28 the parchment + 12 buttons; 25/26 empty until native sends the map name/flags (not exercised) |
| casino / minigames | 44-51 78-79 81-91 93-101 | OK; ids 87 89 90 91 97 98 show nothing without native codes (invisible by design) |
| network (offline) / license | 75-77 / 80 | OK; license text scrolls, privacy button reacts to the touch ray |
| not exercised | 26/25 with real data, 85/86/92 content, touch hit-testing on real hardware | |
**DQ6 re-run (2026-10-30, ids 1-113 in two runs, 0 ERR/UNPORTED in the log)**: every id builds and renders with the right window frame; the new ids 85/86 ChangeName, 96/97 MenuSelect, 98-100 Status_Detail, 101/102 Dama, 103-106 Curling, 107 BlackSmith, 108 Contest, 109-111 BattleSlime, 113 TargetCharaList2 are sane; 92 / 112 (ShopPicture) stay empty until native sends codes; 12 Chapter is still the white box (`Menu/map/hyodai1` is not in the DQ6 pack either). Not exercised: pad focus on the new screens through the real native flow, Curling play, JA keyboard, the CityMap mask texture.
Contact sheets: `build/ui_sheets/sheet1..6.png` (not committed); per-screen shots `build/ui_sheets/dqvin5_ui<ID>.jpg`.
### Battle (forced through the native debug hooks) and the decoded debug interface

`ux0:data/dqvi/battletest<slot>.on` (`game/BattleTest`): the game boots normally (title), then after `delay` frames the driver calls libdq6core's own debug entry points, as the original debug menu did: `DebugSetMapName("B-<stage>")`, optional `DebugSetValue(12, id, 0)`... `(12,-1,0)` (party), `DebugSetValue(8, g, monster<<16 | count)` for groups 0..3, then `DebugSetValue(8, 4, 0)` = `setTileId(0)`, `StageAttribute::setBtlMapName(<B- name>)`, `Encount::brew` (returns 0 at once because tile id 0, so the groups set before are kept; harmless with `noencount`), tile id 0xb, `Global::startBattle()` (game part 6). File lines: `map btl_pl_d` (the stage name: `unity_load_fld(name, 1)` copies the first **6** characters into a stack buffer and builds `map/btl/<first6>/stage/<name>`, so the stage list is the `map/btl/*/stage/*.fld` entries of the pack: `btl_dk01..05 btl_ds01 btl_mt_d/n btl_pl_d/n btl_po_d btl_sd_d/n btl_se_d btl_sn01/02 btl_wd_d/n btlc00a..btlc09c btld01a..btld18a btlf05a btlh01a btlk03a btlk10a btlm01a..btlm20b btls01a..btls23a btlt01a..btlt04b btlw00a/b`), `mon <id> <count>` (up to 4), `party <id>`, `delay N`, `repeat N`. In a warp script the same is `battle btl_pl_d 1x2 3x1`, and `fight N ID` (below).

**`DebugSetValue(kind, a, b)` as decoded from libdq6core 1.0.4** (`tools/re/decomp.sh dq6core out DebugSetValue`; the DQ5 values for items / gold / bank / coins / party / battle carried over, only the *job* kind and the cheat-flag page are new):
| kind | meaning |
|---|---|
| 2 | item bag: `a<0` empty it, `a==0` fill (`HaveItemSack::fill`), else remove every copy of item `a` and add `b` (capped at 99) |
| 3 / 4 / 5 / 7 | `setGold(b)` / `setBankMoney(b*1000)` / `setCasinoCoin(b)` / `setPlayerMedalCoin(b)` |
| 8 | `a<4`: encounter group `a` = monster `b>>16`, count `b&0xffff`; `a==4`: start the battle (see above) |
| 9 / 0xb | per-member helper (`FUN_000e9a6c` / `FUN_000e9bd4`), `b` = member, `-2` = whole party, `-1` = carriage (not decoded further) |
| 0xa | cheat flag page `a` (bits of `b`): page 0 bit 1 = `Encount::setEnable(!bit)` (no encounters), page 1 bit 0 = `setNoDamageEnable`, other bits are debug bytes (`+0x21..+0x23`) |
| 0xc | party: `a==0` clear the list, `a==-1` apply (`PartyStatus::clear` + `add` each), else append player id `a` |
| 0xd..0x10 | casino poker debug cards / high-low |
| 0x11..0x16 | member `b`: max HP, max MP, strength, agility, protection, wisdom = `a` (ignored unless the member state byte `+0xf5` is 1, 2 or 5) |
| 0x19 | time zone from a 4-entry debug table, index `a` (`StageInfo::setTimeZone`, values 1..4; `cmdSetTimezone` stores arg+1) |
| 0x1b..0x1d, 0x25, 0x28, 0x29, 0x32(a=7) | debug message / globals, not used by the harness |
| 0x3c | slime curling debug (`a` 0 and 1 = play flags, fix32 parameters `b/100`) |
| 99 | DQ5 leftover (event party 0xaf, flags 0x2f8/0x2f9/0x326): do not use in DQ6 |
| 100 / 101 / 102 | `GameFlag::set` (`b!=0`) / `remove` flag `a` in the three flag tables (`flag` uses 100) |
| 0x67 | play time = `b` hours |
| 0x68 | job debug: `a` = mode | member<<8 | sub<<16 (clear jobs, current job, job level / exp), `b` = value |
| 200 | status ailment bitmask `b` of member `a` (`a>=4` = monsters of the monster party) |

**`DebugSetMapName(s)`**: `"B-<stage>"` stores the battle stage name; `"C-<n>"` writes the chapter word (`+4` of the story object: `cmdSetChapter` stores arg+1, `startStaffroll`/`startFin` store 6, `startTitle` 7; it feeds `Encount::setupField(CHAPTER_NO, TIME_ZONE)`); `"D-880"` marks all 197 monsters as seen and adds item 0xe5 (monster book: `bookfill`), `"D-<0x385..0x389>"` = `SaveLoad::savebank(n-0x385, 3)`; `"F-<n>"` = `BasicMapLink::setDirectFieldSymbol(n, (0,0,0))` (then `field`); `"<digit>-<monster>"` = one group of `<digit>` monsters of that id on the stage of the last `B-` name + `Global::startBattle()` (`fight`); anything else is copied to the reserved map name (flag `|= 1`).

**`Global::start*` that exist in DQ6** (the exports): `startTitle` (ceremony 1 = opening/title), `startStaffroll` (ceremony 2), `startFin` (ceremony 3), `startTown(int id | const char* name)` (game part 5, also used for dungeons, castles, towers: every non-world-map place), `startField()` = `startField(9999)` / `startField(int map id)` (part 7), `startBattle`/`directStartBattle` (part 6), `startCasino` (part 8; `Global::setMinigame(0)` = poker, nonzero = slot machine with `setGameStatus(stage)` selecting `CasinoSlot::getSlotStageName`), `startBook` (part 9, monster book), `startCurling` (part 0xb, slime curling), `startFirstTown` (map 0x579), `startDebugTown` (0x6a5), `loadGame` (part 4). `getFieldMapId(FIELD_TYPE 0..3)` = map ids 1801..1804 (`fieldu`, `fieldd`, `fields`, `fieldm1`). DQ6 has **no** `startSlimeRace`, `startSlimeTouch`, `startSurechigai`, `startOpeningStaff`. The other minigames (best-dressed contest `gMI_Contest*`, `gMI_Dama*`, slime/monster arena `gMI_FightStadium*`, `gMI_BattleSlime_*`) are not game parts: `script::CmdMiniGame` (types 0 / 2 open a `setupMaterielMenu` 0x1e / 0x28 screen, 1 = casino) starts them from town event scripts, so they need the real event state (walking), not a warp.

Verified in Vita3K (`tools/coverage/battle_win.warp`): `battle btl_pl_d 1x1` + `battle_pad.txt` (pad Cross taps only) fights hero Kklm/Carver vs a mottle slime to victory ("The mottle slime is defeated. Each party member receives 2 experience points!") and the game returns to the title; `fight 3 12` gives three monsters of id 12; 6 different stages in a row load (`tour_battles`). `party` faults libdq6core (`PartyStatus::add`, DABT) when no game is loaded (title state, same as DQ5): it works after a real New Game (`party_real`, `newgame_dq6.txt`: pad-only title -> new log -> name entry -> prologue).
Battle layout: `Global.CameraInitParams[1]` view rect (0,0.275,1,0.42) scaled by aspect: the 3D view is the middle band, `SceneCamera.s_clearPlane` blacks the rest.

### Config, language, saves (WP4)

* **Config file**: `ux0:data/dqvi/config.txt` (`key=value`, `#` comments; read first by `platform/cfg.cpp`, then the per-slot `dqvin<slot>.cfg` overrides). Keys: `lang=en|ja|ko|zh-tw|zh-cn` (or 0..4; default `en`) -> `GetLangages::Init()` (Boot) -> `DevInit(lang)`, the quit dialog text, MenuParts font (`Menu/SE-GARRIR`, `GMaruGoPro-M`, `FOTK-YDHopeL`, `FZHTK_TL`, `FZHTK_SL`) and every `m_langagesNumber` branch of the screens. Verified in Vita3K for DQ5: start menu in EN, JA, KO, zh-TW, zh-CN (fonts + native canvas text); for DQ6 only EN has been seen (the OBB has `msg/{en,ja,ko,sl,tl}`; `sl`/`tl` lack `b0200000.mpt` and `opening/` has no `sl` logos); the EN atlas' rotated ("flipped") glyphs (star, down-triangle, N) render upright.
* **Saves** (sizes and the end-to-end check below are DQ5 measurements, not repeated for DQ6): written by libdq6core itself (`Backup_Write` -> `ux0:data/dqvi/saves<slot>/data1..5.dat` = 15360 bytes each (the 5 adventure logs / autosave), `data9.dat` = 512 bytes (system/options)); the host only provides the directory. Verified end to end: New Game ("Tester") in one boot -> next boot "Continue your adventure" shows `1: Tester LV 1 000:00 Prologue`. "Continue a suspended adventure" is enabled by the native suspend data; the C# never triggers it (`OnApplicationPause` only pauses sound, `ApplicationQuit` only shows the quit dialog): the native writes it from its own menu and then asks the host to quit with port-0 cmd 999 (`ApplicationQuit::Create`), so nothing extra is needed on the Vita beyond that dialog and the PS-button pause (`Sound::SystemPause`).
* **Cloud Save / Google Drive** (DQ5 verification; the DQ6 stub has the same offline behaviour, not re-run): `game/NetConnectionStub` = category-4 port in the C#'s "NotReachable" behaviour (status bit1 off, cloud ops answer 408, SQMK auth silently fails, present codes 801); the native shows "Connection failed. Please check your signal and try again." and returns to the menu (verified, no hang).

## Soak test (long-session memory / stability, Vita3K)

Tools (dev builds, `-DDQVI_DEV_TOOLS=ON`): `game/SoakStats` logs one `SOAK ...` line every 300 frames (newlib heap used/peak/arena, vitaGL pool free/total, live GameObjects/components/materials/meshes/textures (+CPU/GL bytes), open fds, open MenuPorts, frame time avg/max);
`tools/soak/make_soak.py N <ready_frame> --input input.txt > warp<slot>.on` writes N iterations of
*warp into a town/dungeon (480 f) -> forced battle on another stage fought by pad Cross taps (1320 f) -> `fieldtype 0` world map (480 f)* (DQ6 map and stage names; needs the `WarpTest` harness + `input_script=1`; `ready_frame` 78 = `MainLoop: running` is ~frame 78); `tools/soak/analyze.py dqvin.log --every 8 --window 2280 --offset 240` makes the tables below.
Run: `cp warp.on <fs>/ux0/data/dqvi/warp<slot>.on; INPUT_SCRIPT=input.txt CFG_EXTRA='input_script=1\nlayout=landscape' tools/run_vita3k.sh 540 ""` (muted, one emulator at a time; the run queues on the machine lock first). The DQ5 `ui_soak=300:0` (UiSelfTest: every MenuPortItemTable screen in a loop) was **not** run on DQ6: the UI is being ported on another branch.

Result (2026-10-30, branch `harness` before merging main `575fbad`, Vita3K, Mac under load; 12 300 frames = 454 s of real time, 5 iterations = 5 forced battles on `btl_pl_d`, `btl_mt_d`, `btl_dk01`, `btld01a`, `btl_po_d` + 5 town/dungeon FLD loads (`m01uout`, `m01dout`, `c01uout`, `d01uin1`, `m06dout`) + 5 world-map starts; no DABT, no STUB/ERR; only `UNPORTED Field::Init` x3 and `FldObject::SystemInit`):

Sampled curve (heap/peak/arena in MB, `tex` = live Texture2D objects, `res` = textures with a GL copy):

| frame | ms_avg | ms_max | heap | peak | arena | go | comp | mat | mesh | tex | res | texMB | live | fds | ports |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 300 | 39.6 | 244 | 8.4 | 8.5 | 9.2 | 177 | 592 | 192 | 92 | 74 | 51 | 1.3 | 1157 | 4 | 12 |
| 2700 | 36.8 | 51 | 8.5 | 8.6 | 10.6 | 177 | 590 | 194 | 100 | 89 | 57 | 4.5 | 1182 | 4 | 12 |
| 5100 | 36.3 | 105 | 9 | 9.2 | 10.7 | 292 | 935 | 462 | 109 | 168 | 88 | 4.7 | 1998 | 4 | 12 |
| 7500 | 36.4 | 42 | 8.8 | 9.2 | 10.9 | 138 | 473 | 107 | 92 | 178 | 22 | 4.5 | 1020 | 4 | 12 |
| 9900 | 37 | 67 | 8.5 | 9.2 | 10.4 | 157 | 549 | 95 | 126 | 234 | 17 | 5 | 1193 | 4 | 13 |
| 12300 | 37.1 | 42 | 9.2 | 9.2 | 10.9 | 144 | 494 | 100 | 104 | 235 | 19 | 5.3 | 1109 | 4 | 12 |

Per-iteration floor..ceiling (a leak would be a rising floor):

| iter | heap | arena | go | mat | mesh | tex | live | ms_avg |
|---|---|---|---|---|---|---|---|---|
| 0 | 8.3..8.5 | 9.2..9.7 | 141..200 | 83..198 | 74..139 | 74..90 | 905..1258 | 37.1..39.6 |
| 1 | 6.8..9 | 9..10.9 | 122..206 | 74..195 | 78..153 | 89..99 | 825..1324 | 36.3..37.6 |
| 2 | 8.4..9 | 10.2..10.9 | 117..292 | 74..464 | 80..151 | 98..171 | 815..2010 | 35.8..37.2 |
| 3 | 6.9..8.8 | 8.9..10.9 | 138..206 | 94..108 | 92..168 | 178..181 | 1020..1435 | 36..37 |
| 4 | 8.5..9.2 | 10.4..10.9 | 144..419 | 95..629 | 104..169 | 232..235 | 1109..2799 | 36.9..39 |

Verdict (short run, so only a first look): heap in use 6.8-9.2 MB with the peak stuck at 9.2 MB from frame ~5100 on, arena 9.2 -> 10.9 MB then flat, GameObject / component / material floors return to the same level after every warp (go 117-144, mat 74-100), open fds constant (4), open ports 12-13, frame time 36-39 ms (27 Hz, no trend). The only thing that rises is the number of live `Texture2D` / `Mesh` objects (tex 74 -> 235, mesh 92 -> ~104..169), which follows the number of *distinct* maps / battle stages visited (the lazy pack caches; GL copies `res` are evicted by the sweep: 15-89), not time: the same behaviour as DQ5's soak, but 5 iterations are too few to see it plateau. The `analyze.py` "slope" lines are dominated by the sampling of the high-water marks (go / mat spikes at map loads) and are not a leak verdict. Not measurable in Vita3K: vitaGL pool free sizes (the emulator stubs `sceClibMspaceMallocStats`: bogus 2039 MB); native-side allocations are inside the newlib numbers. Not run: portrait layout, `ui_soak`, a 30+ minute run, real hardware.

## Tester cheats and pad-only scripts (WP3)
**DQ6**: `gold`, `party_hp`, `party_mp` and the `WarpTest` commands are disabled until re-derived (docs/DQ6_TODO.md); `noencount` and `nodamage` were re-checked in Ghidra and stay. `tools/padonly_dq6_intro.txt` is the DQ6 intro pad script; the text below describes the DQ5 tools.
* `game/DevCheats.{hpp,cpp}`: cfg keys `nodamage`, `noencount`, `gold`, `party_hp`, `party_mp`, `warp` (+`warp_chapter`, `warp_delay`), `heropos`; documented in README "Debug options". `noencount` overwrites the first two words of
  `btl::Encount::brew` (ARM, `mov r0,#0; bx lr`) with kuKernelCpuUnrestrictedMemcpy; the callers (`execField`, `execDungeon`) only start a battle when it returns non-zero. `warp` reuses `WarpTest` (`WarpTest::CreateFromCfg`).
  DQ6 status (Vita3K, `tools/coverage/cheats_cfg.warp`): `gold=7777` is `DebugSetValue(3, 0, N)` and shows as 7777G in the field HUD (`cheats_menu.warp`: `gold 12345` -> 12345G); `party_hp=300 party_mp=99` = kinds 0x11/0x12 (`a` = value, `b` = member) and the hero's Attributes page shows Max HP 300 / Max MP 99; `noencount` patch is applied (`brew` first word logged) and `nodamage` re-armed; neither was exercised against a real random encounter in DQ6. `heropos` logs `CHARA0 pos`.
* Input scripts (`INPUT_SCRIPT`, `platform/vita_input.cpp`): besides buttons / touch / sticks there is `<F> sync <map substring> [tap <btn> <period>]` (wait for a map, tapping meanwhile; later events are relative to that moment).
  `<F> syncport <screen id> [tap <btn> <period>]` waits until a MenuPort with that screen id is open (title menu = 74); `<F> sync a|b|c` accepts any of several scene substrings. `<F> goto <x> <z> [tol] [timeout] [cross_every]` is a **closed loop**: it reads the hero's world position (the native's chara slot 0, same numbers as `heropos=1`), measures the pad-to-world mapping with an up/down/right/left probe on the first goto of each map (DQ6 town/event maps: Up = +z, Right = +x, about 1.7 units per 12 frames), steers the d-pad bits to the target, taps Cross every `cross_every` frames (dialogues) and holds the script until it is reached or the timeout passes. `scenelog=N` (cfg, dev tools) logs every N frames `SCENE f<frame> <map> flag=<Global.Flag> pad=<press>/<toggle> ports[<open MenuPorts>] c<slot>(x,y,z)...` for every chara slot the native positioned: map, party / NPC positions, whether a message or event window is up (`flag & 0x44`). Keep `%s` arguments before doubles in these log lines: Vita3K's `sceClibVsnprintf` crashes the emulator on a `%s` after several doubles.
  `tools/padonly_dq6_prologue.txt` is the pad-only New Game -> campfire -> cliff path -> Murdaw's castle script built on it. `source/game/FldObject.cpp` has an `XZ raster` under `DQVI_HOST_DUMP` (`tools/hosttest/dump.sh <pack> <map>`): floor-facing triangles of every map object as ASCII, `0..8` = submeshes of object 0, `#` = other objects, `.` = no geometry.
  `tools/coverage/newgame_dq6.txt` (boot -> New Game -> name -> prologue, pad only; used by `party_real.warp`), `tools/coverage/battle_pad.txt` (Cross taps through a battle) and `tools/coverage/cheats_input.txt` (Triangle = command menu, Down, Cross) need no touch at all. (`tools/padonly_to_cabin.txt` is the DQ5 version of this script and its cabin map `snb1a` does not exist in DQ6; `cave_walk.txt` / `newgame_cabin.txt` were removed from `tools/coverage/`.)
* `PadFocus` (`game/PadFocus.cpp`): physical-button navigation of every MenuPortItem screen (see its header); `InputName` has its own pad path.
* `tools/link_pad.ld`: pads the text segment so `vita-elf-create` always has room before the 64 KB aligned data segment.

## Branches and decisions

- `main`: the native (Unity-free) port.
- Landscape: design A (world full width, menus in the right panel, dialogues bottom-centre) is the default.
  The sliding-panel variant (design C in docs/arch-dq5/07_LANDSCAPE.md) is dropped.

## Open problems / next steps

* DQ6 items: [docs/DQ6_TODO.md](docs/DQ6_TODO.md). Re-derive the debug harness (WarpTest, BattleTest, gold/party cheats), then run the coverage scenarios and record results in the README Coverage table.
* The CG blobs in `extras/cg` (5, including `dqvi_hue_gray`/`dqvi_hue_ice`) were generated with `cg_precompile=1` (see `docs/DQ6_TODO.md`); they have not been tried on a real console. Adding a CG program means adding its blob to `extras/cg`, to `vita_create_vpk` in `CMakeLists.txt`, and rebuilding `web/` (its embedded blobs are generated from `extras/cg`).
* `vglInitExtended` returns GL_TRUE only when the resolution had to be reduced (it is *not* a success flag) - do not check it.
* Audio threads: the vitasdk OpenSLES callback stack (0x10000) vs Vorbis decoding in `CoreAudioOutCallback` has only been run in Vita3K.
* Memory budget: newlib heap `DQVI_HEAP_MB` = 96 MiB (`source/config.h`), vitaGL takes the rest; measured only in Vita3K (about 8 MB heap at the title). Texture eviction exists (`res` in the soak tables) but is untested at DQ6 map sizes.
* Real hardware untested: everything above is Vita3K only (it stubs `sceClibMspaceMallocStats` and its timing is not the console's), so hardware performance and memory are unknown.

## DQ6 game-systems delta (FldObject / Chara / Field / Capture / Endroll / shaders)

* **FldObject**: the `.fld` prefab materials already carry `Custom/fld_*` in the DQ6 pack, so `init_model` is no longer run at load (the C# dropped it); `FldObject::SystemInit` caches the four shaders. Vertex-animation shapes are copied once per model into `FLD_MESH_VTX` / `FLD_VTX_DATA` (own deep copies of the prefab mesh and materials, destroyed in `Term`, because the prefab clone is destroyed at the end of `init_fld`); `meshFilter.mesh` of an animated object is an instance whose streams are rewritten by `seq_build_mesh`. Every motion has an `updater` and, for pmv/seq/sra, an `UpdateChecker` that skips a call whose two keys and time are unchanged. `MoveToEventCameraFirstKey` / `FixSlotPosition` are native op 0 / 4 of the map command. In landscape the title flyover map `e02din1` gets a sea-blue background (its ocean tile ends inside a 960 px view).
* **Chara**: positions are stored in `m_position` and applied by the billboard function; `ChangeBillboardCalc` switches to `normalBillboard2`; `SetupHue(type, v)` swaps the material to `Custom/CharaHueGray|Ice` and sets `_Hue = v`, `_UnHue = 1 - v`. `CHARATEST="<first> <count>"` shows two of them (gray, ice).
* **Field** (world map): `Init(type)` (`type & 0xF` = `Field/field<N>`, bits 8..15 / 16..23 = render priority of mesh 0 / 1, bit 4 = second mesh), `SetIndexList(pos, opt)` (`opt & 1` picks the mesh) fills the UVs with the native `FieldSet(uv, opt)`; symbols come from the `Field/symbol` atlas (21 slots, 53 pictures); camera at y 850, far 950. The landscape patch (`native/field_patch.cpp`) still makes the grid 59 x 40.
* **Capture**: effects 3..11 (Pegasus 9, IDO 10, screen mask 11 are new). `FXTEST="pegasus|pegasusout|ido|idoout|mask 5"` shows them without the game.
* **Shaders** added to `engine/shaders.cpp`: `CaptureBlur2`, `Pegasus`, `Ido` (clip-space, UVs derived from the position: `ShaderDesc::uvgen`, computed on the CPU in `backend::Draw`), `ScreenMask`, `CharaHueGray`, `CharaHueIce` (CG fragment programs `source/shaders/dqvi_hue_*.f.cg`, blobs in `extras/cg`, shipped in the VPK). To (re)build a blob: add the `.f.cg`, register it in `backend_vitagl.cpp` (`kCgName/kCgFrag/CgIndexOf`) and in CMake (`CG` list + VPK `FILE` list), run once with `cg_precompile=1` in the cfg (needs libshacccg, i.e. Vita3K) and copy `ux0:data/dqvi/cg/*.bin` to `extras/cg`. `web/dist/app.js` embeds `extras/cg` at build time: run `npm run build` in `web/` to pick the two new blobs up.
* **Soak (DQ6, final main, 2026-10-31)**: `tools/coverage/soak2.warp` (`make_soak.py 2 78`: town `m01uout`, forced battle `btl_pl_d` fought by Cross taps, world map; twice): 5400 frames in 201 s, 37 ms/frame average (worst frame 313 ms at a scene change), heap 9 MB peak, arena 11.7 MB max, no DABT, no ERR; the memory curves are flat after the first iteration.
* **Pad-only play-through**: `tools/padonly_dq6_intro.txt` (boot -> New Game -> default-ish name -> intro, then a walking cycle). Menu timing depends on machine load, so the early presses are repeated, not timed.

## Script VM, map data and native tracing (DQ6, decoded 2026-10-31)

Everything story-related (NPCs, doors, cutscenes, battles, map changes) is data in the OBB, run by the native core; the host only draws and feeds the pad word.

* **Container** (`ar::Pack`): `name[16] u32 count u32 hdr u32 tablesize u32 pad`, then `count` x `(offset, size)`; item `i` = `base + hdr + offset`. `assets/script/<map>.bin` = `script` (10 `scriptgroup`s; `args::ScriptEngine::setup(buf, n)` runs group `n`, n = the story chapter word + 1: group 2 for the prologue) -> `scriptgroup` (`[0]` the map's main object, `[1..]` NPC / trigger objects; `script::cmdSetup(n)` enables object `n + 1`, only enabled ones are placed and run) -> `scriptobject` (`[0]` 0x30-byte placement `[1]=chara id (dq6ds_chara_data, 999 = invisible trigger) [2]=kind [3..5]=x y z Fix32 (script z = -scene z)`, `[1..3]` = `initialize` / `execute` / `terminate` `args::ScriptParam`) -> `ScriptParam` = depth byte per command, u32 offset per command, command blob. A command is `{u16 opcode, u8 flags, u8, i32 args...}` (`script::CommandFunction`, 467 opcodes; flags bit0 = run once, bit1 = clear when the sequence ends). `args::ScriptTree::recursiveTree` walks the tree every frame: a command that returns true runs its children, an unfinished one stops the walk. Flags (`cmdGetFlag` / `cmdSetFlag`): kind 0 = `status::g_GlobalFlag` (story), 1 = `g_AreaFlag` (per area, saved), 2 = `g_LocalFlag` (cleared on map load); `GetFlag(k, id, 0)` is true when the flag is NOT set.
* **Tools**: `python3 tools/re/script_dump.py [--floors <OBB>/assets/leveldata/dq6ds_floor_list.dat] [--group N] <script.bin>...` prints the trees with decoded flags, positions (world coordinates), door types, messages, floor changes. `tools/re/script_optable.py` regenerates `tools/re/script_ops.json` from a Ghidra decompile of `script::CommandFunction`. `assets/map/map_link.bin` (`DATA` + `INDX` chunks, `CMapLink::search`: per map id a sorted list of `(exit surface id, ?, destination map id)`; map ids = `dq6ds_floor_list.dat` ids, 9999 = world map) and the `.stg` collision polygons (`LOCN` chunk: 0x60 bytes per polygon, 4 vertices + normal + `surface` word at +0x44; surface `0x1xxxx` = exit to the map in `map_link`, `0x7xxxx` = exit to the world map, `0x5xxxx` = trigger zone) give the exits; `tools/re/stg_exits.py` lists them.
* **Doors** (`twn::TownPlayerActionUtil::execSetDoorInfo`, `setupDoorObject`): `script::cmnSetEventDoor(uid, type)` maps the script type to a `DOOR_OPEN_TYPE` through a byte table (types 1, 4..8 -> 4 = *locked*, shows a system message such as "The door is firmly locked."; 2 -> 2; 3 -> 5); a door without an event type opens by walking into it when `getDoorKeyType(common id)` is covered by the keys carried. So a script can lock every door of a room and still leave an exit that is a plain opening.
* **Talk / check**: `TownPlayerEtc::resetOnFrame` copies `toggle & 0x200` (Cross) into the "decide" word; `TownCommandButtonTalk::isExec` -> `checkTalkToCharacter` -> `TownCharacterManager::checkTalkingNearCharacter` accepts the nearest character in front of the hero (facing / direction dot product above a threshold, within walk radius + 0.1) that has its speak flag (set by `characterColl` while the hero collides near it); then `script::cmdIsSpeaked` becomes true for that object. **Circle (0x400) is `TownCommandPartyTalk` (chat with the party), not NPC talk.** Map objects (chests, pots, statues) use `cmdSearchMapObj2` with the same Cross press.
* **Native tracing** (`-DDQVI_DEV_TOOLS`, cfg keys): `scripttrace=1` logs every script command the first time it is seen and whenever its result changes (`STRACE f<frame> ctrl<object> op=<hex opcode> fl=<flags> r=<result> a=<args>`); `fntrace=<alias,...|all>` logs the result of selected native functions (`talk`, `talknear`, `btntalk`, `searchobj`, `doorid`, `doorinfo`, `sysmsg`, `keytype`, `evdoor`, `doortype`, `havekey`, `maplink`, `linkcheck`, `travel`, `exitidx`, `settalked`, `talkmsg`; table `kFnAlias` in `source/game/DevCheats.cpp`; a two-instruction patch that restores the original words around the call). Scenarios: `tools/coverage/castle.warp`, `town_npc.warp` (both start from the campfire save via Continue and warp).

* **Warp harness additions (2026-10-31)**: `setpos <x> <y> <z>` (`script::cmdSetPlayerPosition`, script coordinates, scene z = -z) and `fadein <frames>` (`Global::fadeIn`) place the hero inside an interior a `town` warp left him outside of; `flag <id> <0|1>` (global flag), `gold`, `chapter <n>` (`C-n`: chapter word n, script group n) select the story state; `symbol <n>` + `field` enter the world map at symbol n (symbol 15 = the village `m01`).
* **PadFocus / input**: focus movement uses the buttons' screen positions (the world XZ mirrored Down on the landscape cameras); `Poll` ORs all controller samples since the previous poll so a short press between two frames still produces a rising edge. `tools/re/stg_path.py` plans a walking route from the stage collision walls (it ignores heights, so terraces / stairs defeat it).
