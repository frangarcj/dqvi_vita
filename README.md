# Dragon Quest VI (PS Vita)

<p align="center"><img src="extras/livearea/pic0.png" width="480"></p>

A native PS Vita port of the Android version of *Dragon Quest VI: Realms of Revelation* (Square Enix, v1.0.4). The Android game logic (`libdq6core.so`) and audio engine
(`libsdlib_android.so`) are loaded in memory and run unchanged; everything that Unity did (scenes, sprites, UI, effects) is a C++ re-implementation on top of vitaGL.
**No Unity runtime is involved and no game data is included**: you convert your own copy of the game once, on a PC.

* Languages: the OBB ships five message sets (`msg/en`, `ja`, `ko`, `sl`, `tl`), selectable with `lang=` in `config.txt`: English (default), Japanese, Korean, Simplified Chinese (`sl`) and Traditional Chinese (`tl`).
* Landscape display (the original is portrait-only; `layout=portrait` restores it). Physical controls plus touch, as on Android. Saves are the original format (`data<N>.dat`).
* Cloud Save / Google Drive and the online features (campaign codes, the Dragon Quest Portal link) are not available: the port runs offline and the game is expected to show its normal "connection failed" message.

Status: **work in progress, not a finished port.** What has been checked, only in the Vita3K emulator on macOS (2026-10-30): the so-loader runs `libdq6core.so` and `libsdlib_android.so` with the converted DQ6 pack (44 229 objects),
the English title screen with the start menu renders in landscape (observed in the development screenshots and logs), and every MenuPort screen id (1-113) builds and renders without errors in the development UI tour (see [DEVELOPERS.md](DEVELOPERS.md)).
The DQ6 game systems (field maps, characters, world map, screen effects, ending roll, Slime Curling) were ported line by line from the DQ6 C#. Checked in Vita3K with physical-button input only (2026-10-31): New Game with name entry, the prologue up to Murdaw's castle (`e01din1` -> `e01din2` -> cutscene -> `c00df1a`, closed-loop script `tools/padonly_dq6_prologue.txt`); in Murdaw's antechamber the earlier "stuck at a door" turned out to be a **route problem, not a port bug** (the script locks all four double doors; the way on is a doorway in the north wall, `docs/DQ6_TODO.md`), and from a loaded save the pad walked `c00df1a` -> `c00df1b` and along its corridor; in the first real town (`m01uout`, reached by a **forced warp** from the loaded campfire save, so its NPCs are the real script spawns) the pad entered the church door, talked to the priest, **saved to slot 1 and loaded that slot back from the title with Continue**; a random field battle was fought and won on the world map (entry forced with the `symbol` / `field` harness commands, encounters on); in a real New Game state (world map reached by a warp): command menu, Items, Magic, Attributes, Misc., Quick Save, a forced battle fought and won, the world map and a town map opened with Square. Also verified by pad from a loaded save (see docs/DQ6_TODO.md): command-menu Down taps (fixed), Quick Save write and load-back (world map), a weapon-shop purchase with equip and a sale, a pot, an NPC conversation, an inn stay; those places were entered with harness warps. **Not played / not verified**: the prologue past `c00df1c` (not verified by us, left to a play test; the first real town was reached by warp), walking in through the shop door, the Extra Button's effect in a vehicle, any vehicle at all. Of the five languages only English has been seen on screen with DQ6 data. **A real PS Vita has not been tested at all** (performance, memory, controls and touch on hardware are unknown). Open items: [docs/DQ6_TODO.md](docs/DQ6_TODO.md).

## Setup (end users)

