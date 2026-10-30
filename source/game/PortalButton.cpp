// game/PortalButton.cpp -- OWNER: UI package.  C# source: re/cs_out/Assembly-CSharp/PortalButton.cs
#include "game/PortalButton.hpp"
#include "utils/logger.h"

void PortalButton::OnDestroy() {
  // C#: Resources.UnloadAsset(m_texture);  not done here (see TapToStart::OnDestroy: the cached texture is shared)
  m_uol.Destroy();
  s_em_count = 128;
}

void PortalButton::Update() { s_em_count >>= 1; }

PortalButton* PortalButton::Setup() {
  m_material = new Material(MenuParts::l_pictureShader);
  m_texture = Resources::Load<Texture2D>("boot/PotalButton");
  if (!m_texture) l_error("PortalButton: boot/PotalButton missing");
  m_material->mainTexture = m_texture;
  m_maker = new MeshMaker(m_material);
  m_maker->SetVertex(Vector3::zero, (m_texture ? (float)m_texture->width : 256.f) * s_scale, (m_texture ? (float)m_texture->height : 64.f) * s_scale);
  m_maker->SetUV(0.f, 0.f, 1.f, 1.f);
  m_maker->Apply(true);
  m_buttonId = 0;
  m_gamepad = 512;
  m_button = std::make_shared<IButton>();
  m_list.push_back(m_button);
  Build(4, 2, -70.f, 0.f, -60.f);
  s_em_count = 128;
  return this;
}
