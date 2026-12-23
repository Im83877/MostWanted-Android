#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) { return false; }

static void Panggil(X86Context& ctx, uint32_t fn, uint32_t arg) {
  uint32_t saved[] = {ctx.eax, ctx.ecx, ctx.edx, ctx.ebx, ctx.esi, ctx.edi, ctx.ebp};
  kernel::CallGuest(ctx, fn, {arg});
  ctx.eax=saved[0], ctx.ecx=saved[1], ctx.edx=saved[2], ctx.ebx=saved[3],
  ctx.esi=saved[4], ctx.edi=saved[5], ctx.ebp=saved[6];
}


static float BacaAngka(const char* kunci, float bawaan) {
  FILE* f = std::fopen("/sdcard/Download/modbyirham.txt", "r");
  if (!f) return bawaan;
  char baris[128]; float hasil = bawaan;
  while (std::fgets(baris, sizeof(baris), f)) {
    char nama[64]; float nilai;
    if (std::sscanf(baris, "%63[^=]=%f", nama, &nilai) == 2 &&
        std::strcmp(nama, kunci) == 0) hasil = nilai;
  }
  std::fclose(f);
  return hasil;
}

static int PaksaShortcut() {
  int kena = 0;
  float peluang = BacaAngka("peluang_shortcut", 1.0f);
  uint32_t peluang_bits; std::memcpy(&peluang_bits, &peluang, 4);
  for (uint32_t a = 0x80000000; a < 0x87FFFF00; a += 4) {
    if (kernel::R32(a) != 0x2795ba20) continue;
    if (kernel::R32(a + 0x38) != 0x16faba11) continue;
    if (kernel::R32(a + 0x50) != 0x4efb950a) continue;
    kernel::W32(a + 0x3c, peluang_bits);
    kernel::W32(a + 0x54, peluang_bits);
    kena++;
  }
  if (BacaAngka("log_shortcut", 1) > 0) if (FILE* f=std::fopen("/sdcard/Download/shortcutlog.txt","a")) { std::fprintf(f,"kena=%d\n",kena); std::fclose(f); }
  return kena;
}

void AutoDriverFrame(X86Context& ctx) {
  static int panggil_ke = 0;
  static int frame = 0;
  static bool shortcut_sudah = false;
  if (!Opt().cheat_auto_driver) {
    if (panggil_ke > 0) {
      Panggil(ctx, 0x190AC0, 1);
      panggil_ke = 0; frame = 0; shortcut_sudah = false;
    }
    return;
  }
  frame++;
  if (!shortcut_sudah && frame % 60 == 1) {
    if (PaksaShortcut() > 0) shortcut_sudah = true;
  }
  if (panggil_ke < 6) {
    Panggil(ctx, 0x190a50, 1);
    panggil_ke++;
  }
}
}
