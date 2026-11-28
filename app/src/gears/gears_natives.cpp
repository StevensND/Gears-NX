// gears-nx (2026-11-20): native replacements of Gears of War's hot C runtime functions.
//
// The CPU profile of the user's play (renut_012, docs/gears-notes.md, "Switch CPU: UE3's rendering thread is the
// critical path"): the XDK's memcpy, sub_82A9E3E0, was 2.5 % of the game thread and 0.7 % of UE3's rendering thread,
// run as its recompiled PowerPC (8 bytes a loop round at best). The base's hand-written memcpy natives
// (cpu/hot/banjo_hand_natives.h) sit at Nuts & Bolts' and Beautiful Katamari's addresses; this is the same contract at
// Gears' address. tools/direct_calls.py sees the name below and keeps the generated calls going through sub_82A9E3E0
// (run it with --redo after adding a native here).
#include <cstdint>
#include <cstring>

#include <rex/cvar.h>
#include <rex/ppc/func.h>

#include "cpu/banjo_hot_common.h"

REXCVAR_DEFINE_BOOL(gears_native_memcpy, true, "Gears/CPU",
                    "Gears' XDK memcpy (sub_82A9E3E0) as the host's memcpy instead of its recompiled PowerPC. Exact: "
                    "a forward overlap, a range that wraps and a destination over its save slot run the original")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// sub_82A9E3E0 - Gears' XDK C runtime memcpy: r3 = dst, r4 = src, r5 = n (their 32-bit parts); returns r3 as it came.
// Read from its 264 instructions (TU5): `std r3,-8(r1)` first and `ld r3,-8(r1)` before each of its three blr; a byte
// head up to 8-byte destination alignment, then 128-byte blocks, doublewords, words or bytes by the source's
// alignment, all upward; no call; it stores only into [dst, dst + n) and the save slot. So for dst <= src the result
// is memmove's and for ranges apart a plain copy; dst > src with dst - src < n (the forward copy smears) runs the
// original, as do a range that wraps around 4 GB and a destination over the save slot. Scratch the original leaves and
// this does not (as banjo-nx's n_82C111C0): r0, r4-r12, ctr, cr; the ABI makes them the callee's.
REX_EXTERN(__imp__sub_82A9E3E0);
extern "C" REX_FUNC(sub_82A9E3E0) {
  static const bool on = REXCVAR_GET(gears_native_memcpy);
  const uint32_t dst = ctx.r3.u32, src = ctx.r4.u32, n = ctx.r5.u32, slot = ctx.r1.u32 - 8u;
  if (!on || (n && (uint32_t(dst - src - 1u) < n - 1u ||                       // dst > src, dst - src < n
                    uint64_t(dst) + n > 0x100000000ull || uint64_t(src) + n > 0x100000000ull ||
                    uint64_t(uint32_t(slot + 7u - dst)) < uint64_t(n) + 7u))) [[unlikely]] {  // dst covers the slot
    __imp__sub_82A9E3E0(ctx, base);
    return;
  }
  const uint64_t saved = __builtin_bswap64(ctx.r3.u64);
  std::memcpy(::banjo::hot::Raw(base, slot), &saved, 8);
  if (n == 0)
    return;
  ::banjo::hot::Card(base, dst, n);
  uint8_t *const d = ::banjo::hot::Raw(base, dst);
  const uint8_t *const p = ::banjo::hot::Raw(base, src);
  if (uint32_t(src - dst) < n)
    std::memmove(d, p, n);  // dst < src, overlapping: the forward copy is memmove's
  else
    std::memcpy(d, p, n);
}