### 1. Vita requirements
* A hacked PS Vita with [taiHEN](https://github.com/yifanlu/taiHEN). Install **kubridge**: copy `kubridge.skprx` ([releases](https://github.com/bythos14/kubridge/releases/)) to `ux0:tai/` and add it under `*KERNEL` in `ux0:tai/config.txt`:
  ```
  *KERNEL
  ux0:tai/kubridge.skprx
  ```
  (reboot afterwards).
* `libshacccg.suprx` is **not needed** as long as `ux0:data/dqvi/cg/*.bin` exists (prepared by step 3; the VPK also carries the same blobs): all five programmable shaders (GRAY, SEPIA screen, SEPIA field and the two DQ6 character-hue shaders `dqvi_hue_gray`, `dqvi_hue_ice`) are shipped precompiled. If you delete `cg/` the game falls back to compiling them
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
cg/         5 precompiled shader blobs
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
Cross / Circle / Triangle / Square / L / R / Start / Select are inherited from the DQ5 port; the map and Extra rows were checked against the DQ6 native code (see the verification notes in [docs/DQ6_TODO.md](docs/DQ6_TODO.md)).

| Button | Field | Menus |
|---|---|---|
| D-pad / left stick | move | move the focus |
| Cross | **talk to the NPC in front of you, check / open a chest, pot, statue or door, advance messages** (A, 0x200; `TownPlayerEtc::resetOnFrame` reads this bit) | confirm |
| Circle | **party chat** (B, 0x400 = the Android "Talk" button, native `TownCommandPartyTalk`: your companions talk to you, "There's no one in the party to talk to at the moment" when alone); it does **not** talk to NPCs | cancel / back |
| Triangle | command menu (Items, Magic, Attributes, Misc.) | button coded X |
| Square | map: world map or town map (the native side opens it on the Y bit when the place has one); Circle goes back / closes it | button coded Y |
| L + Triangle | **Extra Button** (only while riding the gourd, the submarine or the pegasus-ex, the three vehicle modes in which the original shows it): dive / surface, enter the gourd, pegasus change | |
| L / R (or right stick) | rotate the camera; L+R or R3 = reset north | page arrows |
| Start | quit dialog | |
| Select | pointer cursor (left stick moves it, Cross = tap) | |
| touch screen | everything that was touch-only on Android (name entry, shops, battle commands ...) | |

DQ6 specifics: the Slime Curling mini game has a pad mode (d-pad/stick move the stylus, L slow, R fast, Cross = stylus down). The Portal-site command of the main menu does nothing on the Vita. The Android on-screen buttons (map, command, extra) are drawn by the native menu code; the button icons are the same, the pad shortcuts above replace the taps.

## Saves
Written by the game itself to `ux0:data/dqvi/saves1/` (`data<N>.dat`), in the original Android save format. Back that folder up before updating. Verified in Vita3K for DQ6: New Game creates `data1..3.dat` (slot 1 "Prologue"), Quick Save writes `data4/5.dat`, and the title's Continue loads slot 1 back. The in-game save at a church / inn was not reached.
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

`ux0:data/dqvi/warp<slot>.on` (`game/WarpTest.cpp`, syntax in `WarpTest.hpp`) is a script run on the game thread after the native boot, through libdq6core's own debug entry points (decoded from the decompile, see DEVELOPERS.md "Battle" for the `DebugSetValue` / `DebugSetMapName` table): `chapter N` / `flag` / `gold` / `bank` / `coin` / `medal` / `item` / `party` / `raw K A B`, and `town NAME` / `townid` / `field` / `fieldid` / `fieldtype T` / `symbol N` / `casino` / `slot N` / `curling` / `book` / `bookfill` / `opening` / `staffroll` / `fin` / `battle MAP GROUPS` / `fight N ID`, which call `Global::start*` on `g_Global`. `dumpmaps` logs the 559 map ids and short names (`<letter><nn><u|d|m><area>`, e.g. `m01uout` / `m01dout` = town 01 outdoors in the upper / lower world, `d03db1` dungeon, `c01uf1` castle, `t01uout` tower; `u` and `d` are the two worlds, `m` the single-world places); `fieldtypes` logs the four world maps (`FIELD_TYPE 0..3` = `fieldu`, `fieldd`, `fields`, `fieldm1`). Battle stage names come from the pack (`map/btl/<first 6 chars>/stage/<name>.fld`): `btl_pl_d`, `btl_mt_d`, `btl_dk01`, `btld01a`, `btlc00a`, `btlt01a`, ... `fieldpos TX TY` / `fieldscale S` move/zoom the world-map player.
`tools/coverage_run.sh [name...]` runs `tools/coverage/<name>.warp` (headers `#shots` host frame numbers, `#dur` seconds, `#input <file>`, `#cfg k=v;k=v`) one muted emulator at a time (it queues on the machine-wide lock: a run can wait for many minutes, so the scenarios are *tours* that warp through several places per emulator launch) and keeps screenshots, the scenario log and issue extracts (STUB/UNPORTED/WRN/ERR after the warp, DABT) in `build/coverage/<name>/`; `tools/coverage_sheet.sh <name>` makes a contact sheet of the shots. Warp executes at host frame ~228 (`delay 150`); a town/dungeon is on screen ~70 frames later.

| place | warp script | result | issues (owner) |
|---|---|---|---|
| town exteriors, upper and lower world (`m01uout`/`m01dout`, `m06uout`/`m06dout`, `m10uout`/`m10dout`, `m05dout`, `m17mout`, `h01uout`, `h02dout`) | `tour_towns` | OK: 10/10 maps load and render (FLD + terrain + water + lighting), no log issues; the hero billboard is on screen in 7 of 10 (not in `m01*` / `m06*`: start position off the camera); the `u` and `d` variants of the same town look the same | - |
| castles / indoors (`c01uout`/`c01dout`, `c01uf1`/`c01df1`, `c05uout1`, `c05dout`, `c06mout`, `c07dout`, `m02ushop1`, `m01dm1f1`) | `tour_indoor` | OK: 10/10 load, no log issues (same after merging main). Real difference between worlds visible: `c05uout1` = intact castle, `c05dout` = ruined castle with purple haze | `c01uf1` / `c01df1`: not a drawing bug. The floor has a rectangular hole with no geometry in any object (host raster), the door grass strips fade to black by design; the hero walks out of the void by pad (`c01walk`). See docs/DQ6_TODO.md |
| dungeons, towers, specials (`d01uin1`, `d03db1`, `d04ub1`, `d05df1a`, `d12db1a`, `d14mf1`, `d18ub1a`, `t01uout`, `t02dout`, `s01dout`, `c00df1a`) | `tour_dungeons` | OK: 11/11 load, lit caves / lava / bridges / tower exteriors render, no log issues | - |
| world map, field types 0..3 (`fieldu`, `fieldd`, `fields`, `fieldm1`), `field`, `fieldpos` (merged main `575fbad`, Field delta ported) | `tour_fields` | the four types and `field` load and run (no DABT, ~27 Hz), no log issues. `fieldpos` works (after the DQ6 `getPosition` fix: it returns a pointer): `fieldpos 128 128` then 200 frames later the position reads (128, 127.62); the initial position is (0, 255.62) = sea. In one run the world scrolled to mountains + river at (128,128) and to coast / castle at (200,80) and (100,100); in `tour_fields` the four per-type frames at (128,128) all show the same sea + mountain view as the start position, only the last `field` + `fieldpos 100 100` scrolls (castle, river, bridges) | before the merge: `UNPORTED Field::Init(type 0xa10)` x3 and sea only. Open: the camera does not always follow `setPosition` and the four field types render the same map (Field owner) |
| forced battles on six stages (`btl_pl_d`, `btl_mt_d`, `btl_dk01`, `btld01a`, `btlc00a`, `btlt01a`) | `tour_battles` | OK: back-to-back `battle` warps, each stage background + 2 mottle slimes + Fight / Tactics / Party / Flee command UI, no log issues | - |
| battle to victory, pad only | `battle_win` (`battle_pad.txt`) | OK: Fight -> Attack -> target by Cross taps, damage message, "The mottle slime is defeated", experience, fade to the title; no STUB / ERR / DABT | after the win the game returns to the title (no game state): expected for forced battles |
| `fight N ID` forced group (`fight 3 12` after `battle`) | `fight_cmd` | OK: battle -> town -> three monsters of id 12 on `btl_mt_d` | - |
| casino poker / slot machines 0..2 / slime curling / monster book (empty and after `bookfill`) | `tour_minigames` | OK: poker (token window, pay table, card backs), slot machines (reels, bet arrows, Spin), curling course 3D scene, monster book page 1 (`???` entries, then names after `bookfill`) | before the merge: `UNPORTED SlimeCurlingPort` x2 and `FldObject::FixSlotPosition`; after merging main `575fbad` no log issues, the curling shot still shows the course without UI at that moment (shot at 70% of the 200-frame wait) |
| opening / staffroll / fin (`opening`, `staffroll`, `fin`) | `tour_ceremony` | OK after merging main `575fbad`: `opening` = credits ("Scenario & Game Designer YUJI HORII") over sky, `staffroll` = the end roll (black screen, coloured role / name lines), `fin` = the closing sky with the pegasus; no log issues | before the merge: `ERR Endroll: endroll/Retro5_endroll_en_01.bin missing` (Endroll was not ported yet) and `fin` showed "The End" on black |
| gold and command menu (`gold 12345`, `item`, Triangle menu, Attributes) | `cheats_menu` | OK: HUD shows 12345G, the command menu (Items / Magic / Attributes / Misc.) and the status page open with the pad | none after the final merge: the `ERR MenuPortItem(type 0): no item code ...` lines seen on the pre-merge build no longer fire |
| cfg cheats (`gold=7777 party_hp=300 party_mp=99 nodamage=1 noencount=1`) | `cheats_cfg` | OK: 7777G, hero Max HP 300 / Max MP 99 on the Attributes page; patch lines in the log | none (as above) |
| `party` in the title state | `party` | DABT in libdq6core (`PartyStatus::add` without a loaded game), as in DQ5: not a port bug | - |
| `party` after a real New Game (pad-only name entry, prologue campfire) | `party_real` | OK: no fault, `battle` then shows Kklm and Carver, the pad-driven fight is won and the story resumes | only 2 of the 3 requested members appear (ids 0..2 are not all in the party in the prologue state) |
| world map by pad: Square opens the map, Cross on the focused icon toggles overview / detail; town map (`m01uout`); Extra Button mapping | `tour_mapscreen`, `tour_mapclose`, `tour_citymap`, `tour_extra` | OK: `dq6ds_ulmap0` with the hero marker, the detail map, Circle closes it; town map with its texture, shop list, Circle back / close; `tour_extra` forces input mode 3 (`inputmode=3`) and shows pad word 0x2010 for L+Triangle | - (Circle closes through a synthetic tap on the Back icon, see docs/DQ6_TODO.md) |
| pad-only prologue (real New Game) | `tools/padonly_dq6_prologue.txt` (`goto`, `scenelog`) | campfire -> cliff path -> cutscene -> Murdaw's castle `c00df1a`; the old bounce between `e01din1` / `e01din2` was a blind-script artefact | the doors of `c00df1a` are script-locked on purpose; the exit is the north doorway (reached `c00df1b` by pad from a loaded save: `castle.warp`); the route beyond `c00df1c` was not played |
| real game state on the world map by pad: command menu, Items / Magic / Attributes / Misc., Quick Save, forced battle won, back to the field | `play3`, `play4` (pad New Game, then warp `fieldtype 0`, `gold`, `battle`) | OK, screenshots checked; Quick Save wrote `saves1/data4.dat` / `data5.dat` | - |
| title -> Continue -> slot 1 -> load | `loadgame` | OK: slot list `1: aaaaaaaa LV 1 000:00 Prologue`, loads the prologue campfire with its dialogue | Continue a suspended adventure (the Quick Save) not loaded back |
| slime curling with the pad | `curling_pad` | course, slime and stylus cross-hair render, d-pad moves the stylus | select screen (id 104) not shown by the warp |
| field sepia shader | `fldsepia` (`fldsepia=1`) | OK: sepia tone, alpha-tested objects cut out correctly | - |
| soak (2 iterations: town, forced battle by pad, world map) | `soak2` | 5400 frames, 37 ms/frame, heap / arena flat, no DABT | - |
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
| `scenelog=N` | every N frames: map, `Global.Flag`, pad word, open MenuPorts and the position of every chara slot (dev builds; used by the input script's closed-loop `goto`) |
| `inputmode=N` | force the pad input mode (1 gourd, 3 submarine, 5 pegasus-ex show the Extra Button, L+Triangle) |
| `fldsepia=1` | apply the field sepia shaders to the first real map (what the native's `fld_color` command does) |

## Open problems / next steps
See [docs/DQ6_TODO.md](docs/DQ6_TODO.md). Main items: the pad-only route past `c00df1c` (battles, statues) was not played, so the first real town was reached by a warp; shops / chests / pots / inns / Quick Save load-back / vehicles were not checked; the Portal command does nothing; the Extra Button (L+Triangle) is mapped but its effect in a vehicle was not seen; the screen-mask effect is not adapted to landscape. Real-hardware testing has not started.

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
