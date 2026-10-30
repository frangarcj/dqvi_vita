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

## Still open
- `MenuPort` port-0 command 6 (open the Dragon Quest Portal site): ignored (no portal on the Vita).
- `TouchPad` "Extra Button" (pad bit 8192): no physical mapping yet.
- Screen mask effect (11) is a faithful port of the portrait maths; in landscape the mask square is 960 px wide (not adapted, not seen in play).

## Removed (DQ6 lacks them)
`CgController`, `SlimeTouchBehaviour`, `SlimeTouchPort` (`SlimeTouch.{cpp,hpp}`), `Volcano` (`FieldSymbol` falls back to the plain quad). `FxTest slime` effect dropped.
