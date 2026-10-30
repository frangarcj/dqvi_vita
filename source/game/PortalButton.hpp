// game/PortalButton.hpp -- OWNER: UI package.  Port of PortalButton.cs (new in DQ6): the Japanese-only "Dragon Quest Portal" banner button of the start menu (Make_PortalButton, only built
// for GetLangages::m_langagesNumber == 0).  Button id 0, pad bit 512.  MenuPortSystem's port-0 command 6 opens the portal site when s_em_count has decayed to 0 (the Vita has no browser: see GetLangages::OpenPortalSite).
#pragma once
#include "game/MenuParts.hpp"

class PortalButton : public MenuParts {
public:
  static constexpr float s_scale = 0.75f;
  static inline int s_em_count = 128;
  PortalButton* Setup();
  void OnDestroy() override;
  void Update() override;
private:
  Material* m_material = nullptr;
  Texture2D* m_texture = nullptr;
};
