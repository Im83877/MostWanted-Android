#include "game/auto_driver.h"
#include "game/cheats.h"
#include "kernel/kernel.h"

namespace game {

static int panggil_ke = 0;

bool AutoDriverPad(kernel::KernelContext* ctx) {
  if (!cheat_auto_driver) {
    if (panggil_ke > 0) {
      kernel::CallGuest(ctx, 0x190AC0, {1}); // ClearAIControl - OFF mati total
      panggil_ke = 0;
    }
    return false;
  }
  if (true) {
    kernel::CallGuest(ctx, 0x190a50, {1}); // ForceAIControl - ON mesin hidup
    panggil_ke = 1;
  }
  return false;
}

} // namespace game
