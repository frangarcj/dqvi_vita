// game/stub.hpp -- marker for header-first stubs: a stub body logs ONCE (per call site) and returns a neutral value.
// Work packages replace the body in their own .cpp; the declaration (the public API consumed by other WPs) stays.
#pragma once
#include "utils/logger.h"
#define DQVI_STUB() do { static bool dqvi_once_; if (!dqvi_once_) { dqvi_once_ = true; l_warn("STUB %s", __PRETTY_FUNCTION__); } } while (0)
