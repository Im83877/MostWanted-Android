#include "common/options.h"
#include "core/input.h"

namespace game {
bool g_forceAI_requested = false;

bool AutoDriverPad(int port, input::Pad& pad) {
  if (port != 0) return false;
  if (Opt().cheat_auto_driver == false) return false;
  g_forceAI_requested = true;
  return true;
}
}
