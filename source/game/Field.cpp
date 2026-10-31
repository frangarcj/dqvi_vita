// game/Field.cpp -- OWNER: WP5c.  Port of Field.cs (world map grid + symbols).  FieldSet() is the native libdq6core function (PowerVR half-texel bias chosen by the
// deviceInfo given to DevInit): it fills the 4000 UVs (4 per quad, 25 quads per row).
#include "game/Layout.hpp"
#include "native/field_patch.hpp"
#include "game/Field.hpp"

#include <algorithm>
#include <cmath>

#include "game/FieldSymbol.hpp"
#include "game/MainLoop.hpp"
#include "native/native_bridge.hpp"
#include "utils/logger.h"

Camera* Field::m_camera = nullptr;
Quaternion Field::m_objRot = Quaternion::Euler(90.f, 0.f, 0.f);
Color Field::m_color = Color::white;
float Field::m_uvAdjustBase = 0.f, Field::m_uvAdjust = 0.f;

namespace {
struct FloatingObject {
  Transform* m_transform; Vector3 m_scale;
  explicit FloatingObject(Transform* t) : m_transform(t), m_scale(t->localScale) {}
  void SetScale(float scale) { m_transform->localScale = m_scale * scale; }
};
struct MeshField {                                    // C# Field.MeshField
  GameObject* m_field = nullptr; Material* m_material = nullptr; Mesh* m_mesh = nullptr;
  MeshField(Texture2D* texture, const std::vector<Vector3>& vtx, const std::vector<Vector2>& uv, const std::vector<int>& tri, int pri = 0) {
    m_field = new GameObject("Field");
    m_field->layer = 9;
    m_field->transform->localScale = Vector3::one;
    m_mesh = m_field->AddComponent<MeshFilter>()->mesh();
    m_mesh->vertices = vtx;
    m_mesh->uv = uv;
    m_mesh->SetSubMeshCount(1);
    m_mesh->SetTriangles(tri, 0);
    m_mesh->MarkDynamic();                              // (C#: Optimize(); the UVs are rewritten by every SetIndexList)
    m_material = new Material(Shader::Find((pri <= 0) ? "Custom/Field" : "Custom/FieldSymbol"));
    m_material->mainTexture = texture;
    if (pri > 0) m_material->renderQueue = 2000 + pri;
    m_field->AddComponent<MeshRenderer>()->setMaterial(m_material);
  }
  void Release() {
    Object::Destroy(m_field->GetComponent<MeshRenderer>());
    Object::Destroy(m_material);
    Object::Destroy(m_mesh);
    Object::Destroy(m_field->GetComponent<MeshFilter>());
    Object::Destroy(m_field);
    m_material = nullptr; m_mesh = nullptr; m_field = nullptr;
  }
};
MeshField* m_meshField[2] = { nullptr, nullptr };
Texture2D* m_texture = nullptr;
Texture2D* m_symbolTexture = nullptr;
std::vector<Vector2> m_uv;
float m_orthoOriginalSize = 0.f;
const int c_symbolsMax = 21;
FieldSymbol* m_symbols[c_symbolsMax];
Material* m_symbolsMaterial = nullptr;
Vector2 m_cpos;
std::vector<FloatingObject> m_floating;
const int c_sizeH = 40;
bool LiveSym(int c) { return c >= 0 && c < c_symbolsMax && m_symbols[c] != nullptr; }
}  // namespace

