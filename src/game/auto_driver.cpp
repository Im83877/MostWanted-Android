#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) {
  if (port != 0) return false;
  static bool sudah_dipanggil = false;
  if (Opt().cheat_auto_driver == false) {
    sudah_dipanggil = false;
    return false;
  }
  if (!sudah_dipanggil) {
    auto ctx = kernel::CurrentContext();
    kernel::CallGuest(ctx, 0x190a50, {2});
    sudah_dipanggil = true;
  }
  // Rubberbanding ala Bang YBPUT, udah dinaikin
  // WIN ON = 100% (super OP), WIN OFF = 70% (RACE seru)
  int rubber = Opt().cheat_auto_driver_win ? 100 : 70;
  pad.analog[0] = rubber * 255 / 100;
  return false;
}
}
