// game/SlimeCurling.cpp -- OWNER: UI package.  See SlimeCurling.hpp.
#include "game/SlimeCurling.hpp"
#include <cmath>
#include "game/Global.hpp"
#include "game/MainLoop.hpp"
#include "game/SceneCamera.hpp"
#include "game/TouchPad.hpp"
#include "pack/dqvi_pack.h"
#include "utils/logger.h"

namespace {
// ---- SlimeCurling__ConvertPosition
class SlimeCurling__ConvertPosition : public SlimeCurling__Behaviour {
public:
  static SlimeCurling__Behaviour* Create(SlimeCurlingPort* curling) { return SlimeCurling__Behaviour::Create__internal<SlimeCurling__ConvertPosition>(curling); }
  void Awake() override {
    SlimeCurling__Behaviour::Awake();
    gameObject->SetActive(false);
  }
  void NoticeReceive(MenuPort::Param prm) override {
    Vector3 zero = Vector3::zero;
    zero.Set(prm.GetFloat(0), prm.GetFloat(1), prm.GetFloat(2));
    zero = MainLoop::m_camera->WorldToViewportPoint(zero);
    zero.Set(zero.x * LCD_WIDTH, (0.5f - zero.y) * LCD_HEIGHT, 0.f);
    if (zero.x != xyz.x || zero.y != xyz.y || zero.z != xyz.z) {      // C# Vector3 !=
      xyz = zero;
      port->Send((short)zero.x, (short)zero.y);
    }
  }
private:
  static inline Vector3 xyz = Vector3::zero;
};

// ---- SlimeCurling__TouchPanel
class SlimeCurling__TouchPanel : public SlimeCurling__Behaviour {
public:
  static SlimeCurling__Behaviour* Create(SlimeCurlingPort* curling) { return SlimeCurling__Behaviour::Create__internal<SlimeCurling__TouchPanel>(curling); }

  void Awake() override {
    SlimeCurling__Behaviour::Awake();
    // virtual stylus cursor (two bars), a child of the DSSA camera so it follows the camera; layer 11 = that camera's culling mask
    static const uint8_t px[16] = { 255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255 };
    Texture2D* white = Texture2D::FromPack("padfocus_white", 2, 2, DQVI_TF_RGBA8888, 1, 0, 4, px);
    for (int i = 0; i < 2; i++) {
      GameObject* q = GameObject::CreatePrimitive(PrimitiveType::Quad);
      q->name = "SlimeCurlingPadCursor"; q->layer = 11;
      Material* m = new Material(Shader::Find("Custom/Picture"));
      m->mainTexture = white; m->color = Color(1.f, 0.85f, 0.1f, 1.f);
      q->renderer()->setMaterial(m);
      q->transform->SetParent(SceneCamera::s_DSSAOrthoCamera->transform());
      q->renderer()->enabled = false;
      m_bar[i] = q; m_mat[i] = m;
    }
    vx = LCD_WIDTH * 0.5f; vy = 0.f;
  }

  void OnDestroy() override {
    for (int i = 0; i < 2; i++) if (m_bar[i]) { Object::Destroy(m_bar[i]); m_bar[i] = nullptr; }
  }

  void Update() override {
    Vector3 zero = Vector3::zero;
    if ((Global::Flag & 0x10000) == 0) {
      bool flag;
      Camera* cam = SceneCamera::s_DSSAOrthoCamera;
      if ((flag = Input::touchCount != 0)) {
        zero.x = Input::touches[0].position.x;
        zero.y = Input::touches[0].position.y;
        m_padActive = false;
      }
      zero = ScreenToViewportPoint(cam, zero);
      X = (int)(zero.x * LCD_WIDTH);
      Y = (int)((0.5f - zero.y) * LCD_HEIGHT);
      if (!flag) PadStylus(flag);                                    // physical buttons: virtual stylus (X, Y, flag replaced)
      port->Send((short)X, (short)Y, (short)(flag ? 1 : 0));
      ShowCursor(cam);
    }
  }

  void NoticeReceive(MenuPort::Param prm) override {
    gameObject->SetActive(prm[0] != 0);
    if (prm[0] == 0) for (int i = 0; i < 2; i++) if (m_bar[i]) m_bar[i]->renderer()->enabled = false;
  }

private:
  GameObject* m_bar[2] = { nullptr, nullptr }; Material* m_mat[2] = { nullptr, nullptr };
  float vx = 0, vy = 0; int m_hold = 0; bool m_padActive = false;

