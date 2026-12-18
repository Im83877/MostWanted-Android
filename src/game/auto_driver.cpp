#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) {
  if (port != 0) return false;
  static int panggil_ke = 0;
  if (Opt().cheat_auto_driver == false) {
    if (panggil_ke > 0) {
      auto& ctx = kernel::CurrentContext();
      kernel::CallGuest(ctx, 0x190AC0, {1}); // ClearAIControl - OFF mati total, balik player
      panggil_ke = 0;
    }
    return false;
  }
  if (panggil_ke < 6) {
    auto& ctx = kernel::CurrentContext();
    kernel::CallGuest(ctx, 0x190a50, {1});
    panggil_ke++;
  }
  return false;
}
}
