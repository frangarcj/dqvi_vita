// game/WarpTest.hpp -- OWNER: WP5 (dev aid).  "Warp" harness: ux0:data/dqvi/warp<slot>.on is a script executed line by line on the game thread once the native boot is done,
// through libdq6core's own debug / game-part entry points (decoded from DebugSetValue / DebugSetMapName / Global::start*), so the game can be dropped anywhere:
//   wait N                      frames to wait before the next line
//   chapter N                   DebugSetMapName("C-N")      -> story chapter word (Global-independent object, +4): 1..5 story, 6 ending, 7 title (cmdSetChapter stores arg+1)
//   flag ID [0|1]               DebugSetValue(100, ID, v)   -> GameFlag::set / remove (101 / 102 address the two other flag tables: `raw 101 ID 1`)
//   gold N | bank K | coin N | medal N     DebugSetValue(3|4|5|7, 0, N)   (bank in thousands)
//   item ID N                   DebugSetValue(2, ID, N)     (ID 0: fill the bag, -1: empty it; N capped at 99)
//   party ID...                 DebugSetValue(12, 0/ID/-1)  (player ids)
//   raw K A B                   DebugSetValue(K, A, B)      any other case       map NAME  DebugSetMapName(NAME) (non-prefixed: reserve map name)
//   town NAME | townid ID | firsttown | debugtown | field | fieldid ID | fieldtype T | fieldtypes | symbol N | casino | slot N | gamestatus N | curling | book | bookfill | opening | staffroll | fin | title | load
//                               Global::startTown(NAME) etc. (g_Global is the object: `this` = &g_Global).  `casino` = poker (setMinigame(0)); `slot N` = setMinigame(1)+setGameStatus(N)
//                               `field` = startField(9999), `fieldid` = startField(map id), `fieldtype T` = startField(getFieldMapId(FIELD_TYPE T)), `symbol N` = DebugSetMapName("F-N") (direct jump to world-map symbol N, then `field`)
//                               `bookfill` = DebugSetMapName("D-880"): every monster seen + monster-book item; `opening` = startTitle (ceremony type 1)
//   fieldgetpos | fieldpos TX TY   log / set the world-map player position (tiles, 16.16 fixed)
//   fieldscale S                host zoom of the world-map camera (Field::SetScale)
//   dumpmaps                    log every map id and its short name ("MAP <id> <name>")
//   battle MAP GROUPS...        same as BattleTest ("battle btl_pl_d 1x2");  fight N ID  = DebugSetMapName("N-ID"): N monsters of id ID on the stage of the last `battle`/"B-" name
#pragma once
namespace WarpTest { bool Requested(); void Create(); void CreateFromCfg(); }      // CreateFromCfg: cfg `warp=<map>` [`warp_chapter=N`, `warp_delay=F`] on top of the normal boot (DevCheats)
