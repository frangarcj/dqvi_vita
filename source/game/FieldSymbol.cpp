// game/FieldSymbol.cpp -- OWNER: WP5c.  Port of FieldSymbol.cs (Dragon Quest VI): one textured quad cut out of the Field/symbol atlas (towns, castles, caves ...).
// DQ6 has no Volcano component and no per-picid special cases: the quad size is (rect extent) * 512, the symbol is positioned by SetInfo.
#include "game/FieldSymbol.hpp"
#include "game/Field.hpp"

const Rect FieldSymbol::s_symbols[53] = {
  Rect(0.f, 0.f, 0.125f, 0.125f),
  Rect(0.125f, 0.f, 0.25f, 0.125f),
  Rect(0.25f, 0.f, 0.375f, 0.125f),
  Rect(0.375f, 0.f, 0.5f, 0.125f),
  Rect(0.5f, 0.f, 0.625f, 0.0625f),
  Rect(0.625f, 0.f, 0.75f, 0.0625f),
  Rect(0.75f, 0.f, 0.875f, 0.0625f),
  Rect(0.875f, 0.f, 1.f, 0.0625f),
  Rect(0.f, 0.125f, 0.0625f, 0.1875f),
  Rect(0.0625f, 0.125f, 0.125f, 0.1875f),
  Rect(0.125f, 0.125f, 0.1875f, 0.1875f),
  Rect(0.1875f, 0.125f, 0.25f, 0.1875f),
  Rect(0.25f, 0.125f, 0.3125f, 0.1875f),
  Rect(0.3125f, 0.125f, 13.f / 32.f, 0.1875f),
  Rect(13.f / 32.f, 0.125f, 15.f / 32.f, 0.1875f),
  Rect(15.f / 32.f, 0.125f, 17.f / 32.f, 0.25f),
  Rect(17.f / 32.f, 0.125f, 19.f / 32.f, 0.25f),
  Rect(19.f / 32.f, 0.125f, 21.f / 32.f, 0.1875f),
  Rect(21.f / 32.f, 0.125f, 23.f / 32.f, 0.1875f),
  Rect(23.f / 32.f, 0.125f, 0.8125f, 0.25f),
  Rect(0.8125f, 0.125f, 27.f / 32.f, 0.1875f),
  Rect(0.875f, 0.125f, 0.9375f, 0.1875f),
  Rect(0.9375f, 0.125f, 1.f, 0.1875f),
  Rect(0.f, 0.25f, 0.0625f, 0.375f),
  Rect(3.f / 32.f, 0.25f, 5.f / 32.f, 0.375f),
  Rect(0.1875f, 0.25f, 0.3125f, 0.375f),
  Rect(0.3125f, 0.25f, 0.4375f, 0.375f),
  Rect(0.4375f, 0.25f, 0.5625f, 0.375f),
  Rect(0.5625f, 0.25f, 0.625f, 0.375f),
  Rect(21.f / 32.f, 0.25f, 23.f / 32.f, 0.3125f),
  Rect(23.f / 32.f, 0.25f, 25.f / 32.f, 0.3125f),
  Rect(25.f / 32.f, 0.25f, 27.f / 32.f, 0.3125f),
  Rect(27.f / 32.f, 0.25f, 29.f / 32.f, 0.3125f),
  Rect(29.f / 32.f, 0.25f, 31.f / 32.f, 0.3125f),
  Rect(0.f, 0.375f, 0.125f, 0.5f),
  Rect(0.125f, 0.375f, 5.f / 32.f, 0.4375f),
  Rect(5.f / 32.f, 0.375f, 0.1875f, 13.f / 32.f),
  Rect(0.1875f, 0.375f, 9.f / 32.f, 0.4375f),
  Rect(9.f / 32.f, 0.375f, 0.375f, 0.4375f),
  Rect(0.375f, 0.375f, 15.f / 32.f, 0.4375f),
  Rect(15.f / 32.f, 0.375f, 0.5625f, 0.4375f),
  Rect(0.5625f, 0.375f, 0.625f, 0.4375f),
  Rect(0.625f, 0.375f, 0.6875f, 0.4375f),
  Rect(0.6875f, 0.375f, 0.8125f, 0.5f),
  Rect(0.8125f, 0.375f, 0.875f, 0.4375f),
  Rect(0.875f, 0.375f, 0.9375f, 0.4375f),
  Rect(0.9375f, 0.375f, 1.f, 0.4375f),
  Rect(0.f, 0.5f, 0.0625f, 0.5625f),
  Rect(0.0625f, 0.5f, 0.125f, 0.5625f),
  Rect(0.125f, 0.5f, 0.1875f, 0.5625f),
  Rect(0.1875f, 0.5f, 0.25f, 0.5625f),
  Rect(0.25f, 0.5f, 0.3125f, 0.5625f),
  Rect(0.875f, 0.875f, 0.998f, 0.998f)
};

