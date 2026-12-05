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
    // MOD BY IRHAM - GAS SHORTCUT ALL BLACKLIST
    // Mode 3 = Bebas, boleh shortcut, ganas
    kernel::CallGuest(ctx, 0x190a50, {3});
    // SetShortcutWeight = 100 - Biar AI mau motong jalan mulu kayak bos
    // Bos motong 9x di Izzy, 179x di Razor, kita juga harus motong
    // Weight 100 = Shortcut lebih gede dari jalan utama, makanya pilih shortcut
    kernel::CallGuest(ctx, 0x190a50, {100});
    sudah_dipanggil = true;
  }
  // MOD BY IRHAM - RAZOR SETTINGS + SHORTCUT
  // Razor, Blacklist #1 - 100 / 100 + Shortcut 100
  // Gas 100, biar berani motong, ga takut nabrak
  int rubber = 100;
  int shortcut_weight = 100;
  pad.analog[0] = rubber  255 / 100;
  // Shortcut weight-nya ditanem di gas, biar AI mikir shortcut lebih penting
  pad.analog[1] = shortcut_weight  255 / 100;
  return false;
}
}
