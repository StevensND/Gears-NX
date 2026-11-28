// gears-nx (2026-11-19): Renut's device offsets (Beautiful Katamari's layout, XDK 2.0.5632) moved to Gears of War's
// device (XDK 2.0.3529, title update 5, a 0x5080-byte device). Every range below is a row group of
// tools/gears_device_map.txt, where each field has its evidence (the Gears function and instruction that reads or
// writes it); tools/gears_device_offsets.py measured the zones. native::Device's accessors take Katamari's offsets and
// pass them through DeviceOffset, so Renut's sources keep their names and numbers; for a constant offset the compiler
// folds it.
//
// Not in Gears' device (no counterpart): 0x28 (m_Predicated_PendingMask2), 0x3178 (the word between the viewport and
// ScissorRect), 0x337C (BeginTiling's Flags word), 0x56F8 (BehaviorFlags2, render state 100 only). Not placed yet:
// PresentFenceTag 0x3A44, SwapCount 0x4098, 0x412C, 0x56E4, 0x56E8 (Swap's counters, the gamma ramp's flags).
// DeviceOffset gives kUnmapped for all of them: the accessors read 0 and write nothing (never another Gears field at
// Katamari's offset).
#pragma once

#include <atomic>
#include <cstdint>
#include <initializer_list>

