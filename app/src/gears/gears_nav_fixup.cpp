// gears-nx (2026-11-21): UE3's cross-level navigation fix-up (sub_82386FC0) as native code, its matching by hash.
//
// The CPU profiler's slow-frame report (docs/gears-notes.md, "Who makes the slow frames"): the gameplay thread's
// heaviest code in the frames of 45 ms or more, under 0.35 % outside them. Read from its PowerPC (TU5, 0x82386FC0..
// 0x823872B0), with r3 = the world, r4 = removing (0: a level comes in, sub_82387328; 1: it goes, sub_82387B98) and
// r5 = the level:
//   - nothing unless the level's +324 and +328 are both set;
//   - the pawn list ([[[world+80]+60]+0]+804, linked by +428): vfunc +48 on each, and unless it answered non-zero or
//     the pawn's +108 has bit 0x10000000, vfunc +796 (pawn, level);
//   - every actor (non-null) of every level (world+68, count world+72; the level's +340, count +344): vfunc +644
//     (actor, &refs, removing), each adding pointers to {Actor* at +0, FGuid at +4..+16} to a TArray on the stack;
//   - removing: each reference whose actor's +40 is the level is cleared; sub_82389AA0 (world, level); sub_823BC840 on
//     each of the level's +324 list (linked by +520);
//   - coming in: for each navigation point of [[[world+80]+60]+0]+800 (linked by +520) while references remain, if its
//     FGuid at +596 is not zero, every reference with that FGuid gets the point as its actor and leaves the array
//     (TArray Remove, sub_8233CE48 (&refs, index, 1, 4, 8), the index as it is then);
//   - the array emptied (sub_8233CE48 (&refs, 0, count, 4, 8)) and its memory freed through GMalloc (0x82FCDE14,
//     created by sub_82228878 if null; vfunc +12).
// The last step but two compared every remaining reference with every navigation point: on the Switch's CPU that is
// the spike (the profiler's hot lines are its FGuid compare). Here the references are grouped by FGuid once; each
// point takes its group, so every store and every Remove happens as before, in the same order with the same index (a
// Fenwick tree counts the removals before each reference). If a reference lies within 20 bytes of another one or
// inside a navigation point (a store could change what the original reads next), the original's loop runs instead.
// gears_nav_fixup_verify also runs the original's matching on the same inputs and counts the differences (the
// original's actions are the ones done then).
#include <switch.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include "cpu/banjo_hot_common.h"

REXCVAR_DEFINE_BOOL(gears_native_nav_fixup, true, "Gears/CPU",
                    "UE3's cross-level navigation fix-up (sub_82386FC0, run when a streamed level comes in or goes) as "
                    "native code, its reference matching by hash instead of every reference against every navigation "
                    "point. The same stores and calls in the same order")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(gears_nav_fixup_verify, false, "Gears/Diagnostics",
                    "gears_native_nav_fixup: also run the original's matching on the same references and log every 10 s "
                    "the calls compared and how many differed (the original's result is the one used)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_BOOL(gears_probe_actor_walk, false, "Gears/Diagnostics",
                    "Log every 10 s the calls and time of sub_82386FC0 (the gameplay thread's code in the slow frames) "
                    "and the sizes of the lists it walks")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REX_EXTERN(__imp__sub_82386FC0);
REX_EXTERN(__imp__sub_82389AA0);
REX_EXTERN(__imp__sub_823BC840);
REX_EXTERN(__imp__sub_8233CE48);
REX_EXTERN(__imp__sub_82228878);

namespace {

// The generated code's dispatch table (app/generated/renut_pch.h: REX_IMAGE_BASE + REX_IMAGE_SIZE, 8 bytes for each
// 4-byte instruction from REX_CODE_BASE); a target outside it or unregistered goes to the runtime, as REX_CALL_INDIRECT.
constexpr uint64_t kImageBase = 0x82000000ull, kImageSize = 0x10F0000ull;
constexpr uint32_t kCodeBase = 0x82180000u, kCodeSize = 0xD59FB8u;
constexpr uint32_t kGMalloc = 0x82FCDE14u;  // lis r31,-32003; lwz r3,-8684(r31)

uint32_t L32(uint8_t *base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, ::banjo::hot::Raw(base, address), 4);
  return __builtin_bswap32(value);
}

