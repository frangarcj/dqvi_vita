// game/DeltaUnported.cpp -- DQ6 members that boot-flow classes (NativeManager, MainLoop) already call but whose class has not been delta-ported yet.
// Each body logs "UNPORTED <name>" once and does nothing (the native packet stream stays synchronised: operands are consumed by the caller).
// WHOEVER PORTS THE CLASS (FldObject.cs / Chara.cs delta) DELETES THE MATCHING LINE HERE and writes the real member.
#include "game/Chara.hpp"
#include "game/FldObject.hpp"
#include "utils/logger.h"

#define DQVI_UNPORTED(name) do { static bool once_; if (!once_) { once_ = true; l_warn("UNPORTED " name " (DQ6 delta not ported yet)"); } } while (0)

void FldObject::MoveToEventCameraFirstKey(int, int, bool) { DQVI_UNPORTED("FldObject::MoveToEventCameraFirstKey"); }
void FldObject::FixSlotPosition() { DQVI_UNPORTED("FldObject::FixSlotPosition"); }
void FldObject::SystemInit() { DQVI_UNPORTED("FldObject::SystemInit"); }
void Chara::ChangeBillboardCalc() { DQVI_UNPORTED("Chara::ChangeBillboardCalc"); }
void Chara::SetupHue(bool, float) { DQVI_UNPORTED("Chara::SetupHue"); }
void Chara::SetHue(float) { DQVI_UNPORTED("Chara::SetHue"); }
