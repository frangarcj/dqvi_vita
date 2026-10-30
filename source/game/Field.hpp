// game/Field.hpp -- OWNER: WP5c.  Port of Field.cs: the world map = one 25 x 40 quad grid (16 units per quad, texture "Field/field") under an orthographic top-down
// "FieldCamera" (layer 9, mask 512), whose tile UVs come from the native FieldSet(), plus up to 114 symbol quads (FieldSymbol) and "floating" charas that follow the zoom.
#pragma once
#include <string>
#include <vector>
#include "miniunity.hpp"
using namespace miniunity;

class Field {
public:
  static Camera* m_camera;                     // C# Field.m_camera (Capture.cs disables/enables it)
  static Quaternion m_objRot;                  // C# Field.m_objRot (Field.Init sets eulerAngles (90,0,0)); Chara/MeshChara lay their sprites flat with it
  static Color m_color;
  static int m_type;                           // DQ6: world number (Field/field<N>)
  static float m_uvAdjustBase, m_uvAdjust;
  static void Init(int type);                  // DQ6: Init(int type); type & 0xF = world (texture Field/field<N>), bits 8-15/16-23 = render priority of mesh 0/1, bit 4 = second mesh
  static void Release();
  static void SetPosition(float x, float y);
  static void SetIndexList(Vector3 pos, int opt);       // DQ6: native FieldSet(uv, opt) reads the world map itself; pos = mesh origin
  static void SetSymbol(int id, int pic, float x, float y, float alpha);
  static void SetSymbolVisible(int id, bool show);
  static void SetSymbolScale(int id, float s);
  static void SetSymbolPrio(int id, float prio);
  static void SetFloatingObject(GameObject* o);
  static void RemoveFloatingObject(GameObject* o);
  static void SetScale(float s);
  static void SetColor(Color c);
};
