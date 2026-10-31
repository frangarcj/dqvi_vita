// game/DevCheats.cpp -- OWNER: WP3.  See DevCheats.hpp.
#include "game/DevCheats.hpp"

#include <kubridge.h>
#include <cstdint>
#include <string>
#include <cstring>

#include "game/MainLoop.hpp"
#include "game/NativeManager.hpp"
#include "game/TouchPad.hpp"
#include "game/WarpTest.hpp"
#include "loader/loader.h"
#include "miniunity.hpp"
#include "native/native_bridge.hpp"
#include "platform/cfg.hpp"
#include "utils/logger.h"

using namespace miniunity;

namespace DevCheats {
bool HeroPosLog() { static int v = -1; if (v < 0) v = Cfg::GetInt("heropos", 0); return v != 0; }
}

namespace {
bool PatchNoEncounter() {
  uintptr_t brew = loader_symbol("dq6core", "_ZN3btl7Encount4brewEv");
  if (!brew) { l_error("noencount: btl::Encount::brew not found"); return false; }
  if (brew & 1) { l_error("noencount: brew is Thumb code (%p), not patching", (void*)brew); return false; }
  const uint32_t code[2] = { 0xe3a00000u /* mov r0, #0 */, 0xe12fff1eu /* bx lr */ };
  l_info("noencount: patching btl::Encount::brew at %p (first word was %08x)", (void*)brew, *(volatile uint32_t*)brew);
  kuKernelCpuUnrestrictedMemcpy((void*)brew, code, sizeof(code));
  kuKernelFlushCaches((void*)brew, sizeof(code));
  return true;
}

#ifdef DQVI_DEV_TOOLS
// `scripttrace=1` (cfg): trace of the native script VM.  libdq6core keeps the command executor in the global args::ScriptParam::executeCommandFunction_
// (set again by every script::ScriptSystem::setup, so it is re-hooked each frame); every command record is {u16 op, u8 flags, u8 ?, i32 args...}
// (tools/re/script_dump.py has the opcode names).  A line is logged the first time a record is seen and whenever its result changes:
//   STRACE f<frame> ctrl<placement ctrl id> op=<hex> fl=<flags before> r=<result> a=<first 6 args>
// Condition commands that stay false are therefore logged once, a flipped condition (cmdIsSpeaked, cmdGetFlag...) and every executed action show up.
#include <unordered_map>
typedef uint32_t (*ScriptExecFn)(void*);
static ScriptExecFn s_scriptOrig = nullptr;
static int (*s_getCtrlId)() = nullptr;
static std::unordered_map<void*, int> s_scriptSeen;
static int s_traceFrame = 0;
static uint32_t ScriptTraceHook(void* cmd) {
  const uint8_t* b = (const uint8_t*)cmd;
  unsigned op = b[0] | (b[1] << 8), fl = b[2];
  const int32_t* a = (const int32_t*)(b + 4);
  uint32_t r = s_scriptOrig(cmd);
  int key = (int)(r & 0xff) | 0x100;
  auto it = s_scriptSeen.find(cmd);
  if (it == s_scriptSeen.end() || it->second != key) {
    s_scriptSeen[cmd] = key;
    l_info("STRACE f%d ctrl%d op=%x fl=%x r=%u a=%d,%d,%d,%d,%d,%d", s_traceFrame, s_getCtrlId ? s_getCtrlId() : -1, op, fl, r & 0xff, a[0], a[1], a[2], a[3], a[4], a[5]);
  }
  return r;
}
static void ScriptTraceInstall() {
  s_traceFrame++;
  static uintptr_t* slot = (uintptr_t*)loader_symbol("dq6core", "_ZN4args11ScriptParam23executeCommandFunction_E");
  if (!slot) return;
  if (!s_getCtrlId) s_getCtrlId = (int (*)())loader_symbol("dq6core", "_ZN6script18getPlacementCtrlIdEv");
  uintptr_t cur = *slot;
  if (cur && cur != (uintptr_t)&ScriptTraceHook) {
    s_scriptOrig = (ScriptExecFn)cur;
    *slot = (uintptr_t)&ScriptTraceHook;
    s_scriptSeen.clear();
  }
}
#endif

// `fntrace=<alias,alias,...|all>` (cfg): log the return value of selected libdq6core functions (ARM, at most 4 integer args, int / bool / void result) whenever it changes
// (and the first call).  A hook overwrites the first two instructions with `ldr pc, [pc, #-4]; .word thunk`; the thunk logs, restores the two original words, calls the function
// in place and patches again (single game thread, the traced functions are not recursive).  Aliases: see kFnAlias.
struct FnAlias { const char* alias; const char* sym; bool args = false; };
static const FnAlias kFnAlias[] = {
  {"talk",       "_ZN3twn17TownPlayerManager20checkTalkToCharacterEv"},
  {"talknear",   "_ZN3twn20TownCharacterManager25checkTalkingNearCharacterERN2ar12Fix32Vector3Esi"},
  {"settalked",  "_ZN3twn20TownCharacterManager9setTalkedEib"},
  {"btntalk",    "_ZN3twn21TownCommandButtonTalk6isExecEv"},
  {"btnsearch",  "_ZN3twn23TownCommandButtonSearch6isExecEv"},
  {"partytalk",  "_ZN3twn20TownCommandPartyTalk6isExecEv"},
  {"searchobj",  "_ZN3twn17TownPlayerManager17checkSearchMapObjEb"},
  {"doorinfo",   "_ZN3twn20TownPlayerActionUtil15execSetDoorInfoEv"},
  {"doorid",     "_ZN3twn20TownPlayerActionUtil15getDoorObjectIdEv"},
  {"doorsetup",  "_ZN3twn20TownPlayerActionUtil15setupDoorObjectEv"},
  {"maplink",    "_ZN3cmn12BasicMapLink18townPlayerMoveLinkEv"},
  {"linkcheck",  "_ZN3cmn12BasicMapLink19checkTownChangeLinkEi"},
  {"travel",     "_ZN3twn21TownCommandTravelDoor6isExecEv"},
  {"exitidx",    "_ZN3twn16TownStageManager12getExitIndexEv"},
  {"sysmsg",     "_ZN3twn16TownWindowSystem17openSystemMessageEii", true},
  {"keytype",    "_ZN3twn20TownPlayerActionUtil14getDoorKeyTypeEi", true},
  {"havekey",    "_ZN3twn20TownPlayerActionUtil14getHaveKeyTypeEv"},
  {"evdoor",     "_ZN3twn20TownPlayerActionInfo16getEventDoorTypeEi", true},
  {"doortype",   "_ZN3twn20TownPlayerActionUtil11getDoorTypeEi", true},
  {"talkmsg",    "_ZN3twn16TownWindowSystem11openMessageEii", true},
};
struct FnHook { bool args = false; uintptr_t addr = 0; uint32_t orig[2] = {0, 0}, jmp[2] = {0, 0}; const char* name = nullptr; int64_t last = INT64_MIN; };
static const int kMaxFnHooks = 24;
static FnHook s_fnHooks[kMaxFnHooks];
static int s_fnHookCount = 0, s_fnFrame = 0;
static void FnPatch(FnHook& h, const uint32_t* w) { kuKernelCpuUnrestrictedMemcpy((void*)h.addr, w, 8); kuKernelFlushCaches((void*)h.addr, 8); }
template <int N> static uint32_t FnThunk(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
  FnHook& h = s_fnHooks[N];
  FnPatch(h, h.orig);
  uint32_t r = reinterpret_cast<uint32_t (*)(uint32_t, uint32_t, uint32_t, uint32_t)>(h.addr)(a, b, c, d);
  FnPatch(h, h.jmp);
  int64_t key = ((int64_t)r << 32) ^ (h.args ? (int64_t)(a * 31u + b * 17u) : 0);       // log when the result or the arguments change (void functions: arguments)
  if (key != h.last) { h.last = key; l_info("FNTRACE f%d %s(%x,%x,%x,%x) -> %d", s_fnFrame, h.name, a, b, c, d, (int)r); }
  return r;
}
typedef uint32_t (*FnThunkPtr)(uint32_t, uint32_t, uint32_t, uint32_t);
static const FnThunkPtr kFnThunks[kMaxFnHooks] = { FnThunk<0>, FnThunk<1>, FnThunk<2>, FnThunk<3>, FnThunk<4>, FnThunk<5>, FnThunk<6>, FnThunk<7>,
                                                   FnThunk<8>, FnThunk<9>, FnThunk<10>, FnThunk<11>, FnThunk<12>, FnThunk<13>, FnThunk<14>, FnThunk<15>,
                                                   FnThunk<16>, FnThunk<17>, FnThunk<18>, FnThunk<19>, FnThunk<20>, FnThunk<21>, FnThunk<22>, FnThunk<23> };
static void FnTraceInstall(const std::string& list) {
  static bool done = false; if (done) return; done = true;
  for (const FnAlias& al : kFnAlias) {
    if (list != "all" && (std::string(",") + list + ",").find(std::string(",") + al.alias + ",") == std::string::npos) continue;
    uintptr_t a = loader_symbol("dq6core", al.sym);
    if (!a || (a & 1) || s_fnHookCount >= kMaxFnHooks) { l_warn("fntrace: cannot hook %s (%p)", al.alias, (void*)a); continue; }
    FnHook& h = s_fnHooks[s_fnHookCount];
    h.addr = a; h.name = al.alias; h.args = al.args; memcpy(h.orig, (void*)a, 8);
    h.jmp[0] = 0xe51ff004u; h.jmp[1] = (uint32_t)(uintptr_t)kFnThunks[s_fnHookCount];     // ldr pc, [pc, #-4]
    FnPatch(h, h.jmp);
    l_info("fntrace: hooked %s at %p (orig %08x %08x)", al.alias, (void*)a, h.orig[0], h.orig[1]);
    s_fnHookCount++;
  }
}

class DevDriver : public Component {
public:
  bool patched = false, applied = false; int sinceScene = 0; std::string lastScene; int tick = 0, sepiaWait = 0;
  void Update() override {
    if (!MainLoop::s_ready) return;
#ifdef DQVI_DEV_TOOLS
    if (Cfg::GetInt("scripttrace", 0)) ScriptTraceInstall();
    if (Cfg::Has("fntrace")) { FnTraceInstall(Cfg::Get("fntrace", "")); s_fnFrame++; }
#endif
    if (Cfg::Has("inputmode") && (tick++ % 30) == 0) TouchPad::SetInputMode(Cfg::GetInt("inputmode", 0));     // force the DQ6 pad input mode (1 gourd, 3 submarine, 5 pegasus-ex show the Extra Button): test of the L+Triangle mapping
    if (Cfg::GetInt("fldsepia", 0) && NativeManager::s_sceneName != "(title)" && NativeManager::s_sceneName.find("e02din1") == std::string::npos && ++sepiaWait == 90) {   // test of the fld_*_sepia shaders: what the native's fld_color command does in flashback scenes
      NativeManager::m_fld.calculateExecSepia(); l_info("cheat: fldsepia applied to %s", NativeManager::s_sceneName.c_str());
    }
    if (Cfg::GetInt("noencount", 0) && !patched) { patched = true; PatchNoEncounter(); }
    if (Cfg::GetInt("nodamage", 0) && (tick++ % 30) == 0) {
      auto f = reinterpret_cast<void (*)(bool)>(loader_symbol("dq6core", "_ZN6status18PartyStatusUtility17setNoDamageEnableEb"));
      if (f) f(true);
    }
    if (!applied) {
      const std::string& sc = NativeManager::s_sceneName;
      if (sc != lastScene) { lastScene = sc; sinceScene = 0; }
      bool title = sc == "(title)" || sc.find("ev17/out") != std::string::npos;
      if (!title && ++sinceScene >= 75) {
        applied = true;
        int gold = Cfg::GetInt("gold", -1), hp = Cfg::GetInt("party_hp", 0), mp = Cfg::GetInt("party_mp", 0);
        // DQ6 DebugSetValue (decompiled): 3 = BasePartyStatus::setGold(param_3); 0x11/0x12 = setHpMaxOrg/setMpMaxOrg(param_2) of PartyStatus::getPlayerStatus(param_3), skipped for slots whose state byte (+0xf5) is not 1, 2 or 5.
        if (gold >= 0) { NativeCall::DebugSetValue(3, 0, (unsigned)gold); l_info("cheat: gold=%d", gold); }
        for (int p = 0; p < 8; p++) {
          if (hp > 0) NativeCall::DebugSetValue(0x11, (unsigned)hp, (unsigned)p);
          if (mp > 0) NativeCall::DebugSetValue(0x12, (unsigned)mp, (unsigned)p);
        }
        if (hp > 0 || mp > 0) l_info("cheat: party_hp=%d party_mp=%d (all 8 slots)", hp, mp);
      }
    }
  }
};
}  // namespace

namespace DevCheats {
void Create() {
  bool any = Cfg::GetInt("scripttrace", 0) || Cfg::Has("fntrace") || Cfg::Has("fldsepia") || Cfg::Has("inputmode") || Cfg::GetInt("nodamage", 0) || Cfg::GetInt("noencount", 0) || Cfg::Has("gold") || Cfg::Has("party_hp") || Cfg::Has("party_mp");
  if (any) {
    GameObject* g = new GameObject("DevCheats");
    g->AddComponent<DevDriver>();
    Object::DontDestroyOnLoad(g);
    l_info("DevCheats: nodamage=%d noencount=%d gold=%s party_hp=%s party_mp=%s", Cfg::GetInt("nodamage", 0), Cfg::GetInt("noencount", 0), Cfg::Get("gold", "-").c_str(),
           Cfg::Get("party_hp", "-").c_str(), Cfg::Get("party_mp", "-").c_str());
  }
  if (Cfg::Has("warp") && !Cfg::Get("warp").empty()) WarpTest::CreateFromCfg();
}
}  // namespace DevCheats
