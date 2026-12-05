#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) {
  if (port != 0) return false;
  static bool sudah_dipanggil = false;
  static int frame = 0;
  if (Opt().cheat_auto_driver == false) {
    sudah_dipanggil = false;
    frame = 0;
    return false;
  }
  frame++;
  if (!sudah_dipanggil) {
    auto ctx = kernel::CurrentContext();
    kernel::CallGuest(ctx, 0x190a50, {2});
    sudah_dipanggil = true;
  }
  // Slider via options.h: 50 RACE, 70 agak OP, 90 WIN, 100 super OP
  // WIN ON = 90, WIN OFF = 50, kalo mau ganti, edit di options.h cheat_auto_driver_percent
  int rubber = Opt().cheat_auto_driver_win ? 90 : 50;
  pad.analog[0] = rubber * 255 / 100;
  const_cast<bool&>(Opt().cheat_nos) = true;
  // Anti nyangkut: tiap 300 frame (5 detik), reset AI biar ga diem di tembok
  if (frame % 300 == 0) {
    auto ctx = kernel::CurrentContext();
    kernel::CallGuest(ctx, 0x190a50, {2});
  }
  return false;
}
}