void S32(uint8_t *base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(::banjo::hot::Raw(base, address), &value, 4);
}

void CallGuest(PPCContext &ctx, uint8_t *base, uint32_t target) {
  PPCFunc *function = nullptr;
  if (target - kCodeBase < kCodeSize)
    std::memcpy(&function, base + kImageBase + kImageSize + uint64_t(target - kCodeBase) * 2, sizeof(function));
  if (!function) [[unlikely]] {
    ctx.last_indirect_target = target;
    function = rex::runtime::ResolveIndirectFunction(target);
  }
  function(ctx, base);
}

void CallVirtual(PPCContext &ctx, uint8_t *base, uint32_t object, uint32_t offset) {
  CallGuest(ctx, base, L32(base, L32(base, object) + offset));
}

using Guid = std::array<uint32_t, 4>;

Guid ReadGuid(uint8_t *base, uint32_t address) {
  return {L32(base, address), L32(base, address + 4), L32(base, address + 8), L32(base, address + 12)};
}

struct GuidHash {
  size_t operator()(const Guid &g) const {
    uint64_t h = (uint64_t(g[0]) << 32 | g[1]) * 0x9E3779B97F4A7C15ull;
    h ^= (uint64_t(g[2]) << 32 | g[3]) + 0x632BE59BD9B4E019ull + (h << 6) + (h >> 2);
    return size_t(h ^ (h >> 29));
  }
};

// One matching action: the reference gets the point as its actor, then leaves the array at this index.
struct Action {
  uint32_t ref, point, index;
  bool operator==(const Action &) const = default;
};

// The original's matching on a copy (no store can change what it reads: checked by the caller).
void MatchQuadratic(uint8_t *base, const std::vector<uint32_t> &points, std::vector<uint32_t> refs,
                    std::vector<Action> &out) {
  for (uint32_t point : points) {
    if (refs.empty()) break;
    const Guid g = ReadGuid(base, point + 596);
    if ((g[0] | g[1] | g[2] | g[3]) == 0) continue;
    for (size_t i = 0; i < refs.size(); i++) {
      if (ReadGuid(base, refs[i] + 4) == g) {
        out.push_back({refs[i], point, uint32_t(i)});
        refs.erase(refs.begin() + i);
        i--;
      }
    }
  }
}

void MatchHashed(uint8_t *base, const std::vector<uint32_t> &points, const std::vector<uint32_t> &refs,
                 std::vector<Action> &out) {
  std::unordered_map<Guid, std::vector<uint32_t>, GuidHash> groups;
  groups.reserve(refs.size());
  for (uint32_t i = 0; i < refs.size(); i++) groups[ReadGuid(base, refs[i] + 4)].push_back(i);
  std::vector<uint32_t> fenwick(refs.size() + 1, 0);
  auto removedBefore = [&](uint32_t i) {
    uint32_t sum = 0;
    for (uint32_t k = i; k > 0; k -= k & (0u - k)) sum += fenwick[k];
    return sum;
  };
  size_t left = refs.size();
  for (uint32_t point : points) {
    if (left == 0) break;
    const Guid g = ReadGuid(base, point + 596);
    if ((g[0] | g[1] | g[2] | g[3]) == 0) continue;
    const auto it = groups.find(g);
    if (it == groups.end()) continue;
    for (uint32_t i : it->second) {  // ascending, as the original's pass over the array
      out.push_back({refs[i], point, i - removedBefore(i)});
      for (uint32_t k = i + 1; k <= refs.size(); k += k & (0u - k)) fenwick[k]++;
    }
    left -= it->second.size();
    groups.erase(it);
  }
}

// A store of the matching (4 bytes at a reference) that could change a later read: another reference's FGuid, or a
// navigation point's link or FGuid.
bool StoresAlias(std::vector<uint32_t> refs, std::vector<uint32_t> points) {
  std::sort(refs.begin(), refs.end());
  for (size_t i = 1; i < refs.size(); i++)
    if (refs[i] != refs[i - 1] && refs[i] - refs[i - 1] < 20) return true;
  std::sort(points.begin(), points.end());
  for (uint32_t ref : refs) {
    auto it = std::upper_bound(points.begin(), points.end(), ref);  // the first point above the reference
    if (it != points.begin() && ref - *(it - 1) < 612) return true;
    if (it != points.end() && *it - ref < 4) return true;
  }
  return false;
}