// DQ6: Init(type): type & 0xF = world (texture Field/field<N>), bits 8-15 / 16-23 = render priority of mesh 0 / 1, bit 4 = a second mesh (opt & 1 selects it in SetIndexList).
int Field::m_type = 0;
void Field::Init(int type) {
  const int cols = NativeCall::FieldCols(NativeCall::g_fieldPatched);       // 25 (original) or 59 (landscape patch, native/field_patch.cpp)
  std::vector<Vector3> array(cols * c_sizeH * 4);
  std::vector<int> array2(cols * c_sizeH * 6);
  m_objRot.SetEulerAngles(Vector3(90.f, 0.f, 0.f));
  m_uv.assign(cols * c_sizeH * 4, Vector2());
  if (MainLoop::m_camera) MainLoop::m_camera->enabled = false;
  GameObject* camGo = new GameObject("FieldCamera");
  m_camera = camGo->AddComponent<Camera>();
  m_camera->orthographic = true;
  m_camera->rect = Layout::WorldRect();
  m_orthoOriginalSize = 128.f / Layout::Aspect(m_camera->aspect());
  if (Layout::Wide() && !NativeCall::g_fieldPatched)      // unpatched native FieldData::drawBlock sends 25 x 38 tiles (400 x 608 units): never show more than ~300 units across
    m_orthoOriginalSize = std::min(m_orthoOriginalSize, 150.f / m_camera->aspect());
  m_camera->orthographicSize = m_orthoOriginalSize;
  m_camera->cullingMask = 512;
  m_camera->nearClipPlane = 1.f;
  m_camera->farClipPlane = 950.f;
  m_camera->depth = 0.f;
  m_camera->clearFlags = CameraClearFlags::Depth;
  m_camera->transform()->Rotate(90.f, 0.f, 0.f);
  m_camera->gameObject->layer = 9;
  m_type = type & 0xF;
  m_texture = Resources::Load<Texture2D>("Field/field" + std::to_string(m_type));
  int num = 0, num2 = 0, num3 = 0, num4 = 0;
  while (num < c_sizeH) {
    int num5 = 0, num6 = 0;
    while (num5 < cols) {
      array2[num3++] = num2; array2[num3++] = num2 + 1; array2[num3++] = num2 + 3;
      array2[num3++] = num2 + 3; array2[num3++] = num2 + 1; array2[num3++] = num2 + 2;
      array[num2++].Set((float)num6, 0.f, (float)num4);
      array[num2++].Set((float)(num6 + 16), 0.f, (float)num4);
      array[num2++].Set((float)(num6 + 16), 0.f, (float)(num4 - 16));
      array[num2++].Set((float)num6, 0.f, (float)(num4 - 16));
      num5++; num6 += 16;
    }
    num++; num4 -= 16;
  }
  m_meshField[0] = new MeshField(m_texture, array, m_uv, array2, (type >> 8) & 0xFF);
  if ((type & 0x10) != 0) m_meshField[1] = new MeshField(m_texture, array, m_uv, array2, (type >> 16) & 0xFF);
  m_color = Color::white;
  m_symbolTexture = Resources::Load<Texture2D>("Field/symbol");
  for (auto& s : m_symbols) s = nullptr;
  m_symbolsMaterial = new Material(Shader::Find("Custom/FieldSymbol"));
  m_symbolsMaterial->mainTexture = m_symbolTexture;
  // strings and ints before the doubles: Vita3K's sceClibVsnprintf crashed on this line after a real New Game (a %s following doubles)
  l_info("Field::Init(0x%x): field%d %s, symbol %s, %d cols, second mesh %d, aspect %.3f, ortho size %.1f", type, m_type, m_texture ? "ok" : "MISSING", m_symbolTexture ? "ok" : "MISSING", cols, m_meshField[1] ? 1 : 0,
         m_camera->aspect(), m_orthoOriginalSize);
}

void Field::SetSymbol(int ctrl, int picid, float x, float y, float alpha) {
  if (ctrl < 0 || ctrl >= c_symbolsMax || !m_symbolsMaterial) return;
  if (!m_symbols[ctrl]) m_symbols[ctrl] = new FieldSymbol(picid, m_symbolsMaterial);
  else m_symbols[ctrl]->ChangeMesh(picid);
  m_symbols[ctrl]->SetInfo(x, y, alpha);
}
void Field::SetSymbolVisible(int ctrl, bool bShow) { if (LiveSym(ctrl)) m_symbols[ctrl]->m_symbol->SetActive(bShow); }
void Field::SetSymbolScale(int ctrl, float scale) { if (LiveSym(ctrl)) m_symbols[ctrl]->m_symbol->transform->localScale = Vector3(scale, 1.f, scale); }
void Field::SetSymbolPrio(int ctrl, float prio) {
  if (!LiveSym(ctrl)) return;
  Transform* t = m_symbols[ctrl]->m_symbol->transform;
  Vector3 position = t->position(); position.y = prio; t->setPosition(position);
}

