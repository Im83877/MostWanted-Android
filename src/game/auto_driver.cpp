#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"
#include <cstdio>
#include <cstdint>
#include <cstring>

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

static const uint32_t AWAL = 0x87000000, AKHIR = 0x88000000;
static uint32_t* foto = nullptr;
static long baris = 0;
static bool MasukAkal(uint32_t v) {
  float f; memcpy(&f, &v, 4);
  return f > 0.001f && f <= 2.0f;
}
static void FotoAwal() {
  if (!foto) foto = new uint32_t[(AKHIR - AWAL) / 4];
  for (uint32_t a = AWAL; a < AKHIR; a += 4) foto[(a - AWAL) / 4] = kernel::R32(a);
  baris = 0;
  if (FILE* f = fopen("/sdcard/Download/pantau.txt", "w")) {
    fprintf(f, "pantau mulai\n"); fclose(f);
  }
}
static void Pantau(int frame) {
  if (!foto || baris > 200000) return;
  FILE* f = fopen("/sdcard/Download/pantau.txt", "a");
  if (!f) return;
  for (uint32_t a = AWAL; a < AKHIR; a += 4) {
    uint32_t lama = foto[(a - AWAL) / 4], baru = kernel::R32(a);
    if (baru == lama) continue;
    foto[(a - AWAL) / 4] = baru;
    if (!MasukAkal(lama) || !MasukAkal(baru)) continue;
    float fl, fb; memcpy(&fl, &lama, 4); memcpy(&fb, &baru, 4);
    fprintf(f, "%d %x %f %f\n", frame, a, fl, fb);
    if (++baris > 200000) break;
  }
  fclose(f);
}

void AutoDriverFrame(X86Context& ctx) {
  static int panggil_ke = 0;
  static int frame = 0;
  if (!Opt().cheat_auto_driver) {
    if (panggil_ke > 0) {
      LogLangkah("sebelum clear");
      Panggil(ctx, 0x190AC0, 1);
      LogLangkah("sesudah clear");
      panggil_ke = 0; frame = 0;
    }
    return;
  }
  if (panggil_ke == 0) {
    LogLangkah("sebelum foto");
    FotoAwal();
    LogLangkah("sesudah foto");
  }
  frame++;
  if (frame % 30 == 0) Pantau(frame);
  if (panggil_ke < 6) {
    LogLangkah("sebelum force");
    Panggil(ctx, 0x190a50, 1);
    LogLangkah("sesudah force");
    panggil_ke++;
  }
}
}
