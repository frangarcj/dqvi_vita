# Dragon Quest VI (PS Vita)

<p align="center"><img src="extras/livearea/pic0.png" width="480"></p>

A native PS Vita port of the Android version of *Dragon Quest VI: Realms of Reverie* (Square Enix, v1.0.4). The Android game logic (`libdq6core.so`) and audio engine
(`libsdlib_android.so`) are loaded in memory and run unchanged; everything that Unity did (scenes, sprites, UI, effects) is a C++ re-implementation on top of vitaGL.
**No Unity runtime is involved and no game data is included**: you convert your own copy of the game once, on a PC.

* Languages: the OBB ships five message sets (`msg/en`, `ja`, `ko`, `sl`, `tl`), selectable with `lang=` in `config.txt`: English (default), Japanese, Korean, Simplified Chinese (`sl`) and Traditional Chinese (`tl`).
* Landscape display (the original is portrait-only; `layout=portrait` restores it). Physical controls plus touch, as on Android. Saves are the original format (`data<N>.dat`).
* Cloud Save / Google Drive and the online features (campaign codes, the Dragon Quest Portal link) are not available: the port runs offline and the game is expected to show its normal "connection failed" message.

Status: **work in progress, not a finished port.** What has been checked, only in the Vita3K emulator on macOS (2026-10-30): the so-loader runs `libdq6core.so` and `libsdlib_android.so` with the converted DQ6 pack (44 229 objects),
the English title screen with the start menu renders in landscape (observed in the development screenshots and logs), and every MenuPort screen id (1-113) builds and renders without errors in the development UI tour (see [DEVELOPERS.md](DEVELOPERS.md)).
The DQ6 game systems (field maps, characters, world map, screen effects, ending roll, Slime Curling) were ported line by line from the DQ6 C#, but no complete play-through, battle or save/load cycle has been verified for DQ6; the Coverage table below shows what the test harness has reached. Of the five languages only English has been seen on screen with DQ6 data. **A real PS Vita has not been tested at all** (performance, memory, controls and touch on hardware are unknown). Open items: [docs/DQ6_TODO.md](docs/DQ6_TODO.md).

## Setup (end users)

