// game/SlimeCurling.hpp -- OWNER: UI package.  Ports of SlimeCurlingPort.cs, SlimeCurling__Behaviour.cs, SlimeCurling__TouchPanel.cs and SlimeCurling__ConvertPosition.cs: the DQ6 "Slime Curling"
// mini game port (MenuPort category 5; replaces DQ5's SlimeTouchPort).  Type 0 = touch panel: every frame the native receives the DS-style stylus (X, Y in a 256-wide LCD space, touching flag);
// type 1 = position converter: the native sends a world position, the host answers with its LCD position.
// C# source of truth: re/cs_out/Assembly-CSharp/SlimeCurling*.cs.
// Deviation (physical-button play, the Android original is touch only): when no finger is down, TouchPanel drives a virtual stylus with the d-pad / left stick (L slow, R fast) and
// Cross = stylus down (hold and move to drag, release to let go); a small cursor is drawn on the DSSA camera while the pad drives it.
#pragma once
#include "game/MenuPort.hpp"
#include "miniunity.hpp"
using namespace miniunity;

class SlimeCurlingPort;

class SlimeCurling__Behaviour : public Component {
public:
  int X = 0, Y = 0;
  void Awake() override;
  virtual void NoticeReceive(MenuPort::Param prm) { (void)prm; }
  template <class T> static T* Create__internal(SlimeCurlingPort* curling) {
    T* val = (new GameObject())->AddComponent<T>();
    val->port = curling;
    return val;
  }
protected:
  float LCD_WIDTH = 0, LCD_HEIGHT = 0;
  SlimeCurlingPort* port = nullptr;
};

class SlimeCurlingPort : public MenuPort {
public:
  int port;
  int type;
  SlimeCurlingPort(short port, int type);
  void NoticeReceive(Param prm) override;
  void Close() override;
private:
  SlimeCurling__Behaviour* behaviour = nullptr;
};
