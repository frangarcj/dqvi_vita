# Dragon Quest VI (PS Vita)

<p align="center"><img src="extras/livearea/pic0.png" width="480"></p>

A native PS Vita port of the Android version of *Dragon Quest VI: Realms of Revelation* (Square Enix, v1.0.3). The Android game logic (`libdq6core.so`) and audio engine
(`libsdlib_android.so`) are loaded in memory and run unchanged; everything that Unity did (scenes, sprites, UI, effects) is a C++ re-implementation on top of vitaGL.
**No Unity runtime is involved and no game data is included**: you convert your own copy of the game once, on a PC.

* All five shipped languages: English (default), Japanese, Korean, Traditional and Simplified Chinese.
* Landscape display (the original is portrait-only; `layout=portrait` restores it). Physical controls plus touch, as on Android. Saves are the original format (`data1..5.dat`).
* Cloud Save / Google Drive and the online present-code features are not available (the game shows its normal "connection failed" message).

Status: playable up to the title screen, new game, intro and the menu system; field/battle/world-map rendering is still being completed (see [DEVELOPERS.md](DEVELOPERS.md)).

## Setup (end users)

### 1. Vita requirements
* A hacked PS Vita with [taiHEN](https://github.com/yifanlu/taiHEN). Install **kubridge**: copy `kubridge.skprx` ([releases](https://github.com/bythos14/kubridge/releases/)) to `ux0:tai/` and add it under `*KERNEL` in `ux0:tai/config.txt`:
  ```
  *KERNEL
  ux0:tai/kubridge.skprx
  ```
  (reboot afterwards).
* `libshacccg.suprx` is **not needed** as long as `ux0:data/dqvi/cg/*.bin` exists (prepared by step 3): the only programmable shaders are shipped precompiled. If you delete `cg/` the game falls back to compiling them
  and then needs `libshacccg.suprx` ([guide](https://samilops2.gitbook.io/vita-troubleshooting-guide/shader-compiler/extract-libshacccg.suprx)).

### 2. Get the game files (legally, from your own Google Play purchase)
You need exactly these two files (the script checks their md5):

| file | version | md5 |
|---|---|---|
| `DRAGON QUEST VI` APK | v1.0.3 (`com.square_enix.android_googleplay.dq6`) | `c2d52842b467815c2f1f36ece53e151f` |
| `main.105.com.square_enix.android_googleplay.dq6.obb` | main.105 | `dd15c635f179d7cbf1deca1263313c16` |

The OBB is in `/sdcard/Android/obb/com.square_enix.android_googleplay.dq6/` on your phone; the APK can be extracted with any APK extractor app or `adb pull $(adb shell pm path com.square_enix.android_googleplay.dq6 | cut -d: -f2) dq6.apk`.

### 3. Prepare the data on a PC (Windows, macOS or Linux)

**Recommended: the web page** — <https://frangarcj.github.io/dqvi_vita/> (source in `web/`, no install). Open it in a modern browser (Chrome/Edge write straight into a folder; Firefox/Safari download one ZIP), select the APK and the OBB, pick language and screen layout, press Convert. Everything runs locally in the browser tab: your files are never uploaded and the site ships no game data. Its output is streamed, so it needs well under 1 GB of RAM on top of the browser; it finishes in well under a minute on a desktop machine and checks that the result is byte-identical to the reference conversion. Serve the `web/` folder from any static host (GitHub Pages, `python3 -m http.server -d web`) or just open `web/index.html`; details in [web/README.md](web/README.md).

**Alternative: the Python script** (same output, bit for bit). Needs Python 3.10+ (3.12 recommended), about 2 GB of free RAM and 1.5 GB of free disk, and internet access on first run (it creates `tools/.venv` and installs the pinned packages of `tools/requirements.txt`).

```sh
python3 tools/make_data.py DQ6.apk main.105.com.square_enix.android_googleplay.dq6.obb dqvi_data        # add --lang ja|ko|zh-tw|zh-cn if you want another language
```

Either way you get (the script takes a few minutes, the asset conversion is the long part):

```
lib/        libdq6core.so, libsdlib_android.so   (taken unchanged from the APK)
assets/     filelist.bin, ct.inf
main.obb    your OBB, unchanged
pack/       index.bin + 4 .pak files             (converted Unity assets, ~200 MB)
cg/         3 precompiled shader blobs
config.txt  user settings
```

Copy **the contents** of `dqvi_data/` (or of the folder you chose in the web page; or the `dqvi` folder of `dqvi.zip`) to `ux0:data/dqvi/` on the Vita (FTP via VitaShell, or USB). Total size ~400 MB.

### 4. Install the app
Install `dqvin.vpk` (from the [Releases](../../releases) page, or build it yourself, see below) with VitaShell. The bubble is "Dragon Quest VI". The first launch takes a little longer.

### config.txt
`ux0:data/dqvi/config.txt`, one `key=value` per line (`#` = comment):

| key | values | meaning |
|---|---|---|
| `lang` | `en` (default), `ja`, `ko`, `zh-tw`, `zh-cn` | game language (menus, native text, fonts). Changing it does not touch your saves. |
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
| `field_patch` | `1` (default), `0` | landscape: patch libdq6core so the world map draws a 59-column tile block (needed for the full 960 px width); `0` = limit the camera instead |

## Controls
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

## Saves
Written by the game itself to `ux0:data/dqvi/saves1/` (`data1..5.dat` = adventure logs/autosave, `data9.dat` = system data), in the original Android format. Back that folder up before updating.
Logs: `ux0:data/dqvi/dqvin1.log` (errors only in the release build).

## Troubleshooting
| symptom | cause / fix |
|---|---|
| crash at launch / "kubridge" in the log | kubridge is not loaded: check `ux0:tai/config.txt` (`*KERNEL` section) and reboot |
| black screen, log says `cannot open the asset pack` | `ux0:data/dqvi/pack/` missing or incomplete: redo step 3 and copy **all** files |
| log: `DevInit ... -> 0` or `cannot open main.obb` | `main.obb` missing/renamed, or it is not the main.105 OBB |
| the web page / `make_data.py` says "md5 mismatch" | wrong game version; this port supports Google Play v1.0.3 / main.105 only (`--skip-md5` at your own risk) |
| `make_data.py` fails in `pip install` | use Python 3.12 (`py -3.12`/`python3.12`); behind a proxy set `HTTPS_PROXY`; or install `tools/requirements.txt` yourself and pass `--no-venv` |
| error about shaders / `libshacccg` | `ux0:data/dqvi/cg/` missing (re-run step 3) or install libshacccg.suprx (see above) |
| wrong language | edit `lang=` in `config.txt` |
| out of memory on load | close other apps; the game needs ~250 MB; the app uses the extended memory mode (SFO ATTRIBUTE2) |
### Warp harness and Coverage

`ux0:data/dqvi/warp<slot>.on` (`game/WarpTest.cpp`, syntax in `WarpTest.hpp`) is a script run on the game thread after the native boot, through libdq6core's own debug entry points (decoded from the decompile, see DEVELOPERS.md "Battle" for the `DebugSetValue` / `DebugSetMapName` table): `chapter N` / `flag` / `gold` / `bank` / `coin` / `medal` / `item` / `party` / `raw K A B`, and `town NAME` / `townid` / `field` / `fieldid` / `fieldtype T` / `symbol N` / `casino` / `slot N` / `curling` / `book` / `bookfill` / `opening` / `staffroll` / `fin` / `battle MAP GROUPS` / `fight N ID`, which call `Global::start*` on `g_Global`. `dumpmaps` logs the 559 map ids and short names (`<letter><nn><u|d|m><area>`, e.g. `m01uout` / `m01dout` = town 01 outdoors in the upper / lower world, `d03db1` dungeon, `c01uf1` castle, `t01uout` tower; `u` and `d` are the two worlds, `m` the single-world places); `fieldtypes` logs the four world maps (`FIELD_TYPE 0..3` = `fieldu`, `fieldd`, `fields`, `fieldm1`). Battle stage names come from the pack (`map/btl/<first 6 chars>/stage/<name>.fld`): `btl_pl_d`, `btl_mt_d`, `btl_dk01`, `btld01a`, `btlc00a`, `btlt01a`, ... `fieldpos TX TY` / `fieldscale S` move/zoom the world-map player.
`tools/coverage_run.sh [name...]` runs `tools/coverage/<name>.warp` (headers `#shots` host frame numbers, `#dur` seconds, `#input <file>`, `#cfg k=v;k=v`) one muted emulator at a time (it queues on the machine-wide lock: a run can wait for many minutes, so the scenarios are *tours* that warp through several places per emulator launch) and keeps screenshots, the scenario log and issue extracts (STUB/UNPORTED/WRN/ERR after the warp, DABT) in `build/coverage/<name>/`; `tools/coverage_sheet.sh <name>` makes a contact sheet of the shots. Warp executes at host frame ~228 (`delay 150`); a town/dungeon is on screen ~70 frames later.

| place | warp script | result | issues (owner) |
|---|---|---|---|
| town exteriors, upper and lower world (`m01uout`/`m01dout`, `m06uout`/`m06dout`, `m10uout`/`m10dout`, `m05dout`, `m17mout`, `h01uout`, `h02dout`) | `tour_towns` | OK: 10/10 maps load and render (FLD + terrain + water + lighting), no log issues; the hero billboard is on screen in 7 of 10 (not in `m01*` / `m06*`: start position off the camera); the `u` and `d` variants of the same town look the same | - |
| castles / indoors (`c01uout`/`c01dout`, `c01uf1`/`c01df1`, `c05uout1`, `c05dout`, `c06mout`, `c07dout`, `m02ushop1`, `m01dm1f1`) | `tour_indoor` | OK: 10/10 load, no log issues (same after merging main). Real difference between worlds visible: `c05uout1` = intact castle, `c05dout` = ruined castle with purple haze | `c01uf1` / `c01df1` (castle floor 1): only a patch of floor, the rest of the room is black (FldObject / map objects) |
| dungeons, towers, specials (`d01uin1`, `d03db1`, `d04ub1`, `d05df1a`, `d12db1a`, `d14mf1`, `d18ub1a`, `t01uout`, `t02dout`, `s01dout`, `c00df1a`) | `tour_dungeons` | OK: 11/11 load, lit caves / lava / bridges / tower exteriors render, no log issues | - |
| world map, field types 0..3 (`fieldu`, `fieldd`, `fields`, `fieldm1`), `field`, `fieldpos` (merged main `575fbad`, Field delta ported) | `tour_fields` | the four types and `field` load and run (no DABT, ~27 Hz), no log issues. `fieldpos` works (after the DQ6 `getPosition` fix: it returns a pointer): `fieldpos 128 128` then 200 frames later the position reads (128, 127.62); the initial position is (0, 255.62) = sea. In one run the world scrolled to mountains + river at (128,128) and to coast / castle at (200,80) and (100,100); in `tour_fields` the four per-type frames at (128,128) all show the same sea + mountain view as the start position, only the last `field` + `fieldpos 100 100` scrolls (castle, river, bridges) | before the merge: `UNPORTED Field::Init(type 0xa10)` x3 and sea only. Open: the camera does not always follow `setPosition` and the four field types render the same map (Field owner) |
| forced battles on six stages (`btl_pl_d`, `btl_mt_d`, `btl_dk01`, `btld01a`, `btlc00a`, `btlt01a`) | `tour_battles` | OK: back-to-back `battle` warps, each stage background + 2 mottle slimes + Fight / Tactics / Party / Flee command UI, no log issues | - |
| battle to victory, pad only | `battle_win` (`battle_pad.txt`) | OK: Fight -> Attack -> target by Cross taps, damage message, "The mottle slime is defeated", experience, fade to the title; no STUB / ERR / DABT | after the win the game returns to the title (no game state): expected for forced battles |
| `fight N ID` forced group (`fight 3 12` after `battle`) | `fight_cmd` | OK: battle -> town -> three monsters of id 12 on `btl_mt_d` | - |
| casino poker / slot machines 0..2 / slime curling / monster book (empty and after `bookfill`) | `tour_minigames` | OK: poker (token window, pay table, card backs), slot machines (reels, bet arrows, Spin), curling course 3D scene, monster book page 1 (`???` entries, then names after `bookfill`) | before the merge: `UNPORTED SlimeCurlingPort` x2 and `FldObject::FixSlotPosition`; after merging main `575fbad` no log issues, the curling shot still shows the course without UI at that moment (shot at 70% of the 200-frame wait) |
| opening / staffroll / fin (`opening`, `staffroll`, `fin`) | `tour_ceremony` | OK after merging main `575fbad`: `opening` = credits ("Scenario & Game Designer YUJI HORII") over sky, `staffroll` = the end roll (black screen, coloured role / name lines), `fin` = the closing sky with the pegasus; no log issues | before the merge: `ERR Endroll: endroll/Retro5_endroll_en_01.bin missing` (Endroll was not ported yet) and `fin` showed "The End" on black |
| gold and command menu (`gold 12345`, `item`, Triangle menu, Attributes) | `cheats_menu` | OK: HUD shows 12345G, the command menu (Items / Magic / Attributes / Misc.) and the status page open with the pad | `ERR MenuPortItem(type 0): no item code 10` / `no item param 0/4` / `no item param 10/0` x3 when the Attributes page opens (MenuPortItem owner) |
| cfg cheats (`gold=7777 party_hp=300 party_mp=99 nodamage=1 noencount=1`) | `cheats_cfg` | OK: 7777G, hero Max HP 300 / Max MP 99 on the Attributes page; patch lines in the log | same 3 MenuPortItem ERR lines |
| `party` in the title state | `party` | DABT in libdq6core (`PartyStatus::add` without a loaded game), as in DQ5: not a port bug | - |
| `party` after a real New Game (pad-only name entry, prologue campfire) | `party_real` | OK: no fault, `battle` then shows Kklm and Carver, the pad-driven fight is won and the story resumes | only 2 of the 3 requested members appear (ids 0..2 are not all in the party in the prologue state) |
| not reachable by warp | - | best-dressed contest, Dama, slime / monster arena (`gMI_Contest*`, `gMI_Dama*`, `gMI_FightStadium*`): started by `script::CmdMiniGame` from town events; ship / carriage / vehicles (`FieldPlayerManager::setVehicle` needs a live field) | open: walk to the event in a real game |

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

## Build (developers)
You need a standard (hardfp) [vitasdk](https://github.com/vitasdk) and these packages (`vdpm`):
```sh
vdpm opensles libsndfile lame mpg123 opus libvorbis libogg flac libmathneon vitaShaRK kubridge taihen SceShaccCgExt zlib
git clone --recurse-submodules <this repository>      # vitaGL (lib/vitaGL) is built from the submodule, the SDK one lacks GL_COMBINE
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target dqvin.vpk-vpk -j8         # -> build/dqvin.vpk
```
or use the container: see [.github/workflows/compilation.yml](.github/workflows/compilation.yml) (`vitasdk/vitasdk`).

| CMake option | default | meaning |
|---|---|---|
| `CMAKE_BUILD_TYPE` | - | `Release` = optimised, errors-only log, no developer tools. `Debug` = full log + developer tools |
| `DQVI_DEV_TOOLS` | ON for Debug, OFF for Release | test scenes (`*test<slot>.on`), engine self tests, scripted UI (`ui_*` keys) |
| `DQVIN_SLOT` | 1 | install slot 1-9 (title id `DQVIN000<slot>`, `saves<slot>`, `dqvin<slot>.log`): lets several builds coexist (development) |
| `DQVI_FAST_BOOT` | ON for Debug, OFF for Release | shortened boot logos (development) |
| `VITA_VERSION` (edit CMakeLists) | `01.00` | version shown in the LiveArea / SFO |

LiveArea images (`extras/livearea/*.png`) are generated from the game's own launcher icon by `extras/livearea/src/make_art.py <apk>`; they remain Square Enix artwork, replace them if you redistribute a VPK.

## On-Vita data preparation instead of a PC step? (evaluated, not implemented)
The converter (`tools/convert`) is Python + UnityPy + texture decoders. A first-boot converter on the Vita would remove the PC step, but:

| | PC script (current) | converter inside the VPK |
|---|---|---|
| effort for the user | one command, 5 min, needs Python | none |
| implementation | done (~1k lines Python, reuses UnityPy) | needs a C++ port of: Unity 4.7 serialized-file + TypeTree reader, LZ4/deflate handling, ETC/PVRTC/DXT/ASTC texture decoders -> RGB565/RGBA4444, mesh/material/animation/shader conversion, prefab flattening (~5-8k lines, no UnityPy equivalent exists in C) |
| speed | ~25 s on 8 cores | 4-core 444 MHz ARM + memory-card IO: estimated 1-3 hours for 21 600 files / 390 MB of serialized data (and it would have to be redone for every converter bug fix) |
| memory | ~2 GB RAM | 512 MB total: needs a streaming converter, no global object graph |
| risk | low, testable in CI, reproducible | high; every format bug is a crash on device |

A cheaper middle road if the PC step turns out to be a barrier: keep the converter on the PC but publish a tiny desktop GUI/exe wrapper (PyInstaller, one click, drag & drop the APK+OBB) - the script is already self-contained and cross-platform. A lazy "convert on first use" scheme inside the game would still need the full C++ converter. Recommendation: stay with `make_data.py`.

## Credits
TheFloW (so_util), gl33ntwine (soloader-boilerplate, FalsoJNI), Rinnegatamante (vitaGL, vitaShaRK), frangarcj (opensles), bythos14 (kubridge), the vitasdk team; UnityPy (K0lb3) for the converter.
Dragon Quest is a trademark of Square Enix. This project contains no Square Enix game data.

| `source/game/{MenuPortItemTable_NewGame,InputName,PadFocus}.*` | **WP3** (WP4b screens taken over on the New Game path: PortalButton id 74, StartNameEntry id 55 + InputName keyboard; PadFocus = physical-button navigation of every MenuPortItem screen) | New Game path + pad-only play: `tools/padonly_to_cabin.txt` is an input script that goes boot -> new game -> name -> ship cabin -> walk -> command menu with buttons only (`INPUT_SCRIPT=tools/padonly_to_cabin.txt tools/run_vita3k.sh 540 "..."`, delete ux0:data/dqvi/saves<slot> first) |