void Field::Release() {
  for (auto& s : m_symbols) if (s) { s->Release(); delete s; s = nullptr; }
  if (m_symbolsMaterial) { Object::Destroy(m_symbolsMaterial); m_symbolsMaterial = nullptr; }
  for (MeshField*& mf : m_meshField) if (mf) { mf->Release(); delete mf; mf = nullptr; }
  if (m_texture) { Resources::UnloadAsset(m_texture); m_texture = nullptr; }
  if (m_symbolTexture) { Resources::UnloadAsset(m_symbolTexture); m_symbolTexture = nullptr; }
  if (m_camera) { Object::Destroy(m_camera->gameObject); m_camera = nullptr; }
  m_floating.clear();
  m_uv.clear();
  if (MainLoop::m_camera) MainLoop::m_camera->enabled = true;
}

void Field::SetPosition(float x, float y) {
  if (!m_camera) return;
  m_cpos.Set(x, y);
  float sx = 0.f;                                       // landscape: slide the map left while a menu covers the panel (Layout::ShiftNdc <= 0)
  if (Layout::Wide() && Layout::ShiftNdc() != 0.f) sx = -Layout::ShiftNdc() * m_camera->orthographicSize * m_camera->aspect();
  m_camera->transform()->setPosition(Vector3(x + sx, 850.f, 0.f - y));
}

void Field::SetColor(Color color) {
  if (!m_meshField[0]) return;
  m_meshField[0]->m_material->color = (m_color = color);
  if (m_meshField[1]) m_meshField[1]->m_material->color = color;
  for (FieldSymbol* s : m_symbols) if (s) s->SetColor(color);
}

void Field::SetScale(float scale) {
  if (!m_camera) return;
  { static float last = -1.f; if (std::fabs(scale - last) > 0.02f) { last = scale; l_info("Field::SetScale %.3f", scale); } }
  m_uvAdjust = scale > 1.f ? m_uvAdjustBase : 0.f;
  m_camera->orthographicSize = m_orthoOriginalSize * scale;
  for (FloatingObject& item : m_floating) item.SetScale(scale);
}

void Field::SetFloatingObject(GameObject* target) { if (target) m_floating.emplace_back(target->transform); }
void Field::RemoveFloatingObject(GameObject* target) {
  for (auto it = m_floating.begin(); it != m_floating.end(); ++it)
    if (target && it->m_transform == target->transform) { m_floating.erase(it); break; }
}

void Field::SetIndexList(Vector3 pos, int opt) {
  int num = opt & 1;
  if (!m_meshField[num]) return;
  { static bool logged; if (!logged) { logged = true; l_info("Field::SetIndexList: pos (%.1f %.1f %.1f) opt 0x%x (mesh %d cols, patched=%d)", pos.x, pos.y, pos.z, opt, NativeCall::FieldCols(NativeCall::g_fieldPatched), (int)NativeCall::g_fieldPatched); } }
  m_meshField[num]->m_field->transform->setPosition(pos);
  if (NativeCall::FieldSet && NativeCall::IsBound()) {
    NativeCall::FieldSet(reinterpret_cast<float*>(m_uv.data()), opt);
  } else {
    static bool warned; if (!warned) { warned = true; l_warn("Field::SetIndexList: native FieldSet not bound, tile UVs stay empty"); }
  }
  m_meshField[num]->m_mesh->uv = m_uv;
  m_meshField[num]->m_mesh->SetDirty();
}