  static Vector3 ScreenToViewportPoint(Camera* cam, Vector3 p) {      // C# Camera.ScreenToViewportPoint
    Rect pr = cam->pixelRect();
    return Vector3((p.x - pr.x) / pr.width, (p.y - pr.y) / pr.height, p.z);
  }

  // d-pad / left stick (8-way, digital) move the stylus, L = slow, R = fast; Cross held = stylus down.  Overrides X / Y / flag while the pad is used.
  void PadStylus(bool& touching) {
    int h = TouchPad::m_press;
    int dx = ((h & 8) ? 1 : 0) - ((h & 4) ? 1 : 0), dy = ((h & 2) ? 1 : 0) - ((h & 1) ? 1 : 0);      // +y = down the LCD (Y grows downwards)
    bool down = (h & 0x200) != 0;
    if (dx || dy) { if (m_hold < 40) m_hold++; } else m_hold = 0;
    if (dx || dy || down) m_padActive = true;
    if (!m_padActive) return;
    float speed = 2.5f + (float)(m_hold < 24 ? m_hold : 24) * 0.2f;
    if (h & 0x10) speed *= 0.3f;
    if (h & 0x20) speed *= 2.f;
    if (dx && dy) speed *= 0.7071f;
    vx += (float)dx * speed;
    vy += (float)dy * speed;
    vx = std::fmin(std::fmax(vx, 0.f), LCD_WIDTH - 1.f);
    vy = std::fmin(std::fmax(vy, -LCD_HEIGHT * 0.5f), LCD_HEIGHT * 0.5f - 1.f);
    X = (int)vx; Y = (int)vy;
    touching = down;
  }

  void ShowCursor(Camera* cam) {
    bool on = m_padActive && m_bar[0];
    for (int i = 0; i < 2; i++) if (m_bar[i]) m_bar[i]->renderer()->enabled = on;
    if (!on) return;
    float ux = 2.f * cam->orthographicSize * cam->aspect() / LCD_WIDTH, uy = 2.f * cam->orthographicSize / LCD_HEIGHT;      // LCD px -> camera-local units
    float lx = ((float)X / LCD_WIDTH - 0.5f) * 2.f * cam->orthographicSize * cam->aspect(), ly = -((float)Y / LCD_HEIGHT) * 2.f * cam->orthographicSize;
    bool down = (TouchPad::m_press & 0x200) != 0;
    float len = down ? 7.f : 11.f, th = 2.f;
    m_bar[0]->transform->localScale = Vector3(len * 2.f * ux, th * uy, 1.f);
    m_bar[1]->transform->localScale = Vector3(th * ux, len * 2.f * uy, 1.f);
    for (int i = 0; i < 2; i++) {
      m_bar[i]->transform->localPosition = Vector3(lx, ly, 10.f);
      m_mat[i]->color = down ? Color(1.f, 0.2f, 0.1f, 1.f) : Color(1.f, 0.85f, 0.1f, 1.f);
    }
  }
};
}  // namespace

// ---- SlimeCurling__Behaviour
void SlimeCurling__Behaviour::Awake() {
  LCD_WIDTH = 256.f;
  LCD_HEIGHT = LCD_WIDTH / SceneCamera::s_DSSAOrthoCamera->aspect();
}

// ---- SlimeCurlingPort
SlimeCurlingPort::SlimeCurlingPort(short port, int type) : MenuPort(port) {
  this->port = port;
  this->type = type;
  switch (type) {
    case 0: behaviour = SlimeCurling__TouchPanel::Create(this); break;
    case 1: behaviour = SlimeCurling__ConvertPosition::Create(this); break;
  }
  if (!behaviour) l_error("SlimeCurlingPort: unknown type %d", type);
}

void SlimeCurlingPort::NoticeReceive(Param prm) {
  if (behaviour) behaviour->NoticeReceive(prm);
}

void SlimeCurlingPort::Close() {
  if (behaviour) Object::DestroyImmediate(behaviour->gameObject);
  behaviour = nullptr;
}

MenuPort* dqvi_CreateSlimeCurlingPort(short port, short type) { return new SlimeCurlingPort(port, type); }
