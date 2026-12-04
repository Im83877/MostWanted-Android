#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) {
  if (port != 0) return false;
  if (Opt().cheat_auto_driver == false) return false;
  // AUTO DRIVER - AI bawaan Xbox, bukan AI palsu ngikutin lawan
  // ForceAIControl Xbox = 0x190a50, dari default.xbe Black Edition
  auto* ctx = kernel::CurrentContext();
  kernel::CallGuest(ctx, 0x190a50, {1});
  return true;
}
}