static std::vector<Vector2> QuadUV(const Rect& r) { return { Vector2(r.x, r.y), Vector2(r.width, r.y), Vector2(r.width, r.height), Vector2(r.x, r.height) }; }
static std::vector<Vector3> QuadVtx(const Rect& rect) {
  float x = (rect.width - rect.x) * 512.f;
  float num = (rect.height - rect.y) * 512.f;
  return { Vector3(0.f, 0.f, 0.f), Vector3(x, 0.f, 0.f), Vector3(x, 0.f, 0.f - num), Vector3(0.f, 0.f, 0.f - num) };
}

FieldSymbol::FieldSymbol(int picid, Material* baseMaterial) {
  if (picid < 0 || picid >= 53) picid = 0;                              // (C#: IndexOutOfRange)
  Rect rect = s_symbols[picid];
  m_symbol = new GameObject();
  m_material = new Material(*baseMaterial);
  m_material->color = Field::m_color;
  MeshFilter* mf = m_symbol->AddComponent<MeshFilter>();
  Mesh* mesh = new Mesh(); mf->setMesh(mesh); mf->meshIsInstance = true;       // C# `.mesh` of an empty filter: an own instance
  MeshRenderer* mr = m_symbol->AddComponent<MeshRenderer>(); mr->setMaterial(m_material);
  mesh->vertices = QuadVtx(rect);
  mesh->uv = QuadUV(rect);
  mesh->SetSubMeshCount(1);
  mesh->SetTriangles(std::vector<int>{ 0, 1, 3, 1, 2, 3 }, 0);
  m_symbol->layer = 9;
  m_mesh = mesh;
  m_picid = picid;
}

void FieldSymbol::SetColor(Color color) { color.a = m_alpha; m_material->color = color; }

void FieldSymbol::SetInfo(float x, float y, float alpha) {
  Color color = m_material->color;
  color.a = (m_alpha = alpha);                                          // (C#: the local copy is never written back)
  (void)color;
  float y2 = (m_picid != 52) ? -47.f : 30.f;
  m_symbol->transform->setPosition(Vector3(x, y2, 0.f - y));
}

void FieldSymbol::Release() {
  if (!m_symbol) return;
  Object::Destroy(m_symbol->GetComponent<MeshRenderer>());
  Object::Destroy(m_material);
  Object::Destroy(m_mesh);
  Object::Destroy(m_symbol->GetComponent<MeshFilter>());
  Object::Destroy(m_symbol);
  m_symbol = nullptr; m_material = nullptr; m_mesh = nullptr;
}

void FieldSymbol::SetUV(int picid) {
  if (picid < 0 || picid >= 53) return;
  MeshFilter* mf = m_symbol->GetComponent<MeshFilter>();
  if (mf && mf->sharedMesh) { mf->sharedMesh->uv = QuadUV(s_symbols[picid]); mf->sharedMesh->SetDirty(); }
}

void FieldSymbol::ChangeMesh(int picid) {
  if (picid < 0 || picid >= 53) return;
  if (m_picid != picid) {
    m_picid = picid;
    Rect rect = s_symbols[picid];
    m_mesh->vertices = QuadVtx(rect);
    m_mesh->uv = QuadUV(rect);
    m_mesh->SetDirty();
  }
}
