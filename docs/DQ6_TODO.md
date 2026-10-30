# DQ6 bring-up: disabled / unresolved DQ5 items

Everything below logs a message at run time (`l_warn`), so `build/dqvin.log` shows which one fired.

## Disabled because the DQ5 value is not re-derived (grep `TODO(devtools)`)
- `WarpTest` (`warp<slot>.on`, cfg `warp=`): DQ5 `DebugSetValue` kinds, `C-<n>`/`B-<map>` debug map names, `Global::start*` names (DQ6 has no `startSlimeRace`, `startSlimeTouch`, `startSurechigai`, `startOpeningStaff`). `kWarpVerified = false`.
- `BattleTest` (`battletest<slot>.on`): same reason. `kBattleVerified = false`.
- `DevCheats` `gold`, `party_hp`, `party_mp` (DebugSetValue 3 / 0x11 / 0x12). `noencount` (patches `btl::Encount::brew`, callers `execField`/`execDungeon` checked in Ghidra: nonzero = battle) and `nodamage` (`setNoDamageEnable(bool)` just stores the flag) were re-checked and stay.

## Re-derived
- `field_patch` (world-map widening): four sites, see `source/native/field_patch.cpp`. In DQ6 the tile list no longer comes from the host: `FieldSet(Vector2[] dst, int opt)` -> `fld::FieldData::setMeshInfo` fills the UVs from the native world map.

## Unported DQ6 delta that the boot flow already calls (logged `UNPORTED ...` once; delete the stub when you port the class)
- `source/game/DeltaUnported.cpp`: `FldObject::{MoveToEventCameraFirstKey, FixSlotPosition, SystemInit}`, `Chara::{ChangeBillboardCalc, SetupHue, SetHue}`.
- `Field::Init(int type)` / `Field::SetIndexList(Vector3, int)`: signatures follow DQ6 but the body is still the single-mesh DQ5 world map (`MeshField` x2, `Field/symbol`, 21 symbols, camera z 850).
- `dqvi_CreateSlimeCurlingPort` (MenuPort category 5): weak stub, returns nullptr (`UNPORTED SlimeCurlingPort`).
- MenuPort port-0 command 6 (open the Dragon Quest Portal site): ignored.
- `TouchPad` "Extra Button" (pad bit 8192): no physical mapping yet.

## Removed (DQ6 lacks them)
`CgController`, `SlimeTouchBehaviour`, `SlimeTouchPort` (`SlimeTouch.{cpp,hpp}`), `Volcano` (`FieldSymbol` falls back to the plain quad). `FxTest slime` effect dropped.
