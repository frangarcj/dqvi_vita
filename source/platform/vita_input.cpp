#include "platform/vita_input.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <psp2/ctrl.h>
#include <psp2/touch.h>

#include "config.h"
#include "miniunity.hpp"
#include "pack/dqvi_pack.h"
#include "platform/cfg.hpp"
#include "game/Layout.hpp"
#include "game/TouchPad.hpp"
#include "game/UiCameras.hpp"
#include "utils/logger.h"

using namespace miniunity;
const char* DqvCurrentScene();
bool DqvPortOpen(int type);                    // game/NativeManager.cpp: a MenuPort of this screen id is open (script `syncport`)                 // game/NativeManager.cpp: last map loaded by the native side (script `sync`)
bool DqvHeroPos(float* x, float* z);           // game/NativeManager.cpp: last position the native sent for chara slot 0 (script `goto`)

/*
 * Input script (headless emulator runs: Vita3K key injection does not reach the guest).  File: ux0:data/dqvi/input_script<slot>.txt (read when it exists).
 * One event per line, `#` comments.  <frame> = number of rendered frames so far (frame 0 = first Poll).  Buttons: up down left right l r cross circle triangle
 * square start select r3.  Touch coordinates are UI-PANEL pixels (408x544, origin bottom-left; in landscape the panel offset is added), so portrait scripts keep working.
 *     <F> down  <btn> [<btn>...]        hold buttons from frame F      <F> up <btn>...          release them
 *     <F> tap   <btn>[,<btn>] [n=2]     press for n frames              <F>-<T>/<P> tap <btn>    repeat every P frames from F to T
 *     <F> touch <x> <y> [n=3]           finger down at (x,y) for n frames and lift (a tap)      <F>-<T>/<P> touch <x> <y> [n]
 *     <F> drag  <x0> <y0> <x1> <y1> [n=10]   finger swipe             <F> stick <lx> <ly> [<rx> <ry>]   analog sticks 0..255 (128 = centre)
 *     <F> sync  <text> [tap <btn> <period>]                   hold the script until NativeManager's last loaded map path contains <text>; later events are then relative to that moment
 *     <F> log   <text>                  write a marker line to the log   <F> quit                  Application.Quit() (clean end of a headless run)
 *     <F> syncport <screen id> [tap <btn> <period>]           hold the script until a MenuPort with that screen id is open (log line `MenuPort: open port N category C type T`); events after it are relative to that moment
 *     <F> goto  <x> <z> [tol=1.5] [timeout=900] [tap_every=0] [button=cross]   closed loop: steer the hero (d-pad bits only) to world (x,z) of the native's chara slot 0 position (see `heropos=1` / `scenelog=N`
 *                                     in the log), tapping Cross every `cross_every` frames (dialogues). The pad->world mapping is measured by a short up/down/right/left probe on the first goto of each
 *                                     map. The script holds until the target is reached or `timeout` frames passed; later events are then relative to that moment (like `sync`).
 */
