# DQ6 bring-up: disabled / unresolved DQ5 items

Everything below logs a message at run time (`l_warn`), so `build/dqvin.log` shows which one fired.

## Disabled because the DQ5 value is not re-derived (grep `TODO(devtools)`)
- `WarpTest` (`warp<slot>.on`, cfg `warp=`): DQ5 `DebugSetValue` kinds, `C-<n>`/`B-<map>` debug map names, `Global::start*` names (DQ6 has no `startSlimeRace`, `startSlimeTouch`, `startSurechigai`, `startOpeningStaff`). `kWarpVerified = false`.
- `BattleTest` (`battletest<slot>.on`): same reason. `kBattleVerified = false`.
- `DevCheats` `gold`, `party_hp`, `party_mp` (DebugSetValue 3 / 0x11 / 0x12). `noencount` (patches `btl::Encount::brew`, callers `execField`/`execDungeon` checked in Ghidra: nonzero = battle) and `nodamage` (`setNoDamageEnable(bool)` just stores the flag) were re-checked and stay.

## Re-derived
- `field_patch` (world-map widening): four sites, see `source/native/field_patch.cpp`. In DQ6 the tile list no longer comes from the host: `FieldSet(Vector2[] dst, int opt)` -> `fld::FieldData::setMeshInfo` fills the UVs from the native world map.

## DQ6 delta ported (game systems)
- `FldObject` (FLD_MESH_VTX/FLD_VTX_DATA vertex animation, UpdateChecker + `updater` per motion, MoveToEventCameraFirstKey, FixSlotPosition, SystemInit), `Chara` (ChangeBillboardCalc, SetupHue, SetHue, m_position), `Field` (Init(type), MeshField x2, `Field/field0..3`, `Field/symbol`, camera y 850 / far 950), `FieldSymbol` (53 symbols, SetInfo/ChangeMesh), `Endroll` (Retro6_endroll_{en,ja}, scroll 1.55, no petals), `Capture` (Pegasus 9, IDO 10, mask 11). `DeltaUnported.cpp` is gone.
- Sound, SceneCamera, MeshChara, Spotlight, NetConnection needed no more than the earlier delta (NetConnectionStub is offline: cloud save names / first-data check are never used).
- Shaders new in DQ6: `CaptureBlur2`, `Pegasus`, `Ido` (FFP, UVs generated on the CPU, `ShaderDesc::uvgen`), `ScreenMask` (plain texture), `CharaHueGray`, `CharaHueIce` (CG programs `dqvi_hue_gray`, `dqvi_hue_ice`; `cg_precompile=1` in the cfg compiles all CG programs once so the blobs can be copied from `ux0:data/dqvi/cg` to `extras/cg`). `Shader::Find("Diffuse")` is Unity's built-in default (no warning).

## Verified in Vita3K (2026-10-31)
- World map: `tour_fields` / `tour_fieldpos` (land at 960 px with the 59-column patch: towns, castle, bridges, mountains, symbols, no seam, no void), `Field::Init(0xa10)` = field0 + `Field/symbol` + second mesh.
- Title flyover: the black wedge at the right edge was the clear colour behind the finite ocean model `e02din1` (not `field_patch`); landscape now paints it sea blue (`FldObject::Load`).
- Endroll (`tour_ceremony`, Retro6 resources), towns / indoor / dungeon FLD tours, minigames, battle_win: no STUB / UNPORTED / ERR / DABT.
- `FXTEST="all 40"`: Pegasus, IDO, screen mask drawn; `CHARATEST="1 6"`: CharaHueGray / CharaHueIce from the shipped blobs.

## Still open
- `MenuPort` port-0 command 6 (open the Dragon Quest Portal site): ignored (no portal on the Vita).
- `tour_indoor`: `c01uf1` (castle floor 1) shows the floor texture only along the walls, the middle of the room is black (floor mesh is a y=0 plane with a valid texture and normals; cause not found, maybe an event-dependent object).
- Pad-only play-through reaches the prologue campfire and the cliff path (`e01din1` / `e01din2`) but loops there; the DQ6 map screen (`dq6ds_ulmap0`) and CityMap were not reached (Misc. -> first entry is the quick-save question; the map is probably on the unmapped TouchPad "Extra Button").
- `TouchPad` "Extra Button" (pad bit 8192): no physical mapping yet.
- Screen mask effect (11) is a faithful port of the portrait maths; in landscape the mask square is 960 px wide (not adapted, not seen in play).

## Removed (DQ6 lacks them)
`CgController`, `SlimeTouchBehaviour`, `SlimeTouchPort` (`SlimeTouch.{cpp,hpp}`), `Volcano` (`FieldSymbol` falls back to the plain quad). `FxTest slime` effect dropped.
