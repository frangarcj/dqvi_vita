// game/FieldSymbol.hpp -- OWNER: WP5c.  Port of FieldSymbol.cs (DQ6): one textured quad (flat on XZ, layer 9) cut out of the Field/symbol atlas (towns, castles, caves...).
#pragma once
#include "miniunity.hpp"
using namespace miniunity;

class FieldSymbol {
public:
  GameObject* m_symbol = nullptr; Material* m_material = nullptr; Mesh* m_mesh = nullptr; float m_alpha = 1.f; int m_picid = 0;
  static const Rect s_symbols[53];             // (xMin, yMin, xMax, yMax) in UV space (Rect's width/height fields hold xMax/yMax, as in the C#)
  FieldSymbol(int picid, Material* baseMaterial);
  void SetColor(Color color);
  void SetInfo(float x, float y, float alpha);
  void Release();
  void SetUV(int picid);
  void ChangeMesh(int picid);
};
