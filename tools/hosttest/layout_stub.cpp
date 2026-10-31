// Host dump build only: the two Layout functions FldObject.cpp needs (see tools/hosttest/dump.sh)
#include "game/Layout.hpp"
namespace Layout { bool Naive() { return false; } Mode GetMode() { return Mode::Landscape; } }
