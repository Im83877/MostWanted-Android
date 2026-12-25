#include "common/options.h"
#include "core/input.h"
#include "kernel/kernel.h"
#include "core/log.h"
#include <cstdint>
#include <cstdio>

namespace game {
bool AutoDriverPad(int port, input::Pad& pad) { return false; }

static void Panggil(X86Context& ctx, uint32_t fn, uint32_t arg) {
  uint32_t saved[] = {ctx.eax, ctx.ecx, ctx.edx, ctx.ebx, ctx.esi, ctx.edi, ctx.ebp};
  kernel::CallGuest(ctx, fn, {arg});
  ctx.eax=saved[0], ctx.ecx=saved[1], ctx.edx=saved[2], ctx.ebx=saved[3],
  ctx.esi=saved[4], ctx.edi=saved[5], ctx.ebp=saved[6];
}


static int PaksaShortcut() {
  int kena = 0;
  for (uint32_t a = 0x80000000; a < 0x87FFFF00; a += 4) {
    if (kernel::R32(a) != 0x2795ba20) continue;
    if (kernel::R32(a + 0x38) != 0x16faba11) continue;
    if (kernel::R32(a + 0x50) != 0x4efb950a) continue;
    kernel::W32(a + 0x3c, 0x3f800000);
    kernel::W32(a + 0x54, 0x3f800000);
    kena++;
  }
  return kena;
}

void AutoDriverFrame(X86Context& ctx) {
  // SWITCH CAR experiment: racers array at *0x495ea4, count at *0x495eac, player is the last entry
  // (ForceAIControl's arg picks first vs last). Swap last with first and see who the game controls.
  static bool switch_was = false;
  if (Opt().cheat_switch_car != switch_was) {
    switch_was = Opt().cheat_switch_car;
    uint32_t arr = kernel::R32(0x495ea4), n = kernel::R32(0x495eac);
    LOGR("switch car: arr %x n %u first %x last %x", arr, n, arr ? kernel::R32(arr) : 0, arr && n ? kernel::R32(arr + (n - 1) * 4) : 0);
    {
      uint32_t mgr = kernel::R32(0x48fc50);
      uint32_t cnt = mgr ? kernel::R32(mgr + 0x1a20) : 0;
      LOGR("switch car: mgr %x racers %u", mgr, cnt);
      for (uint32_t i = 0; mgr && i < cnt && i < 16; i++) {
        uint32_t r = mgr + 0x20 + i * 0x1a0;
        LOGR("racer %u: %x %x %x %x %x %x %x %x", i,
             kernel::R32(r), kernel::R32(r+4), kernel::R32(r+8), kernel::R32(r+0xc),
             kernel::R32(r+0x10), kernel::R32(r+0x14), kernel::R32(r+0x18), kernel::R32(r+0x1c));
        LOGR("racer %u+: %x %x %x %x %x %x %x %x", i,
             kernel::R32(r+0x20), kernel::R32(r+0x24), kernel::R32(r+0x28), kernel::R32(r+0x2c),
             kernel::R32(r+0x30), kernel::R32(r+0x34), kernel::R32(r+0x38), kernel::R32(r+0x3c));
      }
      if (mgr && cnt > 1) {
        uint32_t base = kernel::R32(0x496744), tc = kernel::R32(0x49674c);
        uint32_t id0 = kernel::R32(mgr + 0x20), id1 = kernel::R32(mgr + 0x20 + 0x1a0);
        uint32_t e0 = 0, e1 = 0;
        for (uint32_t i = 0; base && i < tc && i < 4096; i++) {
          uint32_t e = base + i * 8, id = kernel::R32(e);
          if (id == id0) e0 = e;
          if (id == id1) e1 = e;
        }
        LOGR("switch car: table %x n %u id %u/%u entry %x/%x veh %x/%x",
             base, tc, id0, id1, e0, e1,
             e0 ? kernel::R32(e0 + 4) : 0, e1 ? kernel::R32(e1 + 4) : 0);
        if (e0 && e1) {
          uint32_t v0 = kernel::R32(e0 + 4), v1 = kernel::R32(e1 + 4);
          auto cari = [](uint32_t v) -> uint32_t {
            uint32_t c = v ? kernel::R32(v + 4) : 0;
            if (!c) return 0;
            uint32_t b = kernel::R32(c + 4), e = kernel::R32(c + 8);
            for (uint32_t p = b; p && p < e && p < b + 0x400; p += 8)
              if (kernel::R32(p) == 0x12020) return p;
            return 0;
          };
          uint32_t c0 = cari(v0), c1 = cari(v1);
          LOGR("switch car: comp entry %x/%x comp %x/%x", c0, c1,
               c0 ? kernel::R32(c0 + 4) : 0, c1 ? kernel::R32(c1 + 4) : 0);
          if (c0 && c1) {
            uint32_t p0 = kernel::R32(c0 + 4), p1 = kernel::R32(c1 + 4);
            kernel::W32(c0 + 4, p1);
            kernel::W32(c1 + 4, p0);
          }
        }
      }
    }
    if (arr && n > 1 && n < 64) {
      uint32_t first = kernel::R32(arr), last = kernel::R32(arr + (n - 1) * 4);
      kernel::W32(arr, last);
      kernel::W32(arr + (n - 1) * 4, first);
    }
  }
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
