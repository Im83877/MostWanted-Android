#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"
#include <cstdio>

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) { return false; }

static void LogLangkah(const char* t) {
  if (FILE* f = fopen("/sdcard/Download/autolog.txt", "a")) {
    fprintf(f, "%s\n", t); fclose(f);
  }
}
static void Panggil(X86Context& ctx, uint32_t fn, uint32_t arg) {
  uint32_t saved[] = {ctx.eax, ctx.ecx, ctx.edx, ctx.ebx, ctx.esi, ctx.edi, ctx.ebp};
  kernel::CallGuest(ctx, fn, {arg});
  ctx.eax=saved[0], ctx.ecx=saved[1], ctx.edx=saved[2], ctx.ebx=saved[3],
  ctx.esi=saved[4], ctx.edi=saved[5], ctx.ebp=saved[6];
}
void AutoDriverFrame(X86Context& ctx) {
  static int panggil_ke = 0;
  if (!Opt().cheat_auto_driver) {
    if (panggil_ke > 0) {
      LogLangkah("sebelum clear");
      Panggil(ctx, 0x190AC0, 1);
      LogLangkah("sesudah clear");
      panggil_ke = 0;
    }
    return;
  }
  if (panggil_ke == 0) {
    LogLangkah("sebelum scan");
    int ketemu = 0, diubah = 0;
    for (uint32_t a = 0x80000000; a < 0x88000000 - 0x58; a += 4) {
      if (kernel::R32(a) != 5 || kernel::R32(a+4) != 0 ||
          kernel::R32(a+8) != 5 || kernel::R32(a+12) != 5) continue;
      float f1, f2;
      uint32_t v1 = kernel::R32(a + 0x38), v2 = kernel::R32(a + 0x50);
      __builtin_memcpy(&f1, &v1, 4); __builtin_memcpy(&f2, &v2, 4);
      bool ok1 = (f1 >= 0 && f1 <= 1) || v1 == 0xeffecadd;
      bool ok2 = (f2 >= 0 && f2 <= 1);
      if (!ok1 || !ok2) continue;
      ketemu++;
      kernel::W32(a + 0x38, 0x3f800000);
      kernel::W32(a + 0x50, 0x3f800000);
      diubah++;
    }
    if (FILE* f = fopen("/sdcard/Download/shortcutlog.txt", "w")) {
      fprintf(f, "ketemu=%d diubah=%d\n", ketemu, diubah);
      uint32_t def=0;
      for (uint32_t a=0x80000000;a<0x88000000;a+=4)
        if (kernel::R32(a)==0x2795ba20 && kernel::R32(a+0x20)==0x3f800000) def=a;
      fprintf(f,"def=%x\n",def);
      int tunjuk=0;
      for (uint32_t a=0x80000000;a<0x88000000;a+=4)
        if (def && kernel::R32(a)==def) { fprintf(f,"nunjuk %x\n",a); tunjuk++; }
      fprintf(f,"total nunjuk=%d\n",tunjuk);
      int teks=0;
      for (uint32_t a=0x80000000;a<0x88000000-8;a+=4)
        if (kernel::R32(a)==0x726f6873 && kernel::R32(a+4)==0x74756374) {
          if (teks<20) fprintf(f,"teks shortcut %x\n",a);
          teks++;
        }
      fprintf(f,"total teks=%d\n",teks);
      for (uint32_t a = 0x80000000; a < 0x88000000; a += 4) {
        if (kernel::R32(a) != 0x2795ba20) continue;
        fprintf(f, "--- %x\n", a);
        for (int o = -16; o < 0x70; o += 4) {
          uint32_t v = kernel::R32(a + o); float fl;
          __builtin_memcpy(&fl, &v, 4);
          fprintf(f, "%x %x %f\n", o, v, fl);
        }
      }
      fclose(f);
    }
    LogLangkah("sesudah scan");
  }
  if (panggil_ke < 6) {
    LogLangkah("sebelum force");
    Panggil(ctx, 0x190a50, 1);
    LogLangkah("sesudah force");
    panggil_ke++;
  }
}
}