struct VerifyWindow {
  uint64_t start = 0;
  uint32_t calls = 0, differed = 0, aliased = 0;
  uint64_t actions = 0;
};
VerifyWindow g_verify;  // the calling thread only (one thread streams levels)

void Native(PPCContext &ctx, uint8_t *base) {
  const PPCRegister world = ctx.r3, removing = ctx.r4, level = ctx.r5;
  if (L32(base, level.u32 + 324) == 0 || L32(base, level.u32 + 328) == 0) return;

  const PPCRegister caller_r1 = ctx.r1;
  const uint32_t frame = caller_r1.u32 - 176;
  S32(base, frame, caller_r1.u32);  // stwu r1,-176(r1): the back chain
  ctx.r1.u64 = frame;
  const uint32_t refs = frame + 80;  // TArray: data, count, max

  auto worldInfo = [&] { return L32(base, L32(base, L32(base, world.u32 + 80) + 60) + 0); };

  for (uint32_t pawn = L32(base, worldInfo() + 804); pawn != 0; pawn = L32(base, pawn + 428)) {
    ctx.r3.u64 = pawn;
    CallVirtual(ctx, base, pawn, 48);
    if (ctx.r3.u32 == 0 && (L32(base, pawn + 108) & 0x10000000u) == 0) {
      ctx.r4 = level;
      ctx.r3.u64 = pawn;
      CallVirtual(ctx, base, pawn, 796);
    }
  }

  S32(base, refs, 0);
  S32(base, refs + 8, 0);
  S32(base, refs + 4, 0);
  for (int32_t i = 0; i < int32_t(L32(base, world.u32 + 72)); i++) {
    const uint32_t lvl = L32(base, L32(base, world.u32 + 68) + uint32_t(i) * 4);
    for (int32_t j = 0; j < int32_t(L32(base, lvl + 344)); j++) {
      const uint32_t actor = L32(base, L32(base, lvl + 340) + uint32_t(j) * 4);
      if (actor == 0) continue;
      ctx.r5 = removing;
      ctx.r4.s64 = int64_t(frame) + 80;
      ctx.r3.u64 = actor;
      CallVirtual(ctx, base, actor, 644);
    }
  }

  auto remove = [&](uint32_t index, uint32_t count) {
    ctx.r7.s64 = 8;
    ctx.r6.s64 = 4;
    ctx.r5.u64 = count;
    ctx.r4.u64 = index;
    ctx.r3.s64 = int64_t(frame) + 80;
    __imp__sub_8233CE48(ctx, base);
  };

  if (removing.s32 != 0) {
    const int32_t count = int32_t(L32(base, refs + 4));
    for (int32_t k = 0; k < count; k++) {
      const uint32_t ref = L32(base, L32(base, refs) + uint32_t(k) * 4);
      const uint32_t actor = L32(base, ref);
      if (actor != 0 && L32(base, actor + 40) == level.u32) {
        S32(base, ref, 0);
        ::banjo::hot::Card(base, ref, 4);
      }
    }
    ctx.r4 = level;
    ctx.r3 = world;
    __imp__sub_82389AA0(ctx, base);
    for (uint32_t point = L32(base, level.u32 + 324); point != 0; point = L32(base, point + 520)) {
      ctx.r3.u64 = point;
      __imp__sub_823BC840(ctx, base);
    }
  } else if (int32_t(L32(base, refs + 4)) > 0) {
    std::vector<uint32_t> points;
    for (uint32_t point = L32(base, worldInfo() + 800); point != 0; point = L32(base, point + 520))
      points.push_back(point);
    const uint32_t count = L32(base, refs + 4), data = L32(base, refs);
    std::vector<uint32_t> list(count);
    for (uint32_t i = 0; i < count; i++) list[i] = L32(base, data + i * 4);

    static const bool verify = REXCVAR_GET(gears_nav_fixup_verify);
    std::vector<Action> actions;
    const bool aliased = StoresAlias(list, points);
    if (aliased) {
      // The original's loop on live memory: every read as it does it.
      for (uint32_t point : points) {
        if (int32_t(L32(base, refs + 4)) <= 0) break;
        if ((L32(base, point + 596) | L32(base, point + 600) | L32(base, point + 604) | L32(base, point + 608)) == 0)
          continue;
        for (int32_t i = 0; i < int32_t(L32(base, refs + 4)); i++) {
          const uint32_t ref = L32(base, L32(base, refs) + uint32_t(i) * 4);
          if (ReadGuid(base, ref + 4) == ReadGuid(base, point + 596)) {
            S32(base, ref, point);
            ::banjo::hot::Card(base, ref, 4);
            remove(uint32_t(i), 1);
            i--;
          }
        }
      }
    } else {
      MatchHashed(base, points, list, actions);
      if (verify) {
        std::vector<Action> reference;
        MatchQuadratic(base, points, list, reference);
        g_verify.calls++;
        g_verify.actions += reference.size();
        if (reference != actions) g_verify.differed++;
        actions.swap(reference);
      }
      for (const Action &a : actions) {
        S32(base, a.ref, a.point);
        ::banjo::hot::Card(base, a.ref, 4);
        remove(a.index, 1);
      }
    }
    if (verify) {
      g_verify.aliased += aliased;
      const uint64_t now = armGetSystemTick();
      if (g_verify.start == 0) g_verify.start = now;
      if (now - g_verify.start >= armNsToTicks(10'000'000'000ull)) {
        REXLOG_WARN("[gears nav] fix-up verify, 10 s: {} matchings compared ({} actions), {} differed, {} on the "
                    "original's loop (a store could alias)",
                    g_verify.calls, g_verify.actions, g_verify.differed, g_verify.aliased);
        g_verify = VerifyWindow{};
      }
    }
  }

  remove(0, L32(base, refs + 4));
  const uint32_t data = L32(base, refs);
  if (data != 0) {
    uint32_t gmalloc = L32(base, kGMalloc);
    if (gmalloc == 0) {
      __imp__sub_82228878(ctx, base);
      gmalloc = L32(base, kGMalloc);
    }
    ctx.r4.u64 = data;
    ctx.r3.u64 = gmalloc;
    CallVirtual(ctx, base, gmalloc, 12);
  }
  ctx.r1 = caller_r1;
}

// The world and guest memory as the fix-up last saw them (gears_probe_controllers).
std::atomic<uint32_t> g_world{0};
std::atomic<uint8_t *> g_base{nullptr};

// gears_probe_actor_walk.
struct ProbeWindow {
  uint64_t start = 0;
  uint32_t calls[2]{};
  uint64_t ticks[2]{};
  uint32_t over2ms[2]{};
  uint64_t slowest = 0;
  uint32_t slowestCaller = 0, slowestRefs = 0, slowestPoints = 0;
};
ProbeWindow g_probe;
std::atomic<uint32_t> g_probeThread{0};

}  // namespace