### 1. Vita requirements
* A hacked PS Vita with [taiHEN](https://github.com/yifanlu/taiHEN). Install **kubridge**: copy `kubridge.skprx` ([releases](https://github.com/bythos14/kubridge/releases/)) to `ux0:tai/` and add it under `*KERNEL` in `ux0:tai/config.txt`:
  ```
  *KERNEL
  ux0:tai/kubridge.skprx
  ```
  (reboot afterwards).
* `libshacccg.suprx` is **not needed** for most of the game as long as `ux0:data/dqvi/cg/*.bin` exists (prepared by step 3; the VPK also carries the same blobs): the programmable shaders GRAY, SEPIA (screen) and SEPIA (field) are shipped precompiled.
  DQ6 has two more programmable shaders for character colour changes (`dqvi_hue_gray`, `dqvi_hue_ice`) that have **no precompiled blob yet**: without `libshacccg.suprx` those two effects fall back to a fixed-function approximation. If you delete `cg/` the game falls back to compiling all five
  and then needs `libshacccg.suprx` ([guide](https://samilops2.gitbook.io/vita-troubleshooting-guide/shader-compiler/extract-libshacccg.suprx)).

### 2. Get the game files (legally, from your own Google Play purchase)
You need exactly these two files (the script checks their md5):

| file | version | md5 |
|---|---|---|
| `DRAGON QUEST VI` APK | v1.0.4 (`com.square_enix.android_googleplay.dq6`) | `fad02fbb1bd3342a2cc43c33cb0e168b` |
| `main.112.com.square_enix.android_googleplay.dq6.obb` | main.112 | `58c3765a843d63a46163cbe21926cf4f` |

These md5s are those of the files the port was developed with (the OBB is 223 206 823 bytes). A different build of the APK or OBB is refused: the web page has no override, `make_data.py` continues only with `--skip-md5`, and the result is then not guaranteed to work. The converted pack is additionally compared with the sha256 of the reference conversion.

The OBB is in `/sdcard/Android/obb/com.square_enix.android_googleplay.dq6/` on your phone; the APK can be extracted with any APK extractor app or `adb pull $(adb shell pm path com.square_enix.android_googleplay.dq6 | cut -d: -f2) dq6.apk`.

### 3. Prepare the data on a PC (Windows, macOS or Linux)

**Recommended: the web page** (source in `web/`, no install). Once this repository is published, the [Pages workflow](.github/workflows/pages.yml) serves it at <https://frangarcj.github.io/dqvi_vita/>; **that URL becomes valid only after the repo is published** under that name and Pages is enabled. Until then, serve it yourself: `python3 -m http.server -d web 8000` and open <http://localhost:8000/>, or just open `web/index.html` from disk (`web/dist/app.js` is committed, no build is needed). Open it in a modern browser (Chrome/Edge write straight into a folder; Firefox/Safari download one ZIP), select the APK and the OBB, pick language and screen layout, press Convert. Everything runs locally in the browser tab: your files are never uploaded and the site ships no game data. Its output is streamed to keep memory low and checked against the reference conversion (the page says so when it is byte-identical). The same code run headless in Node converted the development copy in about 6 s on the development Mac (browser timings have not been measured for DQ6). Details in [web/README.md](web/README.md).

**Alternative: the Python script** (same output, bit for bit; verified by comparing the sha256 of all five pack files). Needs Python 3.10+ (3.12 recommended), about 2 GB of free RAM and 1.5 GB of free disk, and internet access on first run (it creates `tools/.venv` and installs the pinned packages of `tools/requirements.txt`). On the development Mac it took about 35 s with 4 jobs.

```sh
python3 tools/make_data.py DQ6.apk main.112.com.square_enix.android_googleplay.dq6.obb dqvi_data        # add --lang ja|ko|zh-tw|zh-cn if you want another language
```

Either way you get (the asset conversion is the long part):

```
lib/        libdq6core.so, libsdlib_android.so   (taken unchanged from the APK)
assets/     filelist.bin, ct.inf
main.obb    your OBB, unchanged
pack/       index.bin + 4 .pak files             (converted Unity assets, ~227 MB)
cg/         3 precompiled shader blobs
config.txt  user settings
```

Copy **the contents** of `dqvi_data/` (or of the folder you chose in the web page; or the `dqvi` folder of `dqvi.zip`) to `ux0:data/dqvi/` on the Vita (FTP via VitaShell, or USB). Total size ~430 MB.

### 4. Install the app
Install `dqvin.vpk` (from the [Releases](../../releases) page, or build it yourself, see below) with VitaShell. The bubble is "Dragon Quest VI" (title id `DQVIN0001`). The first launch takes a little longer.

### config.txt
`ux0:data/dqvi/config.txt`, one `key=value` per line (`#` = comment). All keys below are read by the current code:

| key | values | meaning |
|---|---|---|
| `lang` | `en` (default), `ja`, `ko`, `zh-tw`, `zh-cn` | game language (menus, native text, fonts). `zh-tw` uses the `tl` message set and font, `zh-cn` the `sl` ones. Changing it does not touch your saves. |
| `confirm` | `circle` | swap Cross/Circle (Japanese layout) |
| `layout` | `landscape` (default), `split`, `portrait` | screen layout: full 960x544 world with the UI panel on the right / world beside the panel / the original portrait pillar-box. `ui_side=left` puts the panel on the left. |
| `battle_layout` | `large` (default), `panorama`, `panel`, `band` | landscape battles: whole-surface 3D view with the zoom auto-fitted to the monsters / fixed `battle_zoom` / no zoom / the original 4:3 band |
| `battle_zoom` | `100`..`175` (default 150) | zoom of `battle_layout=panorama` |
| `battle_speed` | `1` (default)..`4` | run the battle logic and animations N times faster (battles only) |
| `dialogue` | `bottom` (default), `panel` | landscape: message window + Yes/No at the bottom-centre of the screen (flush with the bottom edge), or in the right panel like portrait |
| `dialogue_scale` | `100`..`160` (default 100) | scale of the bottom-centre dialogue window (percent) |
| `boot_centre` | `1` (default), `0` | landscape: title / start menus / save slots / name entry centred on the screen instead of in the right panel |
| `world_shift` | `0` (default), `1` | `1` = the world slides left by half a panel while a panel menu is open (off by default: nothing moves for dialogues and menus) |
| `battle_shift` | `1` (default), `0` | landscape battles: fixed slide of the 3D view to the left of the panel for the whole battle |
| `battle_face_scale` | `100`..`300` (default 250) | landscape battles: scale of the party face icons only (each centred over its box, bottom edge on the box top) |
| `battle_status_y` | `0`..`120` (default 45) | landscape battles: the whole party status row (faces, boxes, action labels) is moved down by this many pixels |
| `field_patch` | `1` (default), `0` | landscape: patch libdq6core so the world map draws a 59-column tile block (needed for the full 960 px width; re-derived for DQ6, see `source/native/field_patch.cpp`); `0` = limit the camera instead |

The debug keys (`nodamage`, `warp`, ...) are listed under "Debug options" below. They are only for testers; which of them work for DQ6 is tracked in [docs/DQ6_TODO.md](docs/DQ6_TODO.md).

## Controls
The mapping is inherited from the DQ5 port (`source/platform/vita_input.cpp`, unchanged) and has not been re-verified in DQ6 gameplay.

| Button | Field | Menus |
|---|---|---|
| D-pad / left stick | move | move the cursor |
| Cross | confirm / talk-check (A) | confirm |
| Circle | cancel / talk (B) | cancel / back |
| Triangle | command menu | |
| Square | area map | |
| L / R (or right stick) | rotate the camera; L+R or R3 = reset north | |
| Start | quit dialog | |
| touch screen | everything that was touch-only on Android (name entry, shops, battle commands ...) | |

DQ6 specifics: the Slime Curling mini game has a pad mode (d-pad/stick move the stylus, L slow, R fast, Cross = stylus down). The Android "Extra Button" (pad bit 8192) has no key yet, and the Portal-site command of the main menu does nothing on the Vita.

## Saves
Written by the game itself to `ux0:data/dqvi/saves1/` (`data<N>.dat`), in the original Android save format. Back that folder up before updating. Writing and re-reading a save has not been verified for DQ6.
Logs: `ux0:data/dqvi/dqvin1.log` (errors only in the release build).

## Troubleshooting
| symptom | cause / fix |
|---|---|
| crash at launch / "kubridge" in the log | kubridge is not loaded: check `ux0:tai/config.txt` (`*KERNEL` section) and reboot |
| black screen, log says `cannot open the asset pack` | `ux0:data/dqvi/pack/` missing or incomplete: redo step 3 and copy **all** files |
| log: `DevInit ... -> 0` or `cannot open main.obb` | `main.obb` missing/renamed, or it is not the main.112 OBB |
| the web page / `make_data.py` says "md5 mismatch" | wrong game version; this port supports Google Play v1.0.4 / main.112 as in the table above (`--skip-md5` at your own risk) |
| `make_data.py` fails in `pip install` | use Python 3.12 (`py -3.12`/`python3.12`); behind a proxy set `HTTPS_PROXY`; or install `tools/requirements.txt` yourself and pass `--no-venv` |
| error about shaders / `libshacccg` | `ux0:data/dqvi/cg/` missing (re-run step 3) or install libshacccg.suprx (see above) |
| wrong language | edit `lang=` in `config.txt` |
| Chinese: a message is missing or the opening logo is absent | the OBB's `msg/sl` and `msg/tl` lack one file that `en`/`ja`/`ko` have (`b0200000.mpt`), and `opening/` has logos for `en`, `ja`, `ko`, `tl` only; the effect of this was not tested |
| out of memory on load | close other apps; the app uses the extended memory mode (SFO ATTRIBUTE2); memory on hardware has not been measured |

### Warp harness and Coverage

`ux0:data/dqvi/warp<slot>.on` (`game/WarpTest.cpp`, syntax in `WarpTest.hpp`) is a script run on the game thread after the native boot: `chapter N` / `flag` / `gold` / `item` / `party` / `raw K A B` go through libdq6core's `DebugSetMapName` / `DebugSetValue` cases (decoded from the decompile: kind 2 items, 3 gold, 4 bank, 5 casino coins, 7 medals, 12 party, 100 game flag, 99 wedding-bride choice, 8 battle setup, 0x20/0x22 monsters...), and `town NAME` / `townid` / `field` / `casino` / `slimerace` / `slimetouch` / `surechigai` / `book` / `opening` / `staffroll` / `fin` call `Global::start*` on `g_Global` (the object itself is `this`; `dumpmaps` logs the 621 map ids/short names). `fieldpos TX TY` (x then y tile, fixed in the second revision) / `fieldscale S` move/zoom the world-map player (`FieldPlayerManager::setPosition`, 16.16 tiles; the world is 256 x 256 tiles, 16 px each).
`tools/coverage_run.sh [name...]` runs `tools/coverage/<name>.warp` (headers `#shots`, `#dur`) one muted emulator at a time and keeps screenshots + issue extracts (STUB/UNPORTED/WRN/ERR after the warp, DABT) in `build/coverage/<name>/`. Big maps (`caout1`) run at ~10 fps on this Mac: give them a longer `#dur` and early `#shots`.

| place | warp script | result | issues (owner) |
|---|---|---|---|
| town exterior (adult era, `maout1`, `mbout`) | `town_out`, `town_mb` | OK: FLD map + hero billboard + camera, no log issues | NPCs not visible in the shots (their chara loads depend on event scripts) - expected |
| houses / inn / church interiors (`mawf1`, `mayf1`, `mak`, `ma2f1`) | `shop inn church castle` | OK | map-name guesses: `mawf1` and `ma2f1` are houses; no real shop UI reached (needs walking/talking) |
| castle throne room (`cdf3b` via `firsttown`) | `firsttown` (manual) | OK | - |
| dungeon (`dkb1`) | `dungeon` | OK (cave FLD, lighting, hero) | encounters not triggered (no walking) |
| child-era town (`caout1`, chapter 1) | `child_town` | OK but slow (~10 fps, 94 objects, big textures) | perf: WP2 (draw call count / CPU vertex tint), WP1 (texture residency) |
| world map outdoor (coasts, rivers, islands, bridge, shrine; landscape 59 columns and portrait 25) | `field`, `fieldland`, `fieldedge`, `fieldflight` (`fieldpos 124 117 / 52 76 / 210 110 / 104 185 / 8 125`) | OK: same coastline/river/bridge in both layouts, tiles continuous (orientation and stride correct), no void at the sides at zoom 1.0 and in the dragon flight (native zoom 1.25, chapter 5); host-only zoom >= 1.25 right after a position jump shows the unrendered edge (left void ~66 px at 1.25, 1.6 and 1.9 show all grid edges) - only reachable with the harness `fieldscale` | ship/carriage not reached (no vehicle state via warp) |
| battle | see Battle section | OK (menus, monsters, effects, damage numbers, victory -> title) | - |
| casino poker / slime race / slime touch | `casino` `slimerace` `slimetouch` `slime_ret` | OK: UIs render (token window, bet grid, whack-a-slime board) | the earlier native DABT after slime touch was a warp artefact: `startSlimeTouch` runs `setMapNameId(0)`, so with no return map the next `GameUpdate` dereferences null. `slime_ret.warp` (warp to `maout1`, wait, then `slimetouch`) plays the game, shows the score message and returns to the town without a fault; from a real new-game state it also runs without fault |
| sugoroku (T'n'T board, `swlv3a`) | `sugoroku` | OK: board tiles, icons, hero | dice/turn UI not driven |
| slime-race track (`ev01`) | `event_ev01` | OK | - |
| monster book | `book` | OK: page 1, `???` entries (no monsters seen) | - |
| wedding choice (`raw 99 1/2/3`) | `wedding` `wedding2` `wedding3` | OK: throne room with the three brides (`ev15`) | - |
| opening / ending (`opening`, `staffroll`, `fin`) | same names | OK: title backdrop, credits with petals, "The End" | `staffroll` returns to `caout1` after ~500 frames (credits list shorter than the real roll? WP6 to check against Endroll.cs timing) |
| surechigai | `surechigai` | title backdrop + DQ logo, no UI | needs a real session (WP6/WP3) |
| monster recruit (`raw 30 0 IDX` + `monster 0`) | `recruit_valid`, `recruit_real` | the earlier DABT was a bad debug argument: `addFriendMonster(i)` uses ctrl `i*3-0x20`, so friend indices < 11 (0 and 1 were tried) are out of range; indices 11..88 (20, 25) are accepted. From a real new-game state (castle) the recruit calls run without fault; from the title state the call itself works but `GameUpdate` faults a few frames later (no loaded game: same family as BattleTest `party` lines). Recruit in a real won battle not exercised | not a native bug |
| first cave (`dab1`, `daf1`) real walk, random encounters | cfg `warp=dab1 nodamage=1 gold=500 party_hp=300 heropos=1` + `tools/coverage/cave_walk.txt` (pad only) | OK: stairs dab1 -> daf1 and back, 2 real random encounters (`btlda1`, 3 slimes), the battle command UI is driven with the pad (PadFocus: Items window, focus marker), flee/result messages, no STUB / UNPORTED / ERR / DABT, steady 28 Hz (busy 3.4 ms/frame) | chests visible but not opened (blind walking, no path); hero name shows as `WWWWWWWW` after a warp (warp artefact: no name entered) |
| New Game intro, ship cabin / deck, castle (real play, pad only) | `tools/padonly_to_cabin.txt` | OK to the ship deck (`snb1a` -> `snf1a` -> `snout` -> `snf1b`), cutscenes advance with Cross taps | the game writes saves only at New Game / church; milestone files in `re/saves/` |
| bank, boat, carriage, monster sanctuary, chapter title cards | - | not reachable by warp: need event flags / `StoryStatus::setVehicleEnable` instance (not exported) / walking | open: add `FieldPlayerManager`/`StoryStatus` singletons by decompiling their `getSingleton` accessors |

### Debug options (testers)
Keys in `ux0:data/dqvi/config.txt` (all slots) or `dqvin<slot>.cfg`, inert unless present (`game/DevCheats.hpp`):
| key | effect |
|---|---|
| `nodamage=1` | the party takes no damage (`status::PartyStatusUtility::setNoDamageEnable`, re-armed every 30 frames) |
| `noencount=1` | no random encounters (`btl::Encount::brew` patched to return 0; execField / execDungeon start a battle only when it returns non-zero) |
| `gold=N` | set the gold once, ~2.5 s after the first real map loaded (the title backdrop does not count) |
| `party_hp=N` / `party_mp=N` | max HP / MP of the 8 party slots at the same moment (there is no level setter in the native debug interface) |
| `warp=<map>` | after boot, start in map `<map>` (`warp_chapter=N`, default 1; `warp_delay=F`, default 150 frames); map short names: `dumpmaps` in a `warp<slot>.on` script, e.g. `caout1` (town), `dab1` (cave), `snb1a` (ship cabin) |
| `heropos=1` | log `CHARA0 pos` (hero position as sent by the native) whenever it changes |

## Open problems / next steps
See [docs/DQ6_TODO.md](docs/DQ6_TODO.md): at the time of writing the DQ5-only developer tools (`WarpTest`, `BattleTest`, `gold`/`party_hp`/`party_mp`) are disabled until their debug values are re-derived for DQ6; the Portal command and the "Extra Button" are unmapped; the screen-mask effect is not adapted to landscape; the two hue shaders have no precompiled blob. Real-hardware testing has not started.

## Build (developers)
You need a standard (hardfp) [vitasdk](https://github.com/vitasdk) and these packages (`vdpm`):
```sh
vdpm opensles libsndfile lame mpg123 opus libvorbis libogg flac libmathneon vitaShaRK kubridge taihen SceShaccCgExt zlib
git clone --recurse-submodules <this repository>      # vitaGL (lib/vitaGL) is built from the submodule, the SDK one lacks GL_COMBINE
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target dqvin.vpk-vpk -j8         # -> build/dqvin.vpk
```
or use the container: see [.github/workflows/compilation.yml](.github/workflows/compilation.yml) (`vitasdk/vitasdk`, Release build, uploads the VPK). The Release build with `-j4` compiled and linked `dqvin.vpk` (2.1 MB; SFO TITLE "Dragon Quest VI", TITLE_ID `DQVIN0001`, VERSION `01.00`) in about 1 min 47 s on the development Mac.

| CMake option | default | meaning |
|---|---|---|
| `CMAKE_BUILD_TYPE` | - | `Release` = optimised, errors-only log, no developer tools. `Debug` = full log + developer tools |
| `DQVI_DEV_TOOLS` | ON for Debug, OFF for Release | test scenes (`*test<slot>.on`), engine self tests, scripted UI (`ui_*` keys) |
| `DQVIN_SLOT` | 1 | install slot 1-9 (title id `DQVIN000<slot>`, `saves<slot>`, `dqvin<slot>.log`): lets several builds coexist (development) |
| `DQVI_FAST_BOOT` | ON for Debug, OFF for Release | shortened boot logos (development) |
| `VITA_VERSION` (edit CMakeLists) | `01.00` | version shown in the LiveArea / SFO |

LiveArea images (`extras/livearea/*.png`) are generated from the game's own launcher icon by `extras/livearea/src/make_art.py <apk>`; they remain Square Enix artwork, replace them if you redistribute a VPK. Developer documentation (layout, conventions, DQ6 delta): [DEVELOPERS.md](DEVELOPERS.md); how this repo derives from the DQ5 port: [docs/PORTING_FROM_DQ5.md](docs/PORTING_FROM_DQ5.md).

## On-Vita data preparation instead of a PC step? (evaluated, not implemented)
The converter (`tools/convert`) is Python + UnityPy + texture decoders (and a TypeScript port in `web/`). A first-boot converter on the Vita would remove the PC step, but:

| | PC (current) | converter inside the VPK |
|---|---|---|
| effort for the user | the web page (no install) or one `make_data.py` command | none |
| implementation | done (~1k lines Python, reuses UnityPy; TypeScript port for the browser) | needs a C++ port of: Unity 4.7 serialized-file + TypeTree reader, LZ4/deflate handling, ETC/PVRTC/DXT/ASTC texture decoders -> RGB565/RGBA4444, mesh/material/animation/shader conversion, prefab flattening (~5-8k lines, no UnityPy equivalent exists in C) |
| speed | 35 s (Python, 4 jobs) / 6 s (Node) on the development Mac | 4-core 444 MHz ARM + memory-card IO: an estimate of 1-3 hours for 27 606 files / about 455 MB of serialized data, not measured (and it would have to be redone for every converter bug fix) |
| memory | ~2 GB RAM (Python); streamed in the web page | 512 MB total: needs a streaming converter, no global object graph |
| risk | low, testable in CI, reproducible | high; every format bug is a crash on device |

Since the web page exists, the PC step is a drag-and-drop; a lazy "convert on first use" scheme inside the game would still need the full C++ converter. Recommendation: stay with the web page / `make_data.py`.

## Credits
TheFloW (so_util), gl33ntwine (soloader-boilerplate, FalsoJNI), Rinnegatamante (vitaGL, vitaShaRK), frangarcj (opensles), bythos14 (kubridge), the vitasdk team; UnityPy (K0lb3) for the converter.
Dragon Quest is a trademark of Square Enix. This project contains no Square Enix game data.
