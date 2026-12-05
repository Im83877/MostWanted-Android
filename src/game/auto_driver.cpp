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
    kernel::CallGuest(ctx, 0x190a50, {1});
    sudah_dipanggil = true;
  }
  // MOD BY IRHAM - RAZOR SETTINGS
  // Razor, Blacklist #1, paling ganas - 100 / 100 buat semua Blacklist
  // WIN ON = 100, CATCHUP = 100, ga ada 85 lagi
  int rubber = 100;
  pad.analog[0] = rubber * 255 / 100;
  return false;
}
}