namespace renut::gpu::gears {

constexpr uint32_t kDeviceAllocSize = 0x5080;  // sub_824BC3B0 `li r3,0x5080; lis r4,0x2480`
constexpr uint32_t kRenderStates = 97;         // the render state table 0x82F9C850 (Katamari: 101)
constexpr uint32_t kRenderStateTable = 0x82F9C850;
constexpr uint32_t kSamplerStateTable = 0x82F9CD10;

// A field Gears' device does not have, or one not placed yet: the accessors read 0 and write nothing there (never
// another Gears field at Katamari's offset). NoteUnmapped counts those accesses and keeps the last offset, for a log
// line: a field still used while unplaced shows there.
constexpr uint32_t kUnmapped = 0xFFFFFFFFu;
inline std::atomic<uint64_t> g_unmapped_hits{0};
inline std::atomic<uint32_t> g_unmapped_last{0};
inline void NoteUnmapped(uint32_t k) {
  g_unmapped_hits.fetch_add(1, std::memory_order_relaxed);
  g_unmapped_last.store(k, std::memory_order_relaxed);
}

constexpr uint32_t DeviceOffset(uint32_t k) {
  if (k < 0x0028) return k;                     // m_Pending[5]
  if (k < 0x0030) return kUnmapped;             // m_Predicated_PendingMask2: not in Gears
  if (k < 0x01D4) return k - 0x8;               // ring, limit, guarantee, refcount, SetRenderStateCall[97]
  if (k < 0x03B8) return k - 0x18;              // SetSamplerStateCall[20], GetRenderStateCall[97]
  if (k < 0x0480) return k - 0x28;              // GetSamplerStateCall[20] (and the padding before m_Constants)
  if (k < 0x2AAC) return k - 0x80;              // m_Constants, m_ClipPlanes, the register packets, the fences,
                                                // CommandBufferTagMask, ScreenExtentQueryMode, GprAllocation
  if (k < 0x2AC0) return k - 0x84;              // SwapFenceTag, TilePredication, RunPredication, Flags[4]
  if (k < 0x2E24) return k - 0x84;              // (not used by Renut)
  if (k < 0x2E28) return k - 0x114;             // VertexDeclaration
  if (k < 0x2E40) return k - 0x110;             // the creation word 0x2E28 (XenonGpu_Initialize sub_8224D330's
                                                // std at 0x2D18) and StreamDeclStrides u8[16] (SetStreamSource
                                                // sub_8223D440's lbz 0x2D20)
  if (k < 0x3178) return k - 0x108;             // the API state copies, IndexBuffer, RenderTargets, DepthStencil,
                                                // StreamSources, StreamStrides, Textures, the device's own
                                                // declaration object, Viewport
  if (k < 0x317C) return kUnmapped;             // 0x3178: not in Gears
  if (k < 0x337C) return k - 0x10C;             // ScissorRect, shaders, predication, tiling surfaces, rects, extent
  if (k < 0x3380) return kUnmapped;             // BeginTiling's Flags: not in Gears
  if (k < 0x33A4) return k - 0x110;             // the tiling clear colour, ClearZ, ClearStencil, InKickOff
  if (k < 0x3474) return k - 0x110;             // (not used by Renut)
  if (k < 0x3590) return k - 0x160;             // VerticesRingEnd, exports, CommandBuffer, display mode,
                                                // PresentInterval, the front format, Swap's block, the scaler
  if (k < 0x39D0) return k - 0x160;             // (not used by Renut)
  if (k < 0x3A40) return k - 0x574;             // the auto surfaces, the ring allocator
  if (k < 0x3A84) return kUnmapped;             // PresentFenceTag 0x3A44: not placed
  if (k < 0x4084) return k - 0x574;             // the gamma ramp (3 x 256 words): Swap sub_82250E80 hands device +0x3510
                                                // to its gamma upload sub_82250AE8, the display mode change sub_8224CC20
                                                // writes the corrected ramp there (the auto surfaces' -0x574)
  if (k < 0x5404) return kUnmapped;             // SwapCount 0x4098, 0x412C (gamma flags): not placed
  if (k < 0x541C) return k - 0x610;             // the fence-write gate, the display width / height / refresh
  return kUnmapped;                             // 0x56E4 / 0x56E8 (gamma), 0x56F8: not placed / not in Gears
}

// The same ranges as data, for copying a range of the live device (Gears' layout) into one of Renut's snapshots
// (Katamari's layout). `present` false: a field Gears' device does not have; the snapshot gets zeros there.
struct DeviceRange {
  uint32_t begin, end;  // Katamari's offsets [begin, end)
  int32_t delta;        // Gears = Katamari + delta
  bool present;
};
inline constexpr DeviceRange kDeviceRanges[] = {
    {0x0000, 0x0028, 0, true},       {0x0028, 0x0030, 0, false},      {0x0030, 0x01D4, -0x8, true},
    {0x01D4, 0x03B8, -0x18, true},   {0x03B8, 0x0480, -0x28, true},   {0x0480, 0x2AAC, -0x80, true},
    {0x2AAC, 0x2E24, -0x84, true},   {0x2E24, 0x2E28, -0x114, true},  {0x2E28, 0x2E40, -0x110, true},
    {0x2E40, 0x3178, -0x108, true},  {0x3178, 0x317C, 0, false},      {0x317C, 0x337C, -0x10C, true},
    {0x337C, 0x3380, 0, false},      {0x3380, 0x3474, -0x110, true},  {0x3474, 0x39D0, -0x160, true},
    {0x39D0, 0x3A40, -0x574, true},  {0x3A40, 0x3A84, 0, false},
    {0x3A84, 0x4084, -0x574, true},  {0x4084, 0x5404, 0, false},      {0x5404, 0x541C, -0x610, true},
    {0x541C, 0x5700, 0, false},
};

constexpr bool RangesMatchDeviceOffset() {
  for (const DeviceRange &r : kDeviceRanges) {
    if (!r.present)
      continue;
    for (uint32_t k : {r.begin, r.end - 4})
      if (DeviceOffset(k) != uint32_t(int32_t(k) + r.delta))
        return false;
  }
  return true;
}
static_assert(RangesMatchDeviceOffset(), "kDeviceRanges and DeviceOffset disagree");

// Copies Katamari's [begin, end) of a snapshot from the live device `gears_device` (Gears' layout) into
// `gears_snapshot` (indexed by Katamari's offsets, starting at begin's byte).
inline void CopyDeviceRange(uint8_t *gears_snapshot, const uint8_t *gears_device, uint32_t begin, uint32_t end) {
  for (const DeviceRange &r : kDeviceRanges) {
    const uint32_t lo = begin > r.begin ? begin : r.begin;
    const uint32_t hi = end < r.end ? end : r.end;
    if (lo >= hi)
      continue;
    uint8_t *dst = gears_snapshot + (lo - begin);
    if (r.present)
      __builtin_memcpy(dst, gears_device + int32_t(lo) + r.delta, hi - lo);
    else
      __builtin_memset(dst, 0, hi - lo);
  }
}

// A read-only view of the live device in Katamari's layout, Katamari's [0, size) translated into a buffer of the
// calling thread (valid until that thread's next GearsView): for Renut's code that reads a whole device image with
// Katamari's offsets (captures, deltas, the record-time scans). Costs a copy of `size` bytes (0x31A0 for a snapshot):
// to be narrowed to what each reader needs (docs/gears-notes.md, "Renut on Gears' device").
constexpr uint32_t kGearsDeviceSize = 0x5700;
inline const uint8_t *GearsView(const uint8_t *gears_device, uint32_t size) {
  alignas(64) static thread_local uint8_t view[kGearsDeviceSize];
  if (!gears_device)
    return nullptr;
  CopyDeviceRange(view, gears_device, 0, size < kGearsDeviceSize ? size : kGearsDeviceSize);
  return view;
}

// gears-nx (2026-11-20, the CPU profile of the user's play, renut_012): GearsView for a draw of the snapshot delta
// chain (queued.cpp, CaptureDelta), which compares only Katamari's [head_begin, head_end) and the tail's two pieces
// [tail_begin, gap_begin) and [gap_end, size) and copies the float constants' changed groups straight from the
// device. GearsView translated the whole 0x31A0 bytes on every draw, the float constants' 8 KB included: memcpy was
// 10 % of the UE3 render thread (the game's critical path) and CaptureDelta another 5 %. Its own buffer: the bytes
// outside those ranges are stale there and must not be read.
inline const uint8_t *GearsViewDelta(const uint8_t *gears_device, uint32_t head_begin, uint32_t head_end,
                                     uint32_t tail_begin, uint32_t gap_begin, uint32_t gap_end, uint32_t size) {
  alignas(64) static thread_local uint8_t view[kGearsDeviceSize];
  if (!gears_device)
    return nullptr;
  CopyDeviceRange(view + head_begin, gears_device, head_begin, head_end);
  CopyDeviceRange(view + tail_begin, gears_device, tail_begin, gap_begin);
  CopyDeviceRange(view + gap_end, gears_device, gap_end, size);
  return view;
}

// gears-nx (2026-11-20, the CPU profile of the user's play): DeviceOffset for an offset known only at run time (the
// render state and sampler hooks' indexed words) walked its chain of ~25 compares on every access: DeviceOffset and
// Device::SetW were 3.2 % of the UE3 render thread. Each 256-byte block of Katamari's offsets whose bytes all lie in
// one range of kDeviceRanges keeps that range's delta (or kBlockUnmapped); a block a range boundary cuts through
// (kBlockMixed, a handful) and an offset past the table walk the chain as before. A constant offset still folds.
constexpr int32_t kBlockMixed = INT32_MIN, kBlockUnmapped = INT32_MIN + 1;
constexpr uint32_t kDeviceBlocks = kGearsDeviceSize >> 8;
struct BlockDeltas {
  int32_t delta[kDeviceBlocks];
};
constexpr BlockDeltas MakeBlockDeltas() {
  BlockDeltas t{};
  for (uint32_t b = 0; b < kDeviceBlocks; ++b) {
    const uint32_t lo = b << 8, hi = lo + 0x100;
    int32_t d = kBlockMixed;
    for (const DeviceRange &r : kDeviceRanges)
      if (r.begin <= lo && hi <= r.end)
        d = r.present ? r.delta : kBlockUnmapped;
    t.delta[b] = d;
  }
  return t;
}
inline constexpr BlockDeltas kBlockDeltas = MakeBlockDeltas();
static_assert(kDeviceRanges[sizeof(kDeviceRanges) / sizeof(kDeviceRanges[0]) - 1].end >= kGearsDeviceSize);

[[gnu::always_inline]] inline uint32_t DeviceOffsetAt(uint32_t k) {
  if (__builtin_constant_p(k))
    return DeviceOffset(k);
  const uint32_t b = k >> 8;
  if (b < kDeviceBlocks) [[likely]] {
    const int32_t d = kBlockDeltas.delta[b];
    if (d > kBlockUnmapped)
      return uint32_t(int32_t(k) + d);
    if (d == kBlockUnmapped)
      return kUnmapped;
  }
  return DeviceOffset(k);
}

constexpr bool BlockDeltasMatchDeviceOffset() {
  for (uint32_t b = 0; b < kDeviceBlocks; ++b) {
    const int32_t d = kBlockDeltas.delta[b];
    if (d == kBlockMixed)
      continue;
    for (uint32_t k : {b << 8, (b << 8) + 0x80, (b << 8) + 0xFC})
      if (DeviceOffset(k) != (d == kBlockUnmapped ? kUnmapped : uint32_t(int32_t(k) + d)))
        return false;
  }
  return true;
}
static_assert(BlockDeltasMatchDeviceOffset(), "kBlockDeltas and DeviceOffset disagree");

// The same buffer with only Katamari's [begin, end) translated (the rest left as it was): for a reader that touches
// only those bytes (the resolve's target words, the clear's viewport) and takes a device image.
inline const uint8_t *GearsViewRange(const uint8_t *gears_device, uint32_t begin, uint32_t end) {
  alignas(64) static thread_local uint8_t view[kGearsDeviceSize];
  if (!gears_device)
    return nullptr;
  CopyDeviceRange(view + begin, gears_device, begin, end);
  return view;
}

static_assert(DeviceOffset(0x0030) == 0x0028);  // m_pRing
static_assert(DeviceOffset(0x0040) == 0x0038);  // SetRenderStateCall
static_assert(DeviceOffset(0x0040 + 96 * 4) == 0x0038 + 96 * 4);
static_assert(DeviceOffset(0x01D4) == 0x01BC);  // SetSamplerStateCall
static_assert(DeviceOffset(0x0224) == 0x020C);  // GetRenderStateCall
static_assert(DeviceOffset(0x03B8) == 0x0390);  // GetSamplerStateCall
static_assert(DeviceOffset(0x0480) == 0x0400);  // m_Constants
static_assert(DeviceOffset(0x2934) == 0x28B4);  // DepthControl
static_assert(DeviceOffset(0x2A90) == 0x2A10);  // FenceCompletion
static_assert(DeviceOffset(0x2A9C) == 0x2A1C);  // FenceTag
static_assert(DeviceOffset(0x2AA8) == 0x2A28);  // GprAllocation
static_assert(DeviceOffset(0x2AB0) == 0x2A2C);  // SwapFenceTag
static_assert(DeviceOffset(0x2ABC) == 0x2A38);  // Flags
static_assert(DeviceOffset(0x2E24) == 0x2D10);  // VertexDeclaration
static_assert(DeviceOffset(0x2E28) == 0x2D18);  // the creation word
static_assert(DeviceOffset(0x2E30) == 0x2D20);  // StreamDeclStrides
static_assert(DeviceOffset(0x2E5C) == 0x2D54);  // ZEnable
static_assert(DeviceOffset(0x3090) == 0x2F88);  // RenderTargets
static_assert(DeviceOffset(0x30A0) == 0x2F98);  // DepthStencil
static_assert(DeviceOffset(0x3160) == 0x3058);  // Viewport
static_assert(DeviceOffset(0x317C) == 0x3070);  // ScissorRect
static_assert(DeviceOffset(0x319C) == 0x3090);  // Predication
static_assert(DeviceOffset(0x31B0) == 0x30A4);  // TilingSurfaces
static_assert(DeviceOffset(0x31C4) == 0x30B8);  // TileCount
static_assert(DeviceOffset(0x3374) == 0x3268);  // TilingExtent
static_assert(DeviceOffset(0x3390) == 0x3280);  // ClearZ
static_assert(DeviceOffset(0x33A0) == 0x3290);  // InKickOff
static_assert(DeviceOffset(0x3474) == 0x3314);  // VerticesRingEnd
static_assert(DeviceOffset(0x34B4) == 0x3354);  // CommandBuffer
static_assert(DeviceOffset(0x3504) == 0x33A4);  // PresentInterval
static_assert(DeviceOffset(0x3530) == 0x33D0);  // Swap's block
static_assert(DeviceOffset(0x39D4) == 0x3460);  // AutoFrontBuffer
static_assert(DeviceOffset(0x39D8) == 0x3464);  // AutoBackBuffer
static_assert(DeviceOffset(0x3A30) == 0x34BC);  // the ring allocator word
static_assert(DeviceOffset(0x3A84) == 0x3510);  // the gamma ramp
static_assert(DeviceOffset(0x5404) == 0x4DF4);  // the fence-write gate

}  // namespace renut::gpu::gears