namespace vita_input {

static State g_state;
static unsigned g_prevButtons;
static bool g_swapConfirm;
static bool g_preGame = true;
static float g_injX, g_injY; static int g_injFrames = 0;
static int g_synthTap = 0;              // frames left of a synthesised centre tap (pre-game face button)

// touch state machine (06 §2)
static bool g_active;            // a finger is "down" from the game's point of view
static bool g_pendingEnd;        // tap shorter than a frame: Ended is emitted next frame
static Vector2 g_pos, g_prevPos, g_beganPos;
static float g_moved;
struct Sample { bool down; float x, y; };

// ------------------------------------------------------------------------------------------------ script
enum ActType { A_BTN_ON, A_BTN_OFF, A_TOUCH, A_TOUCH_UP, A_STICK, A_LOG, A_QUIT, A_SYNC, A_GOTO, A_SYNCPORT };
struct Act { int frame; ActType type; unsigned mask; float x, y; int a, b; std::string text; };
static std::vector<Act> g_script;
static size_t g_scriptNext;
static int g_scriptBase;                       // `sync`: events after it are relative to the frame the condition became true
static bool g_scriptWait;
static unsigned g_sButtons;                    // buttons held by the script
static bool g_sTouchDown; static float g_sX, g_sY;
static int g_sLx = 128, g_sLy = 128, g_sRx = 128, g_sRy = 128;

static unsigned ButtonByName(const std::string& n) {
  static const struct { const char* n; unsigned b; } t[] = {
    {"up", SCE_CTRL_UP}, {"down", SCE_CTRL_DOWN}, {"left", SCE_CTRL_LEFT}, {"right", SCE_CTRL_RIGHT}, {"l", SCE_CTRL_LTRIGGER}, {"r", SCE_CTRL_RTRIGGER},
    {"cross", SCE_CTRL_CROSS}, {"circle", SCE_CTRL_CIRCLE}, {"triangle", SCE_CTRL_TRIANGLE}, {"square", SCE_CTRL_SQUARE}, {"start", SCE_CTRL_START},
    {"select", SCE_CTRL_SELECT}, {"r3", SCE_CTRL_R3}, {"l3", SCE_CTRL_L3},
  };
  for (auto& e : t) if (n == e.n) return e.b;
  return 0;
}
static unsigned ParseButtons(const std::string& s) {      // "cross,circle"
  unsigned m = 0; size_t p = 0;
  while (p < s.size()) { size_t q = s.find(',', p); if (q == std::string::npos) q = s.size(); m |= ButtonByName(s.substr(p, q - p)); p = q + 1; }
  return m;
}
static void Add(int f, ActType t, unsigned mask = 0, float x = 0, float y = 0, int a = 0, int b = 0, const char* text = "") { g_script.push_back({f, t, mask, x, y, a, b, text}); }

static float ScriptPanelX0() { return UiCameras::BootPhase() ? (Layout::SurfaceW() - Layout::UiW()) * 0.5f : Layout::UiPixelX0(); }

static void LoadScript() {
  char path[256];
  snprintf(path, sizeof(path), "%sinput_script%s.txt", DATA_PATH, DQVIN_SLOT_STR);
  FILE* f = fopen(path, "r");
  if (!f) return;
  char line[512]; int lineNo = 0;
  while (fgets(line, sizeof(line), f)) {
    lineNo++;
    char* h = strchr(line, '#'); if (h) *h = 0;
    std::vector<std::string> w; char* sv = nullptr;
    for (char* tk = strtok_r(line, " \t\r\n", &sv); tk; tk = strtok_r(nullptr, " \t\r\n", &sv)) w.push_back(tk);
    if (w.size() < 2) continue;
    int f0 = 0, f1 = 0, per = 0;
    const std::string& fs = w[0];
    if (sscanf(fs.c_str(), "%d-%d/%d", &f0, &f1, &per) == 3) {}
    else { f0 = f1 = atoi(fs.c_str()); per = 1; }
    if (per < 1) per = 1;
    const std::string& cmd = w[1];
    for (int fr = f0; fr <= f1; fr += per) {
      if (cmd == "down" || cmd == "up") {
        for (size_t i = 2; i < w.size(); i++) Add(fr, cmd == "down" ? A_BTN_ON : A_BTN_OFF, ParseButtons(w[i]));
      } else if (cmd == "tap" && w.size() >= 3) {
        unsigned m = ParseButtons(w[2]); int n = w.size() > 3 ? atoi(w[3].c_str()) : 2;
        Add(fr, A_BTN_ON, m); Add(fr + std::max(n, 1), A_BTN_OFF, m);
      } else if (cmd == "touch" && w.size() >= 4) {
        float x = (float)atof(w[2].c_str()), y = (float)atof(w[3].c_str()); int n = w.size() > 4 ? atoi(w[4].c_str()) : 3;
        Add(fr, A_TOUCH, 0, x, y); Add(fr + std::max(n, 1), A_TOUCH_UP);
      } else if (cmd == "drag" && w.size() >= 6) {
        float x0 = (float)atof(w[2].c_str()), y0 = (float)atof(w[3].c_str()), x1 = (float)atof(w[4].c_str()), y1 = (float)atof(w[5].c_str());
        int n = w.size() > 6 ? atoi(w[6].c_str()) : 10; n = std::max(n, 2);
        for (int i = 0; i < n; i++) Add(fr + i, A_TOUCH, 0, x0 + (x1 - x0) * i / (n - 1), y0 + (y1 - y0) * i / (n - 1));
        Add(fr + n, A_TOUCH_UP);
      } else if (cmd == "stick" && w.size() >= 4) {
        Add(fr, A_STICK, 0, 0, 0, atoi(w[2].c_str()) | (atoi(w[3].c_str()) << 8), w.size() >= 6 ? (atoi(w[4].c_str()) | (atoi(w[5].c_str()) << 8)) : (128 | (128 << 8)));
      } else if (cmd == "log") {
        std::string t; for (size_t i = 2; i < w.size(); i++) { if (i > 2) t += ' '; t += w[i]; }
        Add(fr, A_LOG, 0, 0, 0, 0, 0, t.c_str());
      } else if (cmd == "sync" && w.size() >= 3) {
        unsigned m = 0; int per = 0;                                      // optional: `sync <text> tap <btn> <period>` taps while waiting
        if (w.size() >= 6 && w[3] == "tap") { m = ParseButtons(w[4]); per = atoi(w[5].c_str()); }
        Add(fr, A_SYNC, m, 0, 0, per, 0, w[2].c_str());
      } else if (cmd == "syncport" && w.size() >= 3) {
        unsigned m = 0; int per = 0;                                      // `<F> syncport <screen id> [tap <btn> <period>]`: hold until a MenuPort of that type is open (title menu = 74)
        if (w.size() >= 6 && w[3] == "tap") { m = ParseButtons(w[4]); per = atoi(w[5].c_str()); }
        Add(fr, A_SYNCPORT, m, 0, 0, per, atoi(w[2].c_str()), "");
      } else if (cmd == "goto" && w.size() >= 4) {
        float tol = w.size() > 4 ? (float)atof(w[4].c_str()) : 1.5f;
        Add(fr, A_GOTO, (unsigned)(tol * 100.f), (float)atof(w[2].c_str()), (float)atof(w[3].c_str()), w.size() > 5 ? atoi(w[5].c_str()) : 900, w.size() > 6 ? atoi(w[6].c_str()) : 0, w.size() > 7 ? w[7].c_str() : "");
      } else if (cmd == "quit") {
        Add(fr, A_QUIT);
      } else { l_warn("input script %s:%d: cannot parse '%s'", path, lineNo, cmd.c_str()); break; }
    }
  }
  fclose(f);
  std::stable_sort(g_script.begin(), g_script.end(), [](const Act& a, const Act& b) { return a.frame < b.frame; });
  l_success("input script %s: %u events, last at frame %d", path, (unsigned)g_script.size(), g_script.empty() ? 0 : g_script.back().frame);
}

// ---- closed-loop walking (`goto`)
struct Steer { bool on = false; float tx = 0, tz = 0, tol = 1.5f; int deadline = 0, crossEvery = 0, start = 0, phase = 0, phaseStart = 0, lastProgress = 0; float p0x = 0, p0z = 0, bx = 0, bz = 0; int lastU = 0, lastR = 0, avoidU = 9, avoidR = 9, avoidUntil = 0; unsigned buttons = 0; unsigned tapBtn = SCE_CTRL_CROSS; };
static Steer g_st;
static float g_ux = 0, g_uz = 1, g_rx = 1, g_rz = 0;          // world displacement per probe for Up and Right (calibrated)
static std::string g_calScene;
static unsigned g_steerButtons;
static const int kProbe = 12;

// NOTE: keep %s arguments before any double in these logs: Vita3K's vsnprintf mis-reads a %s that follows several doubles (crashed the emulator).
static void SteerStep(int frame) {
  g_steerButtons = 0;
  if (!g_st.on) return;
  float x, z;
  if (!::DqvHeroPos(&x, &z)) { if (frame > g_st.deadline) { g_st.on = false; l_info("GOTO f%d: no hero position (timeout)", frame); } return; }
  std::string scene = ::DqvCurrentScene();
  if (g_st.phase == 0) {                                          // decide whether a calibration probe is needed on this map
    if (g_calScene == scene) g_st.phase = 10; else { g_st.phase = 1; g_st.phaseStart = frame; g_st.p0x = x; g_st.p0z = z; }
  }
  if (g_st.phase >= 1 && g_st.phase <= 4) {                       // probe: up, down, right, left for kProbe frames each; hero positions lag by a frame
    static const unsigned dirs[4] = { SCE_CTRL_UP, SCE_CTRL_DOWN, SCE_CTRL_RIGHT, SCE_CTRL_LEFT };
    static float dx[4], dz[4];
    int i = g_st.phase - 1;
    g_steerButtons = dirs[i];
    if (frame - g_st.phaseStart >= kProbe) {
      dx[i] = x - g_st.p0x; dz[i] = z - g_st.p0z;
      g_st.phase++; g_st.phaseStart = frame; g_st.p0x = x; g_st.p0z = z;
      if (g_st.phase == 5) {
        g_ux = (dx[0] - dx[1]) * 0.5f; g_uz = (dz[0] - dz[1]) * 0.5f; g_rx = (dx[2] - dx[3]) * 0.5f; g_rz = (dz[2] - dz[3]) * 0.5f;
        l_info("GOTO f%d: calibrated on %s: Up = (%.2f, %.2f) Right = (%.2f, %.2f) world units per %d frames (raw up %.2f,%.2f down %.2f,%.2f right %.2f,%.2f left %.2f,%.2f)", frame, scene.c_str(), g_ux, g_uz, g_rx, g_rz, kProbe,
               dx[0], dz[0], dx[1], dz[1], dx[2], dz[2], dx[3], dz[3]);
        if (std::fabs(g_ux) + std::fabs(g_uz) < 0.05f || std::fabs(g_rx) + std::fabs(g_rz) < 0.05f) { l_warn("GOTO: probe barely moved the hero (blocked? cutscene?): keeping the DQ6 defaults (Up = +z, Right = +x) and probing again at the next goto"); g_ux = 0; g_uz = 1; g_rx = 1; g_rz = 0; g_st.phase = 10; g_st.lastProgress = frame; g_st.bx = x; g_st.bz = z; g_calScene.clear(); return; }
        g_calScene = scene; g_st.phase = 10; g_st.lastProgress = frame; g_st.bx = x; g_st.bz = z;
      }
    }
    if (frame > g_st.deadline) { g_st.on = false; l_info("GOTO f%d: timeout during the probe", frame); g_steerButtons = 0; }
    return;
  }
  float dxw = g_st.tx - x, dzw = g_st.tz - z, dist = std::sqrt(dxw * dxw + dzw * dzw);
  if (dist < g_st.tol) { g_st.on = false; l_info("GOTO f%d: %s reached (%.2f, %.2f) wanted (%.2f, %.2f)", frame, scene.c_str(), x, z, g_st.tx, g_st.tz); return; }
  if (frame > g_st.deadline) { g_st.on = false; l_info("GOTO f%d: %s TIMEOUT at (%.2f, %.2f) wanted (%.2f, %.2f) dist %.2f", frame, scene.c_str(), x, z, g_st.tx, g_st.tz, dist); return; }
  float ul = std::sqrt(g_ux * g_ux + g_uz * g_uz), rl = std::sqrt(g_rx * g_rx + g_rz * g_rz);
  float best = -2.f; int bu = 0, br = 0;
  if (frame - g_st.lastProgress > 40 && frame >= g_st.avoidUntil && (g_st.lastU || g_st.lastR)) {      // stuck against a corner: for 30 frames do not repeat the direction that got us here
    g_st.avoidU = g_st.lastU; g_st.avoidR = g_st.lastR; g_st.avoidUntil = frame + 30; g_st.lastProgress = frame - 30;
  }
  for (int u = -1; u <= 1; u++) for (int r = -1; r <= 1; r++) {
    if (!u && !r) continue;
    if (frame < g_st.avoidUntil && u == g_st.avoidU && r == g_st.avoidR) continue;
    float vx = u * g_ux / ul + r * g_rx / rl, vz = u * g_uz / ul + r * g_rz / rl, vl = std::sqrt(vx * vx + vz * vz);
    float c = (vx * dxw + vz * dzw) / (vl * dist);
    if (c > best) { best = c; bu = u; br = r; }
  }
  g_st.lastU = bu; g_st.lastR = br;
  g_steerButtons = (bu > 0 ? SCE_CTRL_UP : bu < 0 ? SCE_CTRL_DOWN : 0) | (br > 0 ? SCE_CTRL_RIGHT : br < 0 ? SCE_CTRL_LEFT : 0);
  if (g_st.crossEvery > 0 && frame % g_st.crossEvery < 2) g_steerButtons |= g_st.tapBtn;
  float mv = std::sqrt((x - g_st.bx) * (x - g_st.bx) + (z - g_st.bz) * (z - g_st.bz));
  if (mv > 0.5f) { g_st.bx = x; g_st.bz = z; g_st.lastProgress = frame; }
  if (frame % 60 == 0) l_info("GOTO f%d:%s pos (%.2f, %.2f) -> (%.2f, %.2f) dist %.2f dir u%d r%d", frame, frame - g_st.lastProgress > 90 ? " STUCK" : "", x, z, g_st.tx, g_st.tz, dist, bu, br);
}

static void RunScript(int frame) {
  while (g_scriptNext < g_script.size() && g_script[g_scriptNext].frame + g_scriptBase <= frame) {
    const Act& a = g_script[g_scriptNext];
    if (a.type == A_SYNC) {                    // `<F> sync <map substring>`: hold the script until the native side loaded a map whose path contains the text
      bool hit = false;                                   // `sync a|b|c`: any of the substrings
      { size_t st = 0; const std::string& t = a.text; while (st <= t.size() && !hit) { size_t e = t.find('|', st); if (e == std::string::npos) e = t.size(); if (e > st && strstr(::DqvCurrentScene(), t.substr(st, e - st).c_str())) hit = true; st = e + 1; } }
      if (hit) { g_scriptBase = frame - a.frame; g_scriptWait = false; l_info("SCRIPT f%d: sync '%s' reached", frame, a.text.c_str()); g_scriptNext++; continue; }
      if (!g_scriptWait) { g_scriptWait = true; l_info("SCRIPT f%d: waiting for scene '%s'", frame, a.text.c_str()); }
      if (a.a > 0 && a.mask) { if (frame % a.a == 0) g_sButtons |= a.mask; else if (frame % a.a == 2) g_sButtons &= ~a.mask; }
      return;
    }
    if (a.type == A_SYNCPORT) {                 // `<F> syncport <screen id>`: hold the script until a MenuPort of that screen id is open; the next events are relative to that moment
      if (::DqvPortOpen(a.b)) { g_scriptBase = frame - a.frame; g_scriptWait = false; l_info("SCRIPT f%d: syncport %d reached", frame, a.b); g_scriptNext++; continue; }
      if (!g_scriptWait) { g_scriptWait = true; l_info("SCRIPT f%d: waiting for MenuPort type %d", frame, a.b); }
      if (a.a > 0 && a.mask) { if (frame % a.a == 0) g_sButtons |= a.mask; else if (frame % a.a == 2) g_sButtons &= ~a.mask; }
      return;
    }
    if (a.type == A_GOTO) {                     // `<F> goto <x> <z> [tol] [timeout] [cross_every]`: hold the script until the hero is within tol of (x,z) or the timeout passed
      static int s_startedFor = -1;
      if (s_startedFor != (int)g_scriptNext) {
        s_startedFor = (int)g_scriptNext;
        g_st = Steer(); g_st.on = true; g_st.tx = a.x; g_st.tz = a.y; g_st.tol = (float)a.mask / 100.f; g_st.deadline = frame + a.a; g_st.crossEvery = a.b; g_st.start = frame; if (!a.text.empty()) g_st.tapBtn = ButtonByName(a.text);
        float x = 0, z = 0; ::DqvHeroPos(&x, &z);
        l_info("GOTO f%d: %s start from (%.2f, %.2f) to (%.2f, %.2f) tol %.1f timeout %d cross_every %d", frame, ::DqvCurrentScene(), x, z, a.x, a.y, g_st.tol, a.a, a.b);
      }
      if (g_st.on) return;
      g_scriptBase = frame - a.frame; g_scriptNext++; s_startedFor = -1; continue;
    }
    g_scriptNext++;
    switch (a.type) {
      case A_BTN_ON: g_sButtons |= a.mask; break;
      case A_BTN_OFF: g_sButtons &= ~a.mask; break;
      case A_TOUCH: g_sTouchDown = true; g_sX = a.x + ScriptPanelX0(); g_sY = a.y; break;   // script x = UI-panel pixels; the panel is centred during the start flow, else at the right
      case A_TOUCH_UP: g_sTouchDown = false; break;
      case A_STICK: g_sLx = a.a & 0xFF; g_sLy = (a.a >> 8) & 0xFF; g_sRx = a.b & 0xFF; g_sRy = (a.b >> 8) & 0xFF; break;
      case A_LOG: l_info("SCRIPT f%d: %s", frame, a.text.c_str()); break;
      case A_QUIT: l_info("SCRIPT f%d: quit", frame); Application::Quit(); break;
      default: break;
    }
  }
}
bool ScriptActive() { return g_scriptNext < g_script.size() || g_sButtons || g_sTouchDown || g_st.on; }

// ------------------------------------------------------------------------------------------------ pointer cursor (Select)
static GameObject* g_cursor[2];
static void ShowCursor(bool on, float x, float y) {
  if (on && !g_cursor[0]) {
    GameObject* camGo = new GameObject("PointerCamera");
    Camera* cam = camGo->AddComponent<Camera>();
    cam->orthographic = true; cam->orthographicSize = Screen::height * 0.5f; cam->nearClipPlane = 0.3f; cam->farClipPlane = 1000.f;
    cam->clearFlags = CameraClearFlags::Depth; cam->depth = 1000.f; cam->cullingMask = 1 << 13;
    Object::DontDestroyOnLoad(camGo);
    static const uint8_t px[16] = { 255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255 };
    Texture2D* white = Texture2D::FromPack("pointer_white", 2, 2, DQVI_TF_RGBA8888, 1, 0, 4, px);   // 2x2 white: Custom/Picture = texture * tint (FrontFade is a clip-space shader)
    for (int i = 0; i < 2; i++) {
      GameObject* q = GameObject::CreatePrimitive(PrimitiveType::Quad);
      q->name = i ? "PointerDot" : "PointerRing";
      q->layer = 13;
      float s = i ? 9.f : 15.f;
      q->transform->localScale = Vector3(s, s, 1.f);
      Material* m = new Material(Shader::Find("Custom/Picture"));
      m->mainTexture = white;
      m->color = i ? Color(1.f, 0.9f, 0.1f, 0.95f) : Color(0.f, 0.f, 0.f, 0.9f);
      q->renderer()->setMaterial(m);
      Object::DontDestroyOnLoad(q);
      g_cursor[i] = q;
    }
  }
  for (int i = 0; i < 2; i++) {
    if (!g_cursor[i]) continue;
    g_cursor[i]->renderer()->enabled = on;
    g_cursor[i]->transform->localPosition = Vector3(x - Screen::width * 0.5f, y - Screen::height * 0.5f, 10.f + (i ? -1.f : 0.f));
  }
}

// ------------------------------------------------------------------------------------------------ init / physical input
void Init() {
  sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
  sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
  sceTouchEnableTouchForce(SCE_TOUCH_PORT_FRONT);
  g_swapConfirm = Cfg::Get("confirm") == "circle";
  g_state.pointerX = Layout::SurfaceW() * 0.5f; g_state.pointerY = Layout::SurfaceH() * 0.5f;
  LoadScript();
}
void SetPreGame(bool pre) { g_preGame = pre; }
void InjectTap(float x, float y, int holdFrames) { g_injX = x; g_injY = y; g_injFrames = holdFrames; }

bool TouchToLogical(int rawX, int rawY, float* lx, float* ly) {
  float sx = (float)(rawX / 2), sy = (float)(rawY / 2);           // display pixels (integer division: raw 1087 -> 543), origin top-left
  float x = (sx - Layout::ViewX0());
  float y = (float)(Layout::SurfaceH() - 1) - (sy - Layout::ViewY0());      // Unity origin bottom-left
  if (lx) *lx = x;
  if (ly) *ly = y;
  return x >= 0 && x < Layout::SurfaceW() && y >= 0 && y < Layout::SurfaceH();
}

// 8-way direction from a stick vector (deadzone 56/128, 22.5 degree sectors like c_padDirTable)
static int StickDirs(int dx, int dy /* dy: +down as on the hardware */) {
  if (dx * dx + dy * dy < 56 * 56) return 0;
  float a = std::atan2((float)-dy, (float)dx) * 57.29578f;      // 0 = right, 90 = up
  if (a < 0) a += 360.f;
  int sector = (int)((a + 22.5f) / 45.f) & 7;                    // 0 R, 1 UR, 2 U, 3 UL, 4 L, 5 DL, 6 D, 7 DR
  static const int table[8] = { PAD_R, PAD_U | PAD_R, PAD_U, PAD_U | PAD_L, PAD_L, PAD_D | PAD_L, PAD_D, PAD_D | PAD_R };
  return table[sector];
}

static int ButtonsToPad(unsigned b, int lx, int ly, int rx) {
  int held = 0;
  if (b & SCE_CTRL_UP) held |= PAD_U;
  if (b & SCE_CTRL_DOWN) held |= PAD_D;
  if (b & SCE_CTRL_LEFT) held |= PAD_L;
  if (b & SCE_CTRL_RIGHT) held |= PAD_R;
  held |= StickDirs(lx - 128, ly - 128);
  if (b & SCE_CTRL_LTRIGGER) held |= PAD_ROT_L;
  if (b & SCE_CTRL_RTRIGGER) held |= PAD_ROT_R;
  if ((b & SCE_CTRL_LTRIGGER) && (b & SCE_CTRL_RTRIGGER)) held |= PAD_ROT_RESET;
  if (b & SCE_CTRL_R3) held |= PAD_ROT_RESET;                     // reset camera to north
  int rxd = rx - 128;
  if (rxd > 56) held |= PAD_ROT_R; else if (rxd < -56) held |= PAD_ROT_L;
  if (b & SCE_CTRL_CROSS) held |= g_swapConfirm ? PAD_B : PAD_A;  // confirm, and in the field talk / check (TownPlayerEtc::resetOnFrame uses toggle & 0x200) (config confirm=circle swaps with Circle)
  if (b & SCE_CTRL_CIRCLE) held |= g_swapConfirm ? PAD_A : PAD_B; // 0x400: menus = cancel / back; field = party chat (TownCommandPartyTalk), NOT NPC talk (NPCs are talked to with the A bit = Cross)
  // DQ6 "Extra Button" (pad bit 0x2000 = TouchPad.PAD_START; native FieldCommandVehicle::isExec: dive/surface with the submarine, enter via the gourd,
  // pegasus-ex change). The on-screen button exists only in input modes 1 (gourd), 3 (submarine), 5 (pegasus-ex); L + Triangle = Extra there. Elsewhere L + Triangle is the command menu as before.
  int mode = TouchPad::GetInputMode();
  bool extraMode = mode == 1 || mode == 3 || mode == 5;
  if ((b & SCE_CTRL_TRIANGLE) && (b & SCE_CTRL_LTRIGGER) && extraMode) held |= TouchPad::PAD_START;
  else if (b & SCE_CTRL_TRIANGLE) held |= PAD_X;                  // command menu
  if (b & SCE_CTRL_SQUARE) held |= PAD_Y;                         // area map
  return held;
}

// Unity touch synthesis from this frame's samples (06 §2). Poll once per frame and latch: a down+up between two polls still yields Began / Ended.
static void FeedTouch(const Sample* smp, int n) {
  bool sawDown = false, downNow = false;
  Vector2 firstDown, last = g_pos;
  for (int s = 0; s < n; s++) {
    bool d = smp[s].down;
    if (d) {
      if (!sawDown && !g_active) firstDown = Vector2(smp[s].x, smp[s].y);
      sawDown = true; last = Vector2(smp[s].x, smp[s].y);
    }
    downNow = d;
  }
  g_state.tapToggle = 0;
  Input::touchCount = 0;
  Touch& t = Input::touches[0];
  float dt = Time::deltaTime;
  const float tapSlop = 8.f * (float)Layout::UiW() / 450.f;       // TouchPad.s_AnyThreshold = 8 UI units (450 units across the surface)
  if (g_pendingEnd) {                      // second half of a sub-frame tap
    g_pendingEnd = false; g_active = false;
    t.phase = TouchPhase::Ended; t.position = g_pos; t.deltaPosition = Vector2(); t.deltaTime = dt; t.tapCount = 1; Input::touchCount = 1;
    if (g_moved < tapSlop) g_state.tapToggle = PAD_ANY;
    return;
  }
  if (!g_active) {
    if (!sawDown) return;
    g_active = true; g_pos = firstDown; g_prevPos = firstDown; g_beganPos = firstDown; g_moved = 0;
    t.phase = TouchPhase::Began; t.position = g_pos; t.deltaPosition = Vector2(); t.deltaTime = dt; t.tapCount = 1; Input::touchCount = 1;
    if (!downNow) { g_pendingEnd = true; if (last.x != g_pos.x || last.y != g_pos.y) g_pos = last; }
    return;
  }
  // finger was down at the previous frame
  g_prevPos = g_pos;
  if (downNow) g_pos = last;
  Vector2 delta = g_pos - g_prevPos;
  g_moved = std::fmax(g_moved, (g_pos - g_beganPos).magnitude());
  t.position = g_pos; t.deltaPosition = delta; t.deltaTime = dt; t.tapCount = 1; Input::touchCount = 1;
  if (downNow) {
    t.phase = (delta.x != 0.f || delta.y != 0.f) ? TouchPhase::Moved : TouchPhase::Stationary;
  } else {
    t.phase = TouchPhase::Ended; g_active = false;
    if (g_moved < tapSlop) g_state.tapToggle = PAD_ANY;      // released without moving => native maps toggle 0x100 to A
  }
}

void Poll() {
  const int frame = g_state.frame++;
  RunScript(frame);

  // ---- buttons: hardware | script
  SceCtrlData pad; memset(&pad, 0, sizeof(pad)); pad.lx = pad.ly = pad.rx = pad.ry = 128;
  if (sceCtrlPeekBufferPositive(0, &pad, 1) <= 0) { pad.buttons = 0; pad.lx = pad.ly = pad.rx = pad.ry = 128; }
  {   // Latch presses that began and ended between two polls (a short tap during a slow frame: map load, 100+ ms hitch): OR the buttons of every sample newer than the previous poll.
    // The pulse lasts one frame, so the toggle (rising edge) the native expects is produced like for a normal tap.
    static uint64_t s_lastTs = 0; SceCtrlData buf[16];
    int n = sceCtrlPeekBufferPositive(0, buf, 16);
    unsigned acc = 0; uint64_t newest = s_lastTs;
    for (int i = 0; i < n; i++) if (buf[i].timeStamp > s_lastTs) { acc |= buf[i].buttons; if (buf[i].timeStamp > newest) newest = buf[i].timeStamp; }
    s_lastTs = newest;
    pad.buttons |= acc;
  }
  SteerStep(frame);
  unsigned b = pad.buttons | g_sButtons | g_steerButtons;
  int lx = pad.lx, ly = pad.ly, rx = pad.rx;
  if (g_sLx != 128 || g_sLy != 128) { lx = g_sLx; ly = g_sLy; }
  if (g_sRx != 128) rx = g_sRx;
  unsigned edge = b & ~g_prevButtons;
  g_prevButtons = b;
  g_state.escapeDown = (edge & SCE_CTRL_START) != 0;
  g_state.pointerToggle = (edge & SCE_CTRL_SELECT) != 0;
  if (g_state.pointerToggle) {
    g_state.pointerMode = !g_state.pointerMode;
    l_info("pointer cursor %s", g_state.pointerMode ? "ON" : "OFF");
    ShowCursor(g_state.pointerMode, g_state.pointerX, g_state.pointerY);
  }

  // ---- touch samples of this frame
  Sample smp[10]; int ns = 0;
  if (g_state.pointerMode) {
    float dx = (float)(lx - 128) / 128.f, dy = (float)(ly - 128) / 128.f;
    if (std::fabs(dx) < 0.15f) dx = 0.f;
    if (std::fabs(dy) < 0.15f) dy = 0.f;
    if (b & SCE_CTRL_LEFT) dx -= 0.6f;
    if (b & SCE_CTRL_RIGHT) dx += 0.6f;
    if (b & SCE_CTRL_UP) dy -= 0.6f;
    if (b & SCE_CTRL_DOWN) dy += 0.6f;
    g_state.pointerX = std::fmin(std::fmax(g_state.pointerX + dx * 9.f, 0.f), (float)Layout::SurfaceW() - 1.f);
    g_state.pointerY = std::fmin(std::fmax(g_state.pointerY - dy * 9.f, 0.f), (float)Layout::SurfaceH() - 1.f);   // stick down = screen down = smaller y (origin bottom-left)
    ShowCursor(true, g_state.pointerX, g_state.pointerY);
    smp[ns++] = { (b & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE)) != 0, g_state.pointerX, g_state.pointerY };
    g_state.held = 0;
  } else {
    g_state.held = ButtonsToPad(b, lx, ly, rx);
    // pre-game (logos, title): a face button taps the screen centre for two frames
    if (g_preGame && (edge & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_TRIANGLE | SCE_CTRL_SQUARE))) g_synthTap = 2;
    if (g_synthTap > 0) { g_synthTap--; smp[ns++] = { true, Layout::SurfaceW() * 0.5f, Layout::SurfaceH() * 0.5f }; g_state.held = 0; }
  }
  if (ns == 0 && g_injFrames > 0) { smp[ns++] = { true, g_injX, g_injY }; g_injFrames--; }
  if (ns == 0 && g_sTouchDown) smp[ns++] = { true, g_sX, g_sY };
  if (ns == 0) {
    // sceTouchRead returns every sample since the last call (up to N): a down+up between two frames is not lost
    SceTouchData td[8];
    int n = sceTouchRead(SCE_TOUCH_PORT_FRONT, td, 8);
    for (int s = 0; s < n && ns < 10; s++) {
      if (td[s].reportNum > 0) {
        float lxp, lyp;
        bool inside = TouchToLogical(td[s].report[0].x, td[s].report[0].y, &lxp, &lyp);
        if (inside || g_active) smp[ns++] = { true, lxp, lyp };         // a touch that Began in the pillars never starts a game touch
        else smp[ns++] = { false, 0, 0 };
      } else smp[ns++] = { false, 0, 0 };
    }
  } else {
    SceTouchData td[8]; sceTouchRead(SCE_TOUCH_PORT_FRONT, td, 8);       // drain
  }
  FeedTouch(smp, ns);
  Input::escapeDown = g_state.escapeDown;
  // debug trace (Debug builds only, via l_info): input changes, so a headless run documents what the script / pad produced
  static int s_lastHeld = -1, s_lastPhase = -1;
  if (g_state.held != s_lastHeld) { l_info("INPUT f%d: pad word %03x%s", frame, g_state.held, g_state.pointerMode ? " (pointer mode)" : ""); s_lastHeld = g_state.held; }
  int ph = Input::touchCount ? (int)Input::touches[0].phase : -1;
  if (ph != s_lastPhase && ph != (int)TouchPhase::Stationary) {
    if (ph >= 0) l_info("INPUT f%d: touch phase %d at (%.0f, %.0f)", frame, ph, Input::touches[0].position.x, Input::touches[0].position.y);
    s_lastPhase = ph;
  }
  if (g_state.escapeDown) l_info("INPUT f%d: Start (Escape)", frame);
}

const State& GetState() { return g_state; }

}  // namespace vita_input