extern "C" REX_FUNC(sub_82386FC0) {
  static const bool native = REXCVAR_GET(gears_native_nav_fixup);
  static const bool probe = REXCVAR_GET(gears_probe_actor_walk);
  g_world.store(ctx.r3.u32, std::memory_order_relaxed);
  g_base.store(base, std::memory_order_relaxed);
  if (!probe) [[likely]] {
    if (native)
      Native(ctx, base);
    else
      __imp__sub_82386FC0(ctx, base);
    return;
  }

  const uint32_t me = threadGetCurHandle();
  uint32_t expected = 0;
  const bool measured = g_probeThread.compare_exchange_strong(expected, me, std::memory_order_relaxed) || expected == me;
  const uint32_t caller = ctx.r4.u32 ? 1 : 0;
  const uint64_t t0 = armGetSystemTick();
  if (native)
    Native(ctx, base);
  else
    __imp__sub_82386FC0(ctx, base);
  if (!measured) return;
  const uint64_t t1 = armGetSystemTick(), dt = t1 - t0;

  ProbeWindow &w = g_probe;
  if (w.start == 0) w.start = t0;
  w.calls[caller]++;
  w.ticks[caller] += dt;
  if (dt >= armNsToTicks(2'000'000)) w.over2ms[caller]++;
  if (dt > w.slowest) {
    w.slowest = dt;
    w.slowestCaller = caller;
  }
  if (t1 - w.start >= armNsToTicks(10'000'000'000ull)) {
    const double ms = 1000.0 / double(armGetSystemTickFreq());
    REXLOG_WARN("[gears probe] sub_82386FC0 ({}) in {:.1f} s: a level in {} calls {:.1f} ms ({} over 2 ms), a level out "
                "{} calls {:.1f} ms ({} over 2 ms); slowest {:.2f} ms ({})",
                native ? "native" : "original", double(t1 - w.start) * ms / 1000.0, w.calls[0],
                double(w.ticks[0]) * ms, w.over2ms[0], w.calls[1], double(w.ticks[1]) * ms, w.over2ms[1],
                double(w.slowest) * ms, w.slowestCaller ? "out" : "in");
    w = ProbeWindow{};
  }
}

// gears-nx (2026-11-21, native gyro aiming, step 1): gears_probe_controllers. Every 15 frames (half a second at 30 fps)
// the controller list (WorldInfo +804, linked by +428: the fix-up's first list, UE3's ControllerList by its use) is
// appended to logs/gears_controllers.bin, each controller's first 0x800 bytes: a record of {u32 'CTRL', u32 frame,
// u32 address, u32 tick in ms} and the bytes as they are in guest memory (big-endian). Diffing the records while the
// camera turns finds the local PlayerController's rotation. At most 1,200 records a run.
REXCVAR_DEFINE_BOOL(gears_probe_controllers, false, "Gears/Diagnostics",
                    "Append the controllers' first 0x800 bytes to logs/gears_controllers.bin every 15 frames (finding "
                    "the player's view rotation for gyro aiming)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

extern "C" const char *RexSwitchLogDir(void);

namespace gears::probes {

void UpdateCinematic();  // gears_gyro.cpp
void OnFrameUe3();       // gears_ue3_probe.cpp

void OnFrame() {
  UpdateCinematic();  // gears-nx (2026-11-22): gears_cutscene_render_height
  OnFrameUe3();       // gears-nx (2026-11-22): gears_probe_find
  static const bool on = REXCVAR_GET(gears_probe_controllers);
  if (!on) [[likely]]
    return;
  static uint32_t frame = 0, records = 0;
  if (++frame % 15 != 0 || records >= 1200)
    return;
  const uint32_t world = g_world.load(std::memory_order_relaxed);
  uint8_t *const base = g_base.load(std::memory_order_relaxed);
  if (world == 0 || base == nullptr) {
    if (frame == 300) REXLOG_WARN("[gears probe] controllers: no world seen after 300 frames");
    return;
  }
  static FILE *file = nullptr;
  if (!file) {
    std::string path = RexSwitchLogDir();
    path += "gears_controllers.bin";
    file = fopen(path.c_str(), "ab");
    REXLOG_WARN("[gears probe] controllers: {} {} (world {:08X})", path, file ? "opened" : "NOT opened", world);
    if (!file)
      return;
  }
  uint32_t info = L32(base, world + 80);
  if (info) info = L32(base, info + 60);
  if (info) info = L32(base, info + 0);
  if (!info)
    return;
  const uint32_t ms = uint32_t(armTicksToNs(armGetSystemTick()) / 1000000ull);
  uint32_t count = 0;
  for (uint32_t c = L32(base, info + 804); c != 0 && count < 32; c = L32(base, c + 428), count++) {
    // gears-nx (2026-11-22, finding the cutscene flag): the local PlayerController only (vtable 0x820AC758, the
    // others are the AI's), so the 1,200 records cover ten minutes: a whole cutscene and the play after it.
    if (L32(base, c) != 0x820AC758u)
      continue;
    const uint32_t header[4] = {0x4354524Cu, frame, c, ms};
    fwrite(header, sizeof(header), 1, file);
    fwrite(::banjo::hot::Raw(base, c), 0x800, 1, file);
    records++;
  }
  fflush(file);
}

}  // namespace gears::probes

namespace gears::probes {
// The world and guest memory as the fix-up last saw them (0 / null before the first level comes in).
uint32_t CurrentWorld() { return g_world.load(std::memory_order_relaxed); }
uint8_t *GuestBase() { return g_base.load(std::memory_order_relaxed); }
}  // namespace gears::probes
