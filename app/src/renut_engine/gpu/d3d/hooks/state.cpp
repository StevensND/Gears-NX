/**
 * @file    gpu/d3d/hooks/state.cpp
 * @brief   N&B's D3D state calls, hooked with the native ports (d3d_native.h).
 *
 * The render and sampler state setters are the ones N&B's state tables name
 * (D3D::InitializeApiState puts them into every device's dispatch table,
 * which the game's inline SetRenderState / SetSamplerState call through).
 * The rest are D3DDevice_Set* and the CDevice internals that write the ring.
 */
#include <rex/cvar.h>
#include "renut_engine/gpu/ssasr_host50.h"  // ssasr-nx (2026-11-26, batch 4)
#include <rex/latched_switch.h>  // port 459
#include <cstring>

#include <rex/hook.h>

#include "renut_engine/gpu/banjo_renut_select.h"
#include <rex/types.h>

#include "renut_engine/gpu/d3d/d3d_native.h"
#include "renut_engine/gpu/guest/guest_memory.h"
#include "renut_engine/gpu/banjo_renut_tuning.h"  // blur-nx (2026-11-10, port 76; its key 213): OcclusionQueriesOn
#include "renut_engine/gpu/log.h"
#include "renut_engine/gpu/render/surfaces.h"  // blur-nx (2026-11-10, port 76; its key 215): NoteSurfaceHeader
// gears-nx (2026-11-20): real occlusion queries (gears_occlusion_real)
#include "renut_engine/gpu/backend/backend.h"
#include "renut_engine/gpu/backend/queued.h"
#include "renut_engine/gpu/banjo_renut_record.h"  // gears-nx: record::ReportCounter
#include "renut_engine/gpu/backend/render_thread.h"
#include "renut_engine/gpu/backend/video.h"
#include "renut_engine/gpu/guest/command_buffers.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <plume_render_interface.h>
#if defined(PLUME_DEKO3D)
#include <plume_deko3d.h>
#endif
#include "renut_engine/gpu/backend/queued.h"  // dmc_devil-nx: FlushDeferredVertices (D3DDevice_EndIndexedVertices_hook)
#include <algorithm>
#include <bit>
#include <chrono>

#include <rex/cvar.h>

// katamari-nx (2026-11-24, the collection screen's columns 2 and 4): the game's viewport and scissor calls as given,
// and what the device holds after each, for a short window.
REXCVAR_DEFINE_INT32(katamari_diag_viewport_log_s, 0, "Katamari/Debug",
                     "Diagnostic: this many seconds after the first SetViewport, log the next "
                     "katamari_diag_viewport_log_count SetViewport / SetScissorRect calls with their arguments and the "
                     "device's viewport and window scissor after each ([vplog]; 0 = off)");
REXCVAR_DEFINE_INT32(katamari_diag_viewport_log_count, 400, "Katamari/Debug",
                     "Diagnostic: how many calls katamari_diag_viewport_log_s logs");
// dmc_devil-nx (527367bb, its D3DDevice_EndVertices_hook; BUGLOG DMC-02): see D3DDevice_EndIndexedVertices_hook.
REXCVAR_DEFINE_BOOL(dmc_end_vertices_flush, true, "Banjo/Enhancements",
                    "dmc_devil-nx: the end of a Begin*Vertices draw (EndIndexedVertices, or XDK 21119's called "
                    "EndVertices, where a port binds the same body) queues the device's deferred draw at once, with "
                    "its vertices and indices as the game has written them, as an ordinary draw is queued at its call "
                    "(on the 360 the inline data is complete in the ring at End). Exact: the device's next hook "
                    "copied the same bytes. "
                    "Inert until a port binds the hook. false: the ring pointer restored only, as before")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

using namespace renut::gpu;

namespace {

// Whether this call is in katamari_diag_viewport_log_s's window (game thread only): from that second for 15 s, calls
// that pass 'wanted' (the full-screen ones are thousands a frame), at most katamari_diag_viewport_log_count.
bool ViewportLogOn(bool wanted = true) {
  static const int32_t at = REXCVAR_GET(katamari_diag_viewport_log_s);
  if (at <= 0) [[likely]]
    return false;
  static const auto start = std::chrono::steady_clock::now();
  static int32_t left = REXCVAR_GET(katamari_diag_viewport_log_count);
  const auto since = std::chrono::steady_clock::now() - start;
  if (!wanted || left <= 0 || since < std::chrono::seconds(at) || since > std::chrono::seconds(at + 15))
    return false;
  --left;
  return true;
}

void ViewportLogAfter(const char *what, u32 device) {
  const native::Device d = native::DeviceAt(device);
  if (!d)
    return;
  const auto f = [&](u32 o) { return std::bit_cast<float>(d.W(o)); };
  const u32 tl = d.W(native::off::WindowScissorTL), br = d.W(native::off::WindowScissorBR);
  RGPU_INFO("[vplog]   after {}: viewport {} {} {} {} | scissor rect {} {} {} {} test {} | window {},{} - {},{} | "
            "vport x {} + {} y {} + {}",
            what, f(0x3160), f(0x3164), f(0x3168), f(0x316C), i32(d.W(0x317C)), i32(d.W(0x3180)), i32(d.W(0x3184)),
            i32(d.W(0x3188)), d.W(0x2E48), tl & 0x7FFF, (tl >> 16) & 0x7FFF, br & 0x7FFF, (br >> 16) & 0x7FFF,
            f(0x2908), f(0x290C), f(0x2910), f(0x2914));
}

template <u32 State>
void SetRenderStateHook(u32 device, u32 value) {
  if (::ssasr::host50::On(11)) {  // ssasr-nx (2026-11-26, batch 4 #11): the state's function at compile time
    native::SetRenderStateFixed<State>(native::DeviceAt(device), value);
    return;
  }
  native::SetRenderState(native::DeviceAt(device), State, value);
}

template <u32 State>
void SetSamplerStateHook(u32 device, u32 sampler, u32 value) {
  if (::ssasr::host50::On(10)) {  // ssasr-nx (2026-11-26, batch 4 #10)
    native::SetSamplerStateFixed<State>(native::DeviceAt(device), sampler, value);
    return;
  }
  native::SetSamplerState(native::DeviceAt(device), sampler, State, value);
}

template <u32 State>
u32 GetRenderStateHook(u32 device) {
  return native::GetRenderState(native::DeviceAt(device), State);
}

template <u32 State>
u32 GetSamplerStateHook(u32 device, u32 sampler) {
  return native::GetSamplerState(native::DeviceAt(device), sampler, State);
}

// The device's AddRef of a resource it hands out (D3DResource_AddRef,
// resource.cpp).
u32 AddRefResource(u32 resource) {
  return native::AddRefResource(resource);
}

// D3DSurface *GetRenderTarget(D3DDevice*, DWORD Index) [0x82636ED0]
u32 D3DDevice_GetRenderTarget_hook(u32 device, u32 index) {
  const native::Device d = native::DeviceAt(device);
  const u32 surface = d && index < 4 ? d.W(native::off::RenderTargets + index * 4) : 0;
  if (surface)
    AddRefResource(surface);
  return surface;
}

// D3DSurface *GetDepthStencilSurface(D3DDevice*) [0x82636F10]
u32 D3DDevice_GetDepthStencilSurface_hook(u32 device) {
  const native::Device d = native::DeviceAt(device);
  const u32 surface = d ? d.W(native::off::DepthStencil) : 0;
  if (surface)
    AddRefResource(surface);
  return surface;
}

// D3DVertexBuffer *GetStreamSource(D3DDevice*, UINT StreamNumber,
//     UINT *pOffsetInBytes, UINT *pStride) [0x82636E40]: the offset is the
// stream's fetch constant address less the buffer's.
u32 D3DDevice_GetStreamSource_hook(u32 device, u32 stream, mapped_u32 offset, mapped_u32 stride) {
  const native::Device d = native::DeviceAt(device);
  if (!d || stream >= 16)
    return 0;
  const u32 buffer = d.W(native::off::StreamSources + stream * 4);
  u32 bytes = 0;
  if (buffer) {
    const u32 fetch = d.W(native::off::TextureFetch + (95 - stream) * 8);
    bytes = fetch - native::GpuAddress(GuestPtr<const be_u32>(buffer)[6]);
    AddRefResource(buffer);
  }
  if (offset)
    *offset = bytes;
  if (stride)
    *stride = u32(d.B(native::off::StreamStrides + stream)) << 2;
  return buffer;
}

// void D3DDevice_GetViewport(D3DDevice*, D3DVIEWPORT9*) [0x82244B18]
void D3DDevice_GetViewport_hook(u32 device, mapped_u32 viewport) {
  const native::Device d = native::DeviceAt(device);
  if (!d || !viewport)
    return;
  for (u32 i = 0; i < 4; ++i)  // fctidz, the low word
    viewport[i] = u32(native::TruncateToI64(d.F(d3d::kDeviceOffsetViewport + i * 4)));  // dmc_devil-nx: d3d.h's (katamari-nx: 0x3170->0x3160)
  viewport[4] = d.W(d3d::kDeviceOffsetViewport + 16);  // min z, 0x3170 (katamari-nx: 0x3180->0x3170)
  viewport[5] = d.W(d3d::kDeviceOffsetViewport + 20);  // max z, 0x3174 (katamari-nx: 0x3184->0x3174)
}

// void D3DDevice_SetClipPlane(D3DDevice*, DWORD Index, const float *pPlane) [0x826370E8]
void D3DDevice_SetClipPlane_hook(u32 device, u32 index, mapped_u32 plane) {
  native::Device d = native::DeviceAt(device);
  if (!d || !plane || index >= 6)
    return;
  for (u32 i = 0; i < 4; ++i)
    d.SetW(0x2820 + index * 16 + i * 4, plane[i]);
  d.Dirty(4, u64(1) << (54 - index));
}

// void D3DDevice_SetVertexFetchConstant(D3DDevice*, UINT VertexFetchRegister,
//     D3DVertexBuffer*, UINT Offset) [0x82637138]: a vertex fetch slot of the
// 3 in a fetch constant, made a vertex fetch constant first.
void D3DDevice_SetVertexFetchConstant_hook(u32 device, u32 reg, u32 vertex_buffer, u32 offset) {
  native::Device d = native::DeviceAt(device);
  const auto *vb = vertex_buffer ? GuestPtr<const be_u32>(vertex_buffer) : nullptr;
  if (!d || !vb || reg > 0x5F)
    return;
  const u32 slot = (0x5F - reg) / 3;
  const u32 part = (0x5F - reg) - slot * 3;
  const u32 constant = native::off::TextureFetch + slot * 24;
  const u32 type = d.W(constant) & 3;
  if (type == 0 || type == 2)
    std::memset(d.bytes + ::renut::gpu::gears::DeviceOffset(constant), 0, 24);  // gears-nx
  d.TouchRange(constant, 24);  // banjo-nx (2026-10-26, banjo_renut_tags)
  d.SetW(constant, native::Insert(d.W(constant), 1, 0, 2));
  d.Dirty(3, u64(1) << (31 - slot));
  d.SetW(constant + part * 8, native::GpuAddress(u32(vb[6]) + offset));
  d.SetW(constant + part * 8 + 4, native::Insert(u32(vb[7]) - offset, 1, 28, 2));
}

// The boolean and integer shader constants (D3DDevice_Set{Vertex,Pixel}
// ShaderConstant{B,I}): bits from 0x2780 (vertex) / 0x2790 (pixel), a word
// of x, y, z bytes each from 0x27A0 / 0x27E0.
void SetShaderConstantsB(u32 device, u32 base, u32 start, mapped_u32 data, u32 count) {
  native::Device d = native::DeviceAt(device);
  if (!d || !data)
    return;
  for (u32 i = 0; i < count; ++i, ++start) {
    const u32 word = base + (start >> 5) * 4;
    const u32 bit = 1u << (start & 31);
    d.SetW(word, (d.W(word) & ~bit) | ((u32(data[i]) & 1) << (start & 31)));
  }
  d.Dirty(4, u64(1) << 56);
}

void SetShaderConstantsI(u32 device, u32 base, u32 start, mapped_u32 data, u32 count) {
  native::Device d = native::DeviceAt(device);
  if (!d || !data)
    return;
  for (u32 i = 0; i < count; ++i) {
    const u32 x = u32(data[i * 4]) & 0xFF, y = u32(data[i * 4 + 1]) & 0xFF;
    const u32 z = u32(data[i * 4 + 2]) & 0xFF;
    d.SetW(base + (start + i) * 4, (z << 16) | (y << 8) | x);
  }
  d.Dirty(4, u64(1) << 56);
}

// void D3DDevice_SetVertexShaderConstantB(D3DDevice*, UINT StartRegister,
//     const BOOL*, UINT BoolCount) [0x821F0B40], and the others alike.
void D3DDevice_SetVertexShaderConstantB_hook(u32 device, u32 start, mapped_u32 data, u32 count) {
  SetShaderConstantsB(device, 0x2780, start, data, count);
}
void D3DDevice_SetPixelShaderConstantB_hook(u32 device, u32 start, mapped_u32 data, u32 count) {
  SetShaderConstantsB(device, 0x2790, start, data, count);
}
void D3DDevice_SetVertexShaderConstantI_hook(u32 device, u32 start, mapped_u32 data, u32 count) {
  SetShaderConstantsI(device, 0x27A0, start, data, count);
}
void D3DDevice_SetPixelShaderConstantI_hook(u32 device, u32 start, mapped_u32 data, u32 count) {
  SetShaderConstantsI(device, 0x27E0, start, data, count);
}

// void D3DDevice_EndIndexedVertices(D3DDevice*) [0x8263ED90]: the inline end
// of BeginIndexedVertices, back to the ring pointer it saved.
// dmc_devil-nx (527367bb): XDK 21119 ends both Begin*Vertices forms with a called D3DDevice_EndVertices (DmC's
// sub_8253A390, "D3DDevice_EndVertices / EndIndexedVertices"); a port at such an XDK binds this body there:
//   BANJO_RENUT_HOOK(sub_<its address>, D3DDevice_EndIndexedVertices_hook);
// The saved ring pointer is d3d.h's kDeviceOffsetVerticesRingEnd (0x3474 here, the literal before), the one
// BeginVertices / BeginIndexedVertices store, so a port's remap of d3d.h moves both.
void D3DDevice_EndIndexedVertices_hook(u32 device) {
  native::Device d = native::DeviceAt(device);
  if (d)
    d.SetW(native::off::Ring, d.W(d3d::kDeviceOffsetVerticesRingEnd));  // katamari-nx: 0x3484->0x3474
  // dmc_devil-nx (dmc_end_vertices_flush): the draw's data is complete here; queued now rather than at the device's
  // next hook (the same bytes: the game writes a Begin*Vertices draw's data only between Begin and End).
  static std::atomic<int8_t> flush_latch{0};  // port 459: latched without a guard
  const bool flush = ::rex::LatchedFlag(flush_latch, [&] { return bool(REXCVAR_GET(dmc_end_vertices_flush)); });
  if (flush && d)
    FlushDeferredVertices(device);
}

// void D3DDevice_SetTexture(D3DDevice*, DWORD Sampler, D3DBaseTexture*,
//     UINT64 PendingMask3) [0x821FE558]; the mask is the sampler's fetch
// constant bit, which the port derives from Sampler.
void D3DDevice_SetTexture_hook(u32 device, u32 sampler, u32 texture) {
  namespace h50 = ::ssasr::host50;
  if (h50::CensusOn()) [[unlikely]] {  // ssasr-nx (2026-11-26, batch 4 #50, #8): its time, and whether it changed anything
    const native::Device d = native::DeviceAt(device);
    const uint64_t before = d ? native::g_touch[d.slot].chunks : 0;
    if (d)
      native::g_touch[d.slot].chunks = 0;
    const uint64_t t0 = h50::Ticks();
    native::SetTexture(d, sampler, texture);
    h50::Add(h50::kTextureTicks, h50::Ticks() - t0);
    h50::Add(h50::kTextureCalls);
    if (d) {
      if (!native::g_touch[d.slot].chunks)
        h50::Add(h50::kTextureSame);
      native::g_touch[d.slot].chunks |= before;
    }
    return;
  }
  native::SetTexture(native::DeviceAt(device), sampler, texture);
}

// void D3DDevice_SetStreamSource(D3DDevice*, UINT StreamNumber, D3DVertexBuffer*,
//     UINT OffsetInBytes, UINT Stride, UINT64 PendingMask3) [0x821F9438]
void D3DDevice_SetStreamSource_hook(u32 device, u32 stream, u32 vertex_buffer, u32 offset,
                                    u32 stride) {
  namespace h50 = ::ssasr::host50;
  if (h50::CensusOn()) [[unlikely]] {  // ssasr-nx (2026-11-26, batch 4 #50, #12)
    const native::Device d = native::DeviceAt(device);
    const uint64_t before = d ? native::g_touch[d.slot].chunks : 0;
    if (d)
      native::g_touch[d.slot].chunks = 0;
    const uint64_t t0 = h50::Ticks();
    native::SetStreamSource(d, stream, vertex_buffer, offset, stride);
    h50::Add(h50::kStreamTicks, h50::Ticks() - t0);
    h50::Add(h50::kStreamCalls);
    if (d) {
      if (!native::g_touch[d.slot].chunks)
        h50::Add(h50::kStreamSame);
      native::g_touch[d.slot].chunks |= before;
    }
    return;
  }
  native::SetStreamSource(native::DeviceAt(device), stream, vertex_buffer, offset, stride);
}

// void D3DDevice_SetIndices(D3DDevice*, D3DIndexBuffer*) [0x821DE438]
void D3DDevice_SetIndices_hook(u32 device, u32 index_buffer) {
  native::SetIndices(native::DeviceAt(device), index_buffer);
}

// void D3DDevice_SetVertexDeclaration(D3DDevice*, D3DVertexDeclaration*) [0x821D5060]
void D3DDevice_SetVertexDeclaration_hook(u32 device, u32 declaration) {
  native::SetVertexDeclaration(native::DeviceAt(device), declaration);
}

// void D3DDevice_SetViewport(D3DDevice*, const D3DVIEWPORT9*) [0x821F2090]
void D3DDevice_SetViewport_hook(u32 device, u32 viewport) {
  static std::atomic<int8_t> vplog_latch{0};  // port 459: latched without a guard
  const bool vplog = ::rex::LatchedFlag(vplog_latch, [&] { return bool(REXCVAR_GET(katamari_diag_viewport_log_s) > 0); });
  const auto *v = vplog ? GuestPtr<const be_u32>(viewport) : nullptr;
  if (v && ViewportLogOn(u32(v[2]) <= 300 || u32(v[3]) <= 300)) [[unlikely]] {
      RGPU_INFO("[vplog] SetViewport(struct {:08X}): {} {} {} {} z {} {}", viewport, u32(v[0]), u32(v[1]), u32(v[2]),
                u32(v[3]), std::bit_cast<float>(u32(v[4])), std::bit_cast<float>(u32(v[5])));
    native::SetViewport(native::DeviceAt(device), viewport);
    ViewportLogAfter("SetViewport", device);
    return;
  }
  native::SetViewport(native::DeviceAt(device), viewport);
}

// void D3D::SetViewport(D3DDevice*, float X, float Y, float Width, float Height,
//     float MinZ, float MaxZ) [0x821F2110]
void D3D_SetViewport_hook(u32 device, float x, float y, float width, float height, float min_z,
                          float max_z) {
  static std::atomic<int8_t> vplog_latch{0};  // port 459: latched without a guard
  const bool vplog = ::rex::LatchedFlag(vplog_latch, [&] { return bool(REXCVAR_GET(katamari_diag_viewport_log_s) > 0); });
  if (vplog && ViewportLogOn(width <= 300.0f || height <= 300.0f)) [[unlikely]] {
    RGPU_INFO("[vplog] D3D::SetViewport(floats): {} {} {} {} z {} {}", x, y, width, height, min_z, max_z);
    native::SetViewport(native::DeviceAt(device), x, y, width, height, min_z, max_z);
    ViewportLogAfter("D3D::SetViewport", device);
    return;
  }
  native::SetViewport(native::DeviceAt(device), x, y, width, height, min_z, max_z);
}

// void D3DDevice_SetScissorRect(D3DDevice*, const RECT*) [0x821F2368]
void D3DDevice_SetScissorRect_hook(u32 device, mapped_u32 rect) {
  if (!rect)
    return;
  static std::atomic<int8_t> vplog_latch{0};  // port 459: latched without a guard
  const bool vplog = ::rex::LatchedFlag(vplog_latch, [&] { return bool(REXCVAR_GET(katamari_diag_viewport_log_s) > 0); });
  const bool log = vplog && ViewportLogOn(!(u32(rect[0]) == 0 && u32(rect[1]) == 0 &&
                                            ((u32(rect[2]) == 65535 && u32(rect[3]) == 65535) ||
                                             (u32(rect[2]) == 1280 && u32(rect[3]) == 720))));
  if (log) [[unlikely]]
    RGPU_INFO("[vplog] SetScissorRect: {} {} {} {}", i32(u32(rect[0])), i32(u32(rect[1])), i32(u32(rect[2])),
              i32(u32(rect[3])));
  native::SetScissorRect(native::DeviceAt(device), i32(u32(rect[0])), i32(u32(rect[1])),
                         i32(u32(rect[2])), i32(u32(rect[3])));
  if (log) [[unlikely]]
    ViewportLogAfter("SetScissorRect", device);
}

// void D3D::SetSurfaceClip(CDevice*, int, int, int, int) [0x821F2460]: the
// window scissor and per-tile clip packets, nothing else.
void D3D_SetSurfaceClip_hook(u32 /*device*/, u32, u32, u32, u32) {}

// void D3DDevice_SetRenderTarget(D3DDevice*, DWORD Index, D3DSurface*) [0x82248BD0]
void D3DDevice_SetRenderTarget_hook(u32 device, u32 index, u32 surface) {
  NoteSurfaceHeader(surface);  // blur-nx (2026-11-10, port 76; its key 215: blur_renut_stack_surface_headers)
  native::SetRenderTarget(native::DeviceAt(device), index, surface);
}

// void D3DDevice_SetDepthStencilSurface(D3DDevice*, D3DSurface*) [0x82248FB0]
void D3DDevice_SetDepthStencilSurface_hook(u32 device, u32 surface) {
  NoteSurfaceHeader(surface);  // blur-nx (2026-11-10, port 76; its key 215: blur_renut_stack_surface_headers)
  native::SetDepthStencilSurface(native::DeviceAt(device), surface);
}

// void D3D::SetSurfaceInfo(CDevice*, D3DSurface*) [0x82248F20]
void D3D_SetSurfaceInfo_hook(u32 device, u32 surface) {
  native::SetSurfaceInfo(native::DeviceAt(device), surface);
}

// void D3DDevice_SetPredication(D3DDevice*, DWORD PredicationMask) [0x821F9A48]
void D3DDevice_SetPredication_hook(u32 device, u32 mask) {
  native::SetPredication(native::DeviceAt(device), mask);
}

// void D3DDevice_SetCommandBufferPredication(D3DDevice*, DWORD TilePredication,
//     DWORD RunPredication) [0x826411C0]
void D3DDevice_SetCommandBufferPredication_hook(u32 device, u32 tile_predication,
                                                u32 run_predication) {
  native::SetCommandBufferPredication(native::DeviceAt(device), tile_predication,
                                      run_predication);
}

// void D3DDevice_SetShaderGPRAllocation(D3DDevice*, DWORD Flags,
//     DWORD VertexShaderCount, DWORD PixelShaderCount) [0x821EFD38]
void D3DDevice_SetShaderGPRAllocation_hook(u32 device, u32 flags, u32 vertex_count,
                                           u32 pixel_count) {
  native::SetShaderGPRAllocation(native::DeviceAt(device), flags, vertex_count, pixel_count);
}

// void D3D::CleanupGprAllocationSetup(CDevice*) [0x82637208]
void D3D_CleanupGprAllocationSetup_hook(u32 device) {
  native::CleanupGprAllocationSetup(native::DeviceAt(device));
}

// void D3DDevice_SetScreenExtentQueryMode(D3DDevice*, D3DSCREENEXTENTQUERYMODE)
// [0x826414C0]
void D3DDevice_SetScreenExtentQueryMode_hook(u32 device, u32 mode) {
  native::SetScreenExtentQueryMode(native::DeviceAt(device), mode);
}

// void D3DDevice_UnsetAll(D3DDevice*) [0x82634C10]
void D3DDevice_UnsetAll_hook(u32 device) {
  native::UnsetAll(native::DeviceAt(device));
}

// void D3D::ResetAllState(CDevice*, BOOL) [0x82255C98]
void D3D_ResetAllState_hook(u32 device, u32 /*skip_packets*/) {
  native::ResetAllState(native::DeviceAt(device));
}

// void D3D::InvalidateConstants(D3DDevice*) [0x82634B90]
void D3D_InvalidateConstants_hook(u32 device) {
  native::InvalidateConstants(native::DeviceAt(device));
}

// void D3DDevice_BlockUntilIdle(D3DDevice*) [0x82640010] (IDA: the second
// D3D::InvalidateConstants): waits for the device's current fence (N&B calls
// it before releasing a device).
void D3DDevice_BlockUntilIdle_hook(u32 device) {
  native::InvalidateConstantsAndWait(native::DeviceAt(device));
}

} // namespace

// blur-nx (2026-11-10/11, port 76; its key 213: blur_renut_occlusion_queries): D3DQuery_GetData's answer. Renut runs no
// GPU packets, so the counts an occlusion query waits for never come: under Renut, Issue(END) leaves the sample blocks
// as they were (zeros, then whatever the memory held) and GetData said "not ready" to every query for ever, so whatever
// a game hides by a query was never drawn (Blur's light glows, the tail lights' red glow). AnswerOcclusionQuery, called
// before the game's own GetData runs, writes into every block of an issued occlusion query what the reference's GPU
// writes at the ZPASS event (the SDK's command_processor.cpp, ExecutePacketType3_EVENT_WRITE_ZPD): the block zeroed,
// Total_A and ZPass_A = 1000 samples passed (little-endian, as the GPU writes them), and clears the issue's fence word,
// which GetData compares with the GPU's read pointer: the counts are in.
// The query object as XDK 2.0.11164's GetData reads it (blur-nx, sub_8224CD70; D3DQuery_Issue is sub_8224CAE8, the two
// functions holding the 0xFFFFFEED sentinel): type 9 (occlusion) at +4, issued (bit 0x40) in the byte at +20, the fence
// at +24, up to 30 sample-block pointers from +28 and their number at +148, 64-byte blocks (END counts at +0, BEGIN at
// +32). A game at another XDK checks its own GetData against this before it registers it.
// Not hooked in the base: Beautiful Katamari's XDK 2.0.5632 image links no D3DQuery_Issue / GetData (no instruction or
// data word of it holds 0xFFFFFEED). A game whose image has GetData adds RENUT_D3DQUERY_GETDATA_HOOK(sub_<address>) to
// the hook list below (or calls AnswerOcclusionQuery from a GetData hook of its own), and runs post-codegen again
// (tools/post_codegen.py: direct_calls.py --redo) so GetData's callers go through the hooked entry.
// gears-nx (2026-11-20): real occlusion queries. Gears' UE3 culls nearly everything it draws by occlusion queries (the
// measuring key below at 0: draws at Fish in a Barrel's start 442,000 -> 33,000 a 10 s window), and every query read
// "1000 samples passed": nothing behind a wall was ever culled. With this on, D3DQuery_Issue's BEGIN and END each
// put a samples-passed report of the GPU (deko3d's DkCounter_SamplesPassed) into the render thread's stream, in order
// with the draws, into a ring of report pairs; GetData answers with END minus BEGIN once the GPU has written both (the
// report's timestamp word, zeroed when the pair is handed out, is no longer 0), and "1000 passed" until then, as
// before. Never a wait: UE3's result (sub_825BA700) spins on GetData until it is ready, so a query the GPU has not run
// yet reads visible instead of stalling the game on the GPU.
REXCVAR_DEFINE_BOOL(gears_occlusion_real, false, "Gears/Graphics",
                    "Occlusion queries answered with the GPU's real count of samples passed when it is in by the time "
                    "the game asks (visible until then): primitives behind walls are culled as on the console")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
// gears-nx (2026-11-20): a measuring key, not for play. Every occlusion query is answered "1000 samples passed", so UE3
// never culls a primitive behind a wall (the console's GPU gives the real count and Gears culls by it). 0 here hides
// everything a query tests: the drop in draws a frame is the most real queries could save.
REXCVAR_DEFINE_INT32(gears_occlusion_fake_samples, 1000, "Gears/Debug",
                     "Measuring only: the samples every occlusion query reads as passed (1000, the reference's; 0 culls "
                     "everything a query tests)")
    .range(0, 1000000)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
namespace renut::gpu::native {
namespace {
constexpr u32 kQueryFakeSamples = 1000;  // the SDK's query_occlusion_fake_sample_count
u32 QueryBe(const u8 *p) { return u32(p[0]) << 24 | u32(p[1]) << 16 | u32(p[2]) << 8 | u32(p[3]); }
void QueryLe(u8 *p, u32 v) {
  p[0] = u8(v);
  p[1] = u8(v >> 8);
  p[2] = u8(v >> 16);
  p[3] = u8(v >> 24);
}
}  // namespace

// blur-nx (2026-11-11, port 76; its key 213): a query block's physical address as the game's GetData forms it from a
// pointer at query +28: (p & 0x1FFFFFFF) + (((p >> 20) + 0x200) & 0x1000), read through the 0xC0000000 mapping. A
// pointer in the 0xE0000000 range (Blur's blocks: E6D8DFC0) is a page further on (the console's 4 KB offset of that
// range). Answers written at the pointer's own page were never read: GetData read the sentinel there and said not ready.
u32 QueryBlockPhysical(u32 p) { return (p & 0x1FFFFFFFu) + ((((p >> 20) + 0x200u) & 0x1000u)); }

// gears-nx (2026-11-20, gears_occlusion_real): the ring of samples-passed report pairs and the queries' pairs.
namespace {
constexpr u32 kOcclusionPairs = 4096;  // ~100 queries a frame: a pair is handed out again ~40 frames later
std::unique_ptr<plume::RenderQueryPool> g_occlusion_pool;           // render thread
std::atomic<const volatile uint64_t *> g_occlusion_words{nullptr};  // its memory (CPU uncached), 2 words a report
std::atomic<bool> g_occlusion_pool_asked{false};
std::mutex g_occlusion_mutex;
struct OcclusionPair {
  u32 pair = 0;
  bool ended = false;
};
std::unordered_map<u32, OcclusionPair> g_occlusion_queries;  // by query object; g_occlusion_mutex
u32 g_occlusion_next = 0;
std::atomic<uint64_t> g_occlusion_counts[4];  // answered with a count above 0, with 0, not in yet, without a pair
}  // namespace
bool g_occlusion_query_open = false;  // render thread: between a BEGIN and its END (draw.cpp keeps such draws)

bool RealOcclusionOn() {
#if defined(PLUME_DEKO3D)
  static const bool on = REXCVAR_GET(gears_occlusion_real) && IsDeko3D();
  return on;
#else
  return false;
#endif
}

namespace {
void OcclusionReportLocked(u32 index) {
#if defined(PLUME_DEKO3D)
  VideoState &s = State();
  // gears-nx (2026-11-27): through the record wrapper. With the base's deko3d command stage (port 251) the list is the
  // stage's proxy: plume's own call on it aborted deko3d at the first query (emitBarrier on a list that is not one).
  if (s.command_list && g_occlusion_pool)
    banjo::renut_gpu::record::ReportCounter(s.command_list, g_occlusion_pool.get(), index, 2);  // DkCounter_SamplesPassed
#else
  (void)index;
#endif
}
}  // namespace

// D3DQuery_Issue(query, flags), on the game's thread, after the game's own: BEGIN (flags bit 2) hands the query a pair
// and queues its first report, END (bit 1) its second; the draws between went into the stream in between (the deferred
// Begin*Vertices ones are flushed first).
void NoteOcclusionIssue(u32 query, u32 flags) {
  if (!RealOcclusionOn())
    return;
  const u8 *q = GuestPtr<u8>(query);
  if (!q || QueryBe(q + 4) != 9 || !(flags & 3))
    return;
  const u32 device_va = QueryBe(q);
  if (IsRecordingCommandBuffer(device_va))
    return;
  const volatile uint64_t *words = g_occlusion_words.load(std::memory_order_acquire);
  if (!words) {
    if (!g_occlusion_pool_asked.exchange(true)) {
      render_thread::Queue([] {
        VideoState &s = State();
        g_occlusion_pool = s.device ? s.device->createQueryPool(kOcclusionPairs * 2) : nullptr;
#if defined(PLUME_DEKO3D)
        if (g_occlusion_pool)
          g_occlusion_words.store(plume::Deko3DQueryPoolWords(g_occlusion_pool.get()), std::memory_order_release);
#endif
        RGPU_INFO("[gears] occlusion queries: a ring of {} report pairs {} (gears_occlusion_real)", kOcclusionPairs,
                  g_occlusion_pool ? "made" : "NOT made");
      });
    }
    return;
  }
  FlushDeferredVertices(device_va);
  u32 index;
  {
    std::lock_guard lock(g_occlusion_mutex);
    if (flags & 2) {  // BEGIN
      const u32 pair = g_occlusion_next++ % kOcclusionPairs;
      auto *w = const_cast<uint64_t *>(words) + size_t(pair) * 4;  // both reports' value and timestamp words
      w[0] = w[1] = w[2] = w[3] = 0;
      g_occlusion_queries[query] = OcclusionPair{pair, false};
      index = pair * 2;
    } else {  // END
      const auto it = g_occlusion_queries.find(query);
      if (it == g_occlusion_queries.end() || it->second.ended)
        return;
      it->second.ended = true;
      index = it->second.pair * 2 + 1;
    }
  }
  const bool begin = (flags & 2) != 0;
  render_thread::Queue([index, begin] {
    OcclusionReportLocked(index);
    g_occlusion_query_open = begin;
  });
}

// The samples GetData reads for an issued query: the GPU's count once both reports are in, else the fallback.
u32 OcclusionSamples(u32 query, u32 fallback) {
  if (!RealOcclusionOn())
    return fallback;
  const volatile uint64_t *words = g_occlusion_words.load(std::memory_order_acquire);
  u32 pair = 0;
  bool have = false;
  {
    std::lock_guard lock(g_occlusion_mutex);
    const auto it = g_occlusion_queries.find(query);
    if (it != g_occlusion_queries.end() && it->second.ended) {
      pair = it->second.pair;
      have = true;
    }
  }
  u32 samples = fallback;
  if (!have || !words) {
    g_occlusion_counts[3].fetch_add(1, std::memory_order_relaxed);
  } else {
    const volatile uint64_t *w = words + size_t(pair) * 4;
    if (w[1] && w[3]) {
      const uint64_t a = w[0], b = w[2];
      samples = b >= a ? u32(std::min<uint64_t>(b - a, 0xFFFFFFFFull)) : fallback;
      g_occlusion_counts[samples ? 0 : 1].fetch_add(1, std::memory_order_relaxed);
    } else {
      g_occlusion_counts[2].fetch_add(1, std::memory_order_relaxed);
    }
  }
  static std::atomic<uint32_t> calls{0};
  if ((calls.fetch_add(1, std::memory_order_relaxed) + 1) % 5000 == 0)
    RGPU_INFO("[gears] occlusion queries (gears_occlusion_real), so far: {} answered with the GPU's count ({} of them 0 "
              "samples: culled), {} not in yet (visible), {} without a pair (visible)",
              g_occlusion_counts[0].load() + g_occlusion_counts[1].load(), g_occlusion_counts[1].load(),
              g_occlusion_counts[2].load(), g_occlusion_counts[3].load());
  return samples;
}

bool AnswerOcclusionQuery(u32 query) {
  if (!banjo::renut_gpu::OcclusionQueriesOn())
    return false;
  // gears-nx (2026-11-19): the query object as XDK 2.0.3529's D3DQuery_Issue (sub_82242AC0) and GetData (sub_82242CC0)
  // lay it out, a word earlier than Blur's: type at +4, the state at +16 (Issue(END) stores 1, BEGIN 2; no issued bit),
  // the fence at +20, the sample-block pointers from +24 and their number at +144. GetData reads END's ZPass words at
  // +16 / +20 less BEGIN's at +48 / +52 of each block, so the block written below still reads 1000.
  constexpr u32 kQueryState = 16, kQueryFence = 20, kQueryBlocks = 24, kQueryBlockCount = 144;
  u8 *q = GuestPtr<u8>(query);
  {
    // gears-nx (2026-11-20, the blood pools that vanish with the camera): GetData's calls by query type and state.
    static uint32_t calls = 0, by_state[4] = {}, other_type = 0;
    const u32 type = q ? QueryBe(q + 4) : 0, state = q ? QueryBe(q + kQueryState) : 3;
    ++calls;
    if (type != 9)
      ++other_type;
    else
      ++by_state[std::min<u32>(state, 3)];
    if (calls % 5000 == 0)
      RGPU_INFO("[gears] occlusion GetData calls: {} (type 9: state 0 {}, END {}, BEGIN {}, other {}; other types {})",
                calls, by_state[0], by_state[1], by_state[2], by_state[3], other_type);
  }
  if (!q || QueryBe(q + 4) != 9 || QueryBe(q + kQueryState) != 1)
    return false;
  const u32 blocks = std::min<u32>(QueryBe(q + kQueryBlockCount), 30);
  // gears-nx (2026-11-20): gears_occlusion_fake_samples, or the GPU's count (gears_occlusion_real).
  static const u32 fake = u32(REXCVAR_GET(gears_occlusion_fake_samples));
  u32 samples = OcclusionSamples(query, fake);
  bool answered = false;
  for (u32 i = 0; i < blocks; ++i) {
    const u32 pointer = QueryBe(q + kQueryBlocks + 4 * i);
    if (!pointer)
      continue;
    // Every issued query, not only blocks holding the sentinel (under Renut they hold zeros or leftover memory): the
    // reference's answer for every query is 1000 passed.
    u8 *block = GuestPhysicalPtr<u8>(QueryBlockPhysical(pointer));
    std::memset(block, 0, 64);
    QueryLe(block + 0, samples);   // Total_A
    QueryLe(block + 16, samples);  // ZPass_A
    samples = 0;  // gears-nx: the later blocks add nothing (the count is the first block's)
    answered = true;
  }
  if (answered) {
    std::memset(q + kQueryFence, 0, 4);
    static uint32_t logged = 0;
    if (logged++ < 4)
      RGPU_INFO("[renut] occlusion query {:08X}: {} block(s) answered with {} samples passed, as the reference's GPU "
                "does (blur_renut_occlusion_queries)", query, blocks, kQueryFakeSamples);
  }
  return answered;
}
}  // namespace renut::gpu::native

// blur-nx (2026-11-10/11, port 76; its key 213): D3DQuery_GetData(query, data, size, flags) at the game's own address:
// the answer above, then the game's GetData (its __imp__), whose result the game gets. Under the emulated renderer the
// game's GetData alone (BANJO_RENUT_HOOK). One line in the hook list: RENUT_D3DQUERY_GETDATA_HOOK(sub_8224CD70);
// (blur-nx's address; the base registers none, see AnswerOcclusionQuery).
#define RENUT_D3DQUERY_GETDATA_HOOK(subroutine)                                                                   \
  REX_IMPORT(__imp__##subroutine, renut_query_get_data_original_##subroutine, u32(u32, u32, u32, u32));          \
  static u32 renut_query_get_data_##subroutine(u32 query, u32 data, u32 size, u32 flags) {                        \
    ::renut::gpu::native::AnswerOcclusionQuery(query);                                                            \
    return renut_query_get_data_original_##subroutine(query, data, size, flags);                                  \
  }                                                                                                               \
  BANJO_RENUT_HOOK(subroutine, renut_query_get_data_##subroutine)

// gears-nx (2026-11-19): Gears' D3DQuery_GetData (sub_82242CC0: type 9 / 10 at +4, the 0xFFFFFEED sentinel; UE3's
// occlusion query result sub_825BA700 calls it with D3DGETDATA_FLUSH), AnswerOcclusionQuery at XDK 2.0.3529's layout.
RENUT_D3DQUERY_GETDATA_HOOK(sub_82242CC0);

// gears-nx (2026-11-20, gears_occlusion_real): Gears' D3DQuery_Issue (sub_82242AC0: the device at query +0, flags bit 2
// BEGIN, bit 1 END), the game's own first, then the query's report into the render thread's stream.
REX_IMPORT(__imp__sub_82242AC0, renut_query_issue_original, void(u32, u32));
static void renut_query_issue(u32 query, u32 flags) {
  renut_query_issue_original(query, flags);
  ::renut::gpu::native::NoteOcclusionIssue(query, flags);
}
BANJO_RENUT_HOOK(sub_82242AC0, renut_query_issue);

// Render states, by their index in N&B's table (off_82E506F0).
BANJO_RENUT_HOOK(sub_8223B590, SetRenderStateHook<10>);  // D3DDevice_SetRenderState_ZEnable  // katamari-nx: N&B sub_82635740, render state 10 setter (state tables, this game index 10)  // gears-nx: renderstate state 10 setter (state table) (katamari sub_824DC2F8)
BANJO_RENUT_HOOK(sub_8223B608, SetRenderStateHook<11>);  // D3DDevice_SetRenderState_ZFunc  // katamari-nx: N&B sub_821CB040, render state 11 setter (state tables, this game index 11)  // gears-nx: renderstate state 11 setter (state table) (katamari sub_824DC368)
BANJO_RENUT_HOOK(sub_8223B5D8, SetRenderStateHook<12>);  // D3DDevice_SetRenderState_ZWriteEnable  // katamari-nx: N&B sub_82635780, render state 12 setter (state tables, this game index 12)  // gears-nx: renderstate state 12 setter (state table) (katamari sub_824DC338)
BANJO_RENUT_HOOK(sub_8223AF48, SetRenderStateHook<13>);  // D3DDevice_SetRenderState_FillMode  // katamari-nx: N&B sub_8225D148, render state 13 setter (state tables, this game index 13)  // gears-nx: renderstate state 13 setter (state table) (katamari sub_824DBBD8)
BANJO_RENUT_HOOK(sub_8223AF18, SetRenderStateHook<14>);  // D3DDevice_SetRenderState_CullMode  // katamari-nx: N&B sub_8225D168, render state 14 setter (state tables, this game index 14)  // gears-nx: renderstate state 14 setter (state table) (katamari sub_824DBBA8)
BANJO_RENUT_HOOK(sub_8223AFB8, SetRenderStateHook<15>);  // D3DDevice_SetRenderState_AlphaBlendEnable  // katamari-nx: N&B sub_821F9748, render state 15 setter (state tables, this game index 15)  // gears-nx: renderstate state 15 setter (state table) (katamari sub_824DBC40)
BANJO_RENUT_HOOK(sub_8223B348, SetRenderStateHook<16>);  // D3DDevice_SetRenderState_SeparateAlphaBlendEnable  // katamari-nx: N&B sub_821F96C0, render state 16 setter (state tables, this game index 16)  // gears-nx: renderstate state 16 setter (state table) (katamari sub_824DBFD0)
BANJO_RENUT_HOOK(sub_8223B478, SetRenderStateHook<17>);  // D3DDevice_SetRenderState_BlendFactor  // katamari-nx: N&B sub_8223D118, render state 17 setter (state tables, this game index 17)  // gears-nx: renderstate state 17 setter (state table) (katamari sub_824DC100)
BANJO_RENUT_HOOK(sub_8223B0D8, SetRenderStateHook<18>);  // D3DDevice_SetRenderState_SrcBlend  // katamari-nx: N&B sub_821FF1D0, render state 18 setter (state tables, this game index 18)  // gears-nx: renderstate state 18 setter (state table) (katamari sub_824DBD60)
BANJO_RENUT_HOOK(sub_8223B168, SetRenderStateHook<19>);  // D3DDevice_SetRenderState_DestBlend  // katamari-nx: N&B sub_821FF8D8, render state 19 setter (state tables, this game index 19)  // gears-nx: renderstate state 19 setter (state table) (katamari sub_824DBDF0)
BANJO_RENUT_HOOK(sub_8223B048, SetRenderStateHook<20>);  // D3DDevice_SetRenderState_BlendOp  // katamari-nx: N&B sub_821F54F0, render state 20 setter (state tables, this game index 20)  // gears-nx: renderstate state 20 setter (state table) (katamari sub_824DBCD0)
BANJO_RENUT_HOOK(sub_8223B268, SetRenderStateHook<21>);  // D3DDevice_SetRenderState_SrcBlendAlpha  // katamari-nx: N&B sub_82235CD8, render state 21 setter (state tables, this game index 21)  // gears-nx: renderstate state 21 setter (state table) (katamari sub_824DBEF0)
BANJO_RENUT_HOOK(sub_8223B2D8, SetRenderStateHook<22>);  // D3DDevice_SetRenderState_DestBlendAlpha  // katamari-nx: N&B sub_821EFB00, render state 22 setter (state tables, this game index 22)  // gears-nx: renderstate state 22 setter (state table) (katamari sub_824DBF60)
BANJO_RENUT_HOOK(sub_8223B1F8, SetRenderStateHook<23>);  // D3DDevice_SetRenderState_BlendOpAlpha  // katamari-nx: N&B sub_821EE830, render state 23 setter (state tables, this game index 23)  // gears-nx: renderstate state 23 setter (state table) (katamari sub_824DBE80)
BANJO_RENUT_HOOK(sub_8223AF78, SetRenderStateHook<24>);  // D3DDevice_SetRenderState_AlphaTestEnable  // katamari-nx: N&B sub_82635498, render state 24 setter (state tables, this game index 24)  // gears-nx: renderstate state 24 setter (state table) (katamari sub_824DBC08)
BANJO_RENUT_HOOK(sub_8223B3E0, SetRenderStateHook<25>);  // D3DDevice_SetRenderState_AlphaRef  // katamari-nx: N&B sub_82635550, render state 25 setter (state tables, this game index 25)  // gears-nx: renderstate state 25 setter (state table) (katamari sub_824DC068)
BANJO_RENUT_HOOK(sub_8223B448, SetRenderStateHook<26>);  // D3DDevice_SetRenderState_AlphaFunc  // katamari-nx: N&B sub_826355B8, render state 26 setter (state tables, this game index 26)  // gears-nx: renderstate state 26 setter (state table) (katamari sub_824DC0D0)
BANJO_RENUT_HOOK(sub_8223B648, SetRenderStateHook<27>);  // D3DDevice_SetRenderState_StencilEnable  // katamari-nx: N&B sub_826357C0, render state 27 setter (state tables, this game index 27)  // gears-nx: renderstate state 27 setter (state table) (katamari sub_824DC3A0)
BANJO_RENUT_HOOK(sub_8223B690, SetRenderStateHook<28>);  // D3DDevice_SetRenderState_TwoSidedStencilMode  // katamari-nx: N&B sub_82635800, render state 28 setter (state tables, this game index 28)  // gears-nx: renderstate state 28 setter (state table) (katamari sub_824DC3E0)
BANJO_RENUT_HOOK(sub_8223B700, SetRenderStateHook<29>);  // D3DDevice_SetRenderState_StencilFail  // katamari-nx: N&B sub_82635868, render state 29 setter (state tables, this game index 29)  // gears-nx: renderstate state 29 setter (state table) (katamari sub_824DC448)
BANJO_RENUT_HOOK(sub_8223B740, SetRenderStateHook<30>);  // D3DDevice_SetRenderState_StencilZFail  // katamari-nx: N&B sub_826358A0, render state 30 setter (state tables, this game index 30)  // gears-nx: renderstate state 30 setter (state table) (katamari sub_824DC480)
BANJO_RENUT_HOOK(sub_8223B780, SetRenderStateHook<31>);  // D3DDevice_SetRenderState_StencilPass  // katamari-nx: N&B sub_826358D8, render state 31 setter (state tables, this game index 31)  // gears-nx: renderstate state 31 setter (state table) (katamari sub_824DC4B8)
BANJO_RENUT_HOOK(sub_8223B6D0, SetRenderStateHook<32>);  // D3DDevice_SetRenderState_StencilFunc  // katamari-nx: N&B sub_82635838, render state 32 setter (state tables, this game index 32)  // gears-nx: renderstate state 32 setter (state table) (katamari sub_824DC418)
BANJO_RENUT_HOOK(sub_8223B890, SetRenderStateHook<33>);  // D3DDevice_SetRenderState_StencilRef  // katamari-nx: N&B sub_826359D8, render state 33 setter (state tables, this game index 33)  // gears-nx: renderstate state 33 setter (state table) (katamari sub_824DC5B8)
BANJO_RENUT_HOOK(sub_8223B8B0, SetRenderStateHook<34>);  // D3DDevice_SetRenderState_StencilMask  // katamari-nx: N&B sub_826359F8, render state 34 setter (state tables, this game index 34)  // gears-nx: renderstate state 34 setter (state table) (katamari sub_824DC5D8)
BANJO_RENUT_HOOK(sub_8223B8D0, SetRenderStateHook<35>);  // D3DDevice_SetRenderState_StencilWriteMask  // katamari-nx: N&B sub_82635A18, render state 35 setter (state tables, this game index 35)  // gears-nx: renderstate state 35 setter (state table) (katamari sub_824DC5F8)
BANJO_RENUT_HOOK(sub_8223B7E0, SetRenderStateHook<36>);  // D3DDevice_SetRenderState_CCWStencilFail  // katamari-nx: N&B sub_82635938, render state 36 setter (state tables, this game index 36)  // gears-nx: renderstate state 36 setter (state table) (katamari sub_824DC518)
BANJO_RENUT_HOOK(sub_8223B820, SetRenderStateHook<37>);  // D3DDevice_SetRenderState_CCWStencilZFail  // katamari-nx: N&B sub_82635970, render state 37 setter (state tables, this game index 37)  // gears-nx: renderstate state 37 setter (state table) (katamari sub_824DC550)
BANJO_RENUT_HOOK(sub_8223B860, SetRenderStateHook<38>);  // D3DDevice_SetRenderState_CCWStencilPass  // katamari-nx: N&B sub_826359A8, render state 38 setter (state tables, this game index 38)  // gears-nx: renderstate state 38 setter (state table) (katamari sub_824DC588)
BANJO_RENUT_HOOK(sub_8223B7B0, SetRenderStateHook<39>);  // D3DDevice_SetRenderState_CCWStencilFunc  // katamari-nx: N&B sub_82635908, render state 39 setter (state tables, this game index 39)  // gears-nx: renderstate state 39 setter (state table) (katamari sub_824DC4E8)
BANJO_RENUT_HOOK(sub_8223B8F0, SetRenderStateHook<40>);  // D3DDevice_SetRenderState_CCWStencilRef  // katamari-nx: N&B sub_82635A38, render state 40 setter (state tables, this game index 40)  // gears-nx: renderstate state 40 setter (state table) (katamari sub_824DC618)
BANJO_RENUT_HOOK(sub_8223B910, SetRenderStateHook<41>);  // D3DDevice_SetRenderState_CCWStencilMask  // katamari-nx: N&B sub_82635A58, render state 41 setter (state tables, this game index 41)  // gears-nx: renderstate state 41 setter (state table) (katamari sub_824DC638)
BANJO_RENUT_HOOK(sub_8223B930, SetRenderStateHook<42>);  // D3DDevice_SetRenderState_CCWStencilWriteMask  // katamari-nx: N&B sub_82635A78, render state 42 setter (state tables, this game index 42)  // gears-nx: renderstate state 42 setter (state table) (katamari sub_824DC658)
BANJO_RENUT_HOOK(sub_8223B950, SetRenderStateHook<43>);  // D3DDevice_SetRenderState_ClipPlaneEnable  // katamari-nx: N&B sub_8225D188, render state 43 setter (state tables, this game index 43)  // gears-nx: renderstate state 43 setter (state table) (katamari sub_824DC678)
BANJO_RENUT_HOOK(sub_8223BC68, SetRenderStateHook<44>);  // D3DDevice_SetRenderState_PointSize  // katamari-nx: N&B sub_82635CC0, render state 44 setter (state tables, this game index 44)  // gears-nx: renderstate state 44 setter (state table) (katamari sub_824DC9A0)
BANJO_RENUT_HOOK(sub_8223BCC8, SetRenderStateHook<45>);  // D3DDevice_SetRenderState_PointSizeMin  // katamari-nx: N&B sub_82635D20, render state 45 setter (state tables, this game index 45)  // gears-nx: renderstate state 45 setter (state table) (katamari sub_824DCA00)
BANJO_RENUT_HOOK(sub_8223BC58, SetRenderStateHook<46>);  // D3DDevice_SetRenderState_PointSpriteEnable  // katamari-nx: N&B sub_82635CB0, render state 46 setter (state tables, this game index 46)  // gears-nx: renderstate state 46 setter (state table) (katamari sub_824DC990)
BANJO_RENUT_HOOK(sub_8223BD20, SetRenderStateHook<47>);  // D3DDevice_SetRenderState_PointSizeMax  // katamari-nx: N&B sub_822371C0, render state 47 setter (state tables, this game index 47)  // gears-nx: renderstate state 47 setter (state table) (katamari sub_824DCA58)
BANJO_RENUT_HOOK(sub_8223BB28, SetRenderStateHook<48>);  // D3DDevice_SetRenderState_MultiSampleAntiAlias  // katamari-nx: N&B sub_82635B98, render state 48 setter (state tables, this game index 48)  // gears-nx: renderstate state 48 setter (state table) (katamari sub_824DC840)
BANJO_RENUT_HOOK(sub_8223BB58, SetRenderStateHook<49>);  // D3DDevice_SetRenderState_MultiSampleMask  // katamari-nx: N&B sub_82635BC8, render state 49 setter (state tables, this game index 49)  // gears-nx: renderstate state 49 setter (state table) (katamari sub_824DC870)
BANJO_RENUT_HOOK(sub_8223B9A0, SetRenderStateHook<50>);  // D3DDevice_SetRenderState_ScissorTestEnable  // katamari-nx: N&B sub_82635AA8, render state 50 setter (state tables, this game index 50)  // gears-nx: renderstate state 50 setter (state table) (katamari sub_824DE720)
BANJO_RENUT_HOOK(sub_8223B9B8, SetRenderStateHook<51>);  // D3DDevice_SetRenderState_SlopeScaleDepthBias  // katamari-nx: N&B sub_82635AC0, render state 51 setter (state tables, this game index 51)  // gears-nx: renderstate state 51 setter (state table) (katamari sub_824DC6D0)
BANJO_RENUT_HOOK(sub_8223BA80, SetRenderStateHook<52>);  // D3DDevice_SetRenderState_DepthBias  // katamari-nx: N&B sub_821CAFA8, render state 52 setter (state tables, this game index 52)  // gears-nx: renderstate state 52 setter (state table) (katamari sub_824DC798)
BANJO_RENUT_HOOK(sub_8223BB78, SetRenderStateHook<53>);  // D3DDevice_SetRenderState_ColorWriteEnable  // katamari-nx: N&B sub_821CAF70, render state 53 setter (state tables, this game index 53)  // gears-nx: renderstate state 53 setter (state table) (katamari sub_824DC890)
BANJO_RENUT_HOOK(sub_8223BBB0, SetRenderStateHook<54>);  // D3DDevice_SetRenderState_ColorWriteEnable1  // katamari-nx: N&B sub_82635BF0, render state 54 setter (state tables, this game index 54)  // gears-nx: renderstate state 54 setter (state table) (katamari sub_824DC8D0)
BANJO_RENUT_HOOK(sub_8223BBE8, SetRenderStateHook<55>);  // D3DDevice_SetRenderState_ColorWriteEnable2  // katamari-nx: N&B sub_82635C30, render state 55 setter (state tables, this game index 55)  // gears-nx: renderstate state 55 setter (state table) (katamari sub_824DC910)
BANJO_RENUT_HOOK(sub_8223BC20, SetRenderStateHook<56>);  // D3DDevice_SetRenderState_ColorWriteEnable3  // katamari-nx: N&B sub_82635C70, render state 56 setter (state tables, this game index 56)  // gears-nx: renderstate state 56 setter (state table) (katamari sub_824DC950)
BANJO_RENUT_HOOK(sub_8223C478, SetRenderStateHook<57>);  // D3DDevice_SetRenderState_TessellationMode  // katamari-nx: N&B sub_826363C8, render state 57 setter (state tables, this game index 57)  // gears-nx: renderstate state 57 setter (state table) (katamari sub_824DD190)
BANJO_RENUT_HOOK(sub_8223C408, SetRenderStateHook<58>);  // D3DDevice_SetRenderState_MinTessellationLevel  // katamari-nx: N&B sub_82636358, render state 58 setter (state tables, this game index 58)  // gears-nx: renderstate state 58 setter (state table) (katamari sub_824DD120)
BANJO_RENUT_HOOK(sub_8223C440, SetRenderStateHook<59>);  // D3DDevice_SetRenderState_MaxTessellationLevel  // katamari-nx: N&B sub_82636390, render state 59 setter (state tables, this game index 59)  // gears-nx: renderstate state 59 setter (state table) (katamari sub_824DD158)
BANJO_RENUT_HOOK(sub_8223BD78, SetRenderStateHook<60>);  // D3DDevice_SetRenderState_Wrap0  // katamari-nx: N&B sub_82635D88, render state 60 setter (state tables, this game index 60)  // gears-nx: renderstate state 60 setter (state table) (katamari sub_824DCAB0)
BANJO_RENUT_HOOK(sub_8223BDA0, SetRenderStateHook<61>);  // D3DDevice_SetRenderState_Wrap1  // katamari-nx: N&B sub_82635DA8, render state 61 setter (state tables, this game index 61)  // gears-nx: renderstate state 61 setter (state table) (katamari sub_824DCAD0)
BANJO_RENUT_HOOK(sub_8223BDD0, SetRenderStateHook<62>);  // D3DDevice_SetRenderState_Wrap2  // katamari-nx: N&B sub_82635DD0, render state 62 setter (state tables, this game index 62)  // gears-nx: renderstate state 62 setter (state table) (katamari sub_824DCAF8)
BANJO_RENUT_HOOK(sub_8223BE00, SetRenderStateHook<63>);  // D3DDevice_SetRenderState_Wrap3  // katamari-nx: N&B sub_82635DF8, render state 63 setter (state tables, this game index 63)  // gears-nx: renderstate state 63 setter (state table) (katamari sub_824DCB20)
BANJO_RENUT_HOOK(sub_8223BE30, SetRenderStateHook<64>);  // D3DDevice_SetRenderState_Wrap4  // katamari-nx: N&B sub_82635E20, render state 64 setter (state tables, this game index 64)  // gears-nx: renderstate state 64 setter (state table) (katamari sub_824DCB48)
BANJO_RENUT_HOOK(sub_8223BE60, SetRenderStateHook<65>);  // D3DDevice_SetRenderState_Wrap5  // katamari-nx: N&B sub_82635E48, render state 65 setter (state tables, this game index 65)  // gears-nx: renderstate state 65 setter (state table) (katamari sub_824DCB70)
BANJO_RENUT_HOOK(sub_8223BE90, SetRenderStateHook<66>);  // D3DDevice_SetRenderState_Wrap6  // katamari-nx: N&B sub_82635E70, render state 66 setter (state tables, this game index 66)  // gears-nx: renderstate state 66 setter (state table) (katamari sub_824DCB98)
BANJO_RENUT_HOOK(sub_8223BEC0, SetRenderStateHook<67>);  // D3DDevice_SetRenderState_Wrap7  // katamari-nx: N&B sub_82635E98, render state 67 setter (state tables, this game index 67)  // gears-nx: renderstate state 67 setter (state table) (katamari sub_824DCBC0)
BANJO_RENUT_HOOK(sub_8223BEE8, SetRenderStateHook<68>);  // D3DDevice_SetRenderState_Wrap8  // katamari-nx: N&B sub_82635EB8, render state 68 setter (state tables, this game index 68)  // gears-nx: renderstate state 68 setter (state table) (katamari sub_824DCBE0)
BANJO_RENUT_HOOK(sub_8223BF10, SetRenderStateHook<69>);  // D3DDevice_SetRenderState_Wrap9  // katamari-nx: N&B sub_82635ED8, render state 69 setter (state tables, this game index 69)  // gears-nx: renderstate state 69 setter (state table) (katamari sub_824DCC00)
BANJO_RENUT_HOOK(sub_8223BF40, SetRenderStateHook<70>);  // D3DDevice_SetRenderState_Wrap10  // katamari-nx: N&B sub_82635F00, render state 70 setter (state tables, this game index 70)  // gears-nx: renderstate state 70 setter (state table) (katamari sub_824DCC28)
BANJO_RENUT_HOOK(sub_8223BF70, SetRenderStateHook<71>);  // D3DDevice_SetRenderState_Wrap11  // katamari-nx: N&B sub_82635F28, render state 71 setter (state tables, this game index 71)  // gears-nx: renderstate state 71 setter (state table) (katamari sub_824DCC50)
BANJO_RENUT_HOOK(sub_8223BFA0, SetRenderStateHook<72>);  // D3DDevice_SetRenderState_Wrap12  // katamari-nx: N&B sub_82635F50, render state 72 setter (state tables, this game index 72)  // gears-nx: renderstate state 72 setter (state table) (katamari sub_824DCC78)
BANJO_RENUT_HOOK(sub_8223BFD0, SetRenderStateHook<73>);  // D3DDevice_SetRenderState_Wrap13  // katamari-nx: N&B sub_82635F78, render state 73 setter (state tables, this game index 73)  // gears-nx: renderstate state 73 setter (state table) (katamari sub_824DCCA0)
BANJO_RENUT_HOOK(sub_8223C000, SetRenderStateHook<74>);  // D3DDevice_SetRenderState_Wrap14  // katamari-nx: N&B sub_82635FA0, render state 74 setter (state tables, this game index 74)  // gears-nx: renderstate state 74 setter (state table) (katamari sub_824DCCC8)
BANJO_RENUT_HOOK(sub_8223C030, SetRenderStateHook<75>);  // D3DDevice_SetRenderState_Wrap15  // katamari-nx: N&B sub_82635FC8, render state 75 setter (state tables, this game index 75)  // gears-nx: renderstate state 75 setter (state table) (katamari sub_824DCCF0)
BANJO_RENUT_HOOK(sub_8223C0F8, SetRenderStateHook<76>);  // D3DDevice_SetRenderState_ViewportEnable  // katamari-nx: N&B sub_821D53E8, render state 76 setter (state tables, this game index 76)  // gears-nx: renderstate state 76 setter (state table) (katamari sub_824DCE10)
BANJO_RENUT_HOOK(sub_8223C148, SetRenderStateHook<77>);  // D3DDevice_SetRenderState_HighPrecisionBlendEnable  // katamari-nx: N&B sub_826360F8, render state 77 setter (state tables, this game index 77)  // gears-nx: renderstate state 77 setter (state table) (katamari sub_824DCE60)
BANJO_RENUT_HOOK(sub_8223C1F8, SetRenderStateHook<78>);  // D3DDevice_SetRenderState_HighPrecisionBlendEnable1  // katamari-nx: N&B sub_82636190, render state 78 setter (state tables, this game index 78)  // gears-nx: renderstate state 78 setter (state table) (katamari sub_824DCF10)
BANJO_RENUT_HOOK(sub_8223C2A8, SetRenderStateHook<79>);  // D3DDevice_SetRenderState_HighPrecisionBlendEnable2  // katamari-nx: N&B sub_82636228, render state 79 setter (state tables, this game index 79)  // gears-nx: renderstate state 79 setter (state table) (katamari sub_824DCFC0)
BANJO_RENUT_HOOK(sub_8223C358, SetRenderStateHook<80>);  // D3DDevice_SetRenderState_HighPrecisionBlendEnable3  // katamari-nx: N&B sub_826362C0, render state 80 setter (state tables, this game index 80)  // gears-nx: renderstate state 80 setter (state table) (katamari sub_824DD070)
BANJO_RENUT_HOOK(sub_8223C4B0, SetRenderStateHook<81>);  // D3DDevice_SetRenderState_HalfPixelOffset  // katamari-nx: N&B sub_82636400, render state 81 setter (state tables, this game index 81)  // gears-nx: renderstate state 81 setter (state table) (katamari sub_824DD1C8)
BANJO_RENUT_HOOK(sub_8223C4E8, SetRenderStateHook<82>);  // D3DDevice_SetRenderState_PrimitiveResetEnable  // katamari-nx: N&B sub_82636438, render state 82 setter (state tables, this game index 82)  // gears-nx: renderstate state 82 setter (state table) (katamari sub_824DD200)
BANJO_RENUT_HOOK(sub_8223C518, SetRenderStateHook<83>);  // D3DDevice_SetRenderState_PrimitiveResetIndex  // katamari-nx: N&B sub_82636468, render state 83 setter (state tables, this game index 83)  // gears-nx: renderstate state 83 setter (state table) (katamari sub_824DD230)
BANJO_RENUT_HOOK(sub_8223C538, SetRenderStateHook<84>);  // D3DDevice_SetRenderState_AlphaToMaskEnable  // katamari-nx: N&B sub_82636490, render state 84 setter (state tables, this game index 84)  // gears-nx: renderstate state 84 setter (state table) (katamari sub_824DD258)
BANJO_RENUT_HOOK(sub_8223C568, SetRenderStateHook<85>);  // D3DDevice_SetRenderState_AlphaToMaskOffsets  // katamari-nx: N&B sub_826364C0, render state 85 setter (state tables, this game index 85)  // gears-nx: renderstate state 85 setter (state table) (katamari sub_824DD288)
BANJO_RENUT_HOOK(sub_8223C5A0, SetRenderStateHook<86>);  // D3DDevice_SetRenderState_GuardBand_X  // katamari-nx: N&B sub_826364E8, render state 86 setter (state tables, this game index 86)  // gears-nx: renderstate state 86 setter (state table) (katamari sub_824DD2C0)
BANJO_RENUT_HOOK(sub_8223C5D0, SetRenderStateHook<87>);  // D3DDevice_SetRenderState_GuardBand_Y  // katamari-nx: N&B sub_82636518, render state 87 setter (state tables, this game index 87)  // gears-nx: renderstate state 87 setter (state table) (katamari sub_824DD2F0)
BANJO_RENUT_HOOK(sub_8223C600, SetRenderStateHook<88>);  // D3DDevice_SetRenderState_DiscardBand_X  // katamari-nx: N&B sub_82636548, render state 88 setter (state tables, this game index 88)  // gears-nx: renderstate state 88 setter (state table) (katamari sub_824DD320)
BANJO_RENUT_HOOK(sub_8223C628, SetRenderStateHook<89>);  // D3DDevice_SetRenderState_DiscardBand_Y  // katamari-nx: N&B sub_82636570, render state 89 setter (state tables, this game index 89)  // gears-nx: renderstate state 89 setter (state table) (katamari sub_824DD348)
BANJO_RENUT_HOOK(sub_8223C690, SetRenderStateHook<90>);  // D3DDevice_SetRenderState_HiStencilEnable  // katamari-nx: N&B sub_826365E0, render state 90 setter (state tables, this game index 90)  // gears-nx: renderstate state 90 setter (state table) (katamari sub_824DD410)
BANJO_RENUT_HOOK(sub_8223C6C0, SetRenderStateHook<91>);  // D3DDevice_SetRenderState_HiStencilWriteEnable  // katamari-nx: N&B sub_82636610, render state 91 setter (state tables, this game index 91)  // gears-nx: renderstate state 91 setter (state table) (katamari sub_824DD440)
BANJO_RENUT_HOOK(sub_8223C6F0, SetRenderStateHook<92>);  // D3DDevice_SetRenderState_HiStencilFunc  // katamari-nx: N&B sub_82636640, render state 92 setter (state tables, this game index 92)  // gears-nx: renderstate state 92 setter (state table) (katamari sub_824DD470)
BANJO_RENUT_HOOK(sub_8223C720, SetRenderStateHook<93>);  // D3DDevice_SetRenderState_HiStencilRef  // katamari-nx: N&B sub_82636670, render state 93 setter (state tables, this game index 93)  // gears-nx: renderstate state 93 setter (state table) (katamari sub_824DD4A0)
BANJO_RENUT_HOOK(sub_8223C740, SetRenderStateHook<94>);  // D3DDevice_SetRenderState_PresentInterval  // katamari-nx: N&B sub_82636690, render state 94 setter (state tables, this game index 94)  // gears-nx: renderstate state 94 setter (state table) (katamari sub_824DD4C0)
BANJO_RENUT_HOOK(sub_8223C750, SetRenderStateHook<95>);  // D3DDevice_SetRenderState_PresentImmediateThreshold  // katamari-nx: N&B sub_826366A0, render state 95 setter (state tables, this game index 95)  // gears-nx: renderstate state 95 setter (state table) (katamari sub_824DD4D0)
BANJO_RENUT_HOOK(sub_8223C658, SetRenderStateHook<96>);  // D3DDevice_SetRenderState_HiZEnable  // katamari-nx: N&B sub_826365A0, render state 96 setter (state tables, this game index 96)  // gears-nx: renderstate state 96 setter (state table) (katamari sub_824DD378)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DD3A8, SetRenderStateHook<97>);  // D3DDevice_SetRenderState_HiZWriteEnable  // katamari-nx: N&B sub_82257938, render state 97 setter (state tables, this game index 97)  // gears-nx: unhooked: renderstate state 97 is not in XDK 2.0.3529 (katamari sub_824DD3A8)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC220, SetRenderStateHook<98>);  // D3DDevice_SetRenderState_LastPixel  // katamari-nx: N&B sub_82635660, render state 98 setter (state tables, this game index 98)  // gears-nx: unhooked: renderstate state 98 is not in XDK 2.0.3529 (katamari sub_824DC220)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC258, SetRenderStateHook<99>);  // D3DDevice_SetRenderState_LineWidth  // katamari-nx: N&B sub_82635698, render state 99 setter (state tables, this game index 99)  // gears-nx: unhooked: renderstate state 99 is not in XDK 2.0.3529 (katamari sub_824DC258)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC2C8, SetRenderStateHook<100>);  // D3DDevice_SetRenderState_Buffer2Frames  // katamari-nx: N&B sub_82635710, render state 100 setter (state tables, this game index 100)  // gears-nx: unhooked: renderstate state 100 is not in XDK 2.0.3529 (katamari sub_824DC2C8)

// Sampler states, by their index in N&B's table (off_82E50BD0).
BANJO_RENUT_HOOK(sub_8223CEA0, SetSamplerStateHook<0>);  // D3DDevice_SetSamplerState_AddressU  // katamari-nx: N&B sub_8224B2C0, sampler state 0 setter (state tables, this game index 0)  // gears-nx: samplerstate state 0 setter (state table) (katamari sub_824DDC30)
BANJO_RENUT_HOOK(sub_8223CEF0, SetSamplerStateHook<1>);  // D3DDevice_SetSamplerState_AddressV  // katamari-nx: N&B sub_821DB8C8, sampler state 1 setter (state tables, this game index 1)  // gears-nx: samplerstate state 1 setter (state table) (katamari sub_824DDC80)
BANJO_RENUT_HOOK(sub_8223CF40, SetSamplerStateHook<2>);  // D3DDevice_SetSamplerState_AddressW  // katamari-nx: N&B sub_82636C30, sampler state 2 setter (state tables, this game index 2)  // gears-nx: samplerstate state 2 setter (state table) (katamari sub_824DDCD0)
BANJO_RENUT_HOOK(sub_8223CE30, SetSamplerStateHook<3>);  // D3DDevice_SetSamplerState_BorderColor  // katamari-nx: N&B sub_82636B90, sampler state 3 setter (state tables, this game index 3)  // gears-nx: samplerstate state 3 setter (state table) (katamari sub_824DDBC0)
BANJO_RENUT_HOOK(sub_8223C8F8, SetSamplerStateHook<4>);  // D3DDevice_SetSamplerState_MagFilter  // katamari-nx: N&B sub_821FE308, sampler state 4 setter (state tables, this game index 4)  // gears-nx: samplerstate state 4 setter (state table) (katamari sub_824DD680)
BANJO_RENUT_HOOK(sub_8223C770, SetSamplerStateHook<5>);  // D3DDevice_SetSamplerState_MinFilter  // katamari-nx: N&B sub_821FE3D0, sampler state 5 setter (state tables, this game index 5)  // gears-nx: samplerstate state 5 setter (state table) (katamari sub_824DD4F0)
BANJO_RENUT_HOOK(sub_8223CA80, SetSamplerStateHook<6>);  // D3DDevice_SetSamplerState_MipFilter  // katamari-nx: N&B sub_8225D108, sampler state 6 setter (state tables, this game index 6)  // gears-nx: samplerstate state 6 setter (state table) (katamari sub_824DD810)
BANJO_RENUT_HOOK(sub_8223CC90, SetSamplerStateHook<7>);  // D3DDevice_SetSamplerState_MipMapLodBias  // katamari-nx: N&B sub_82636A58, sampler state 7 setter (state tables, this game index 7)  // gears-nx: samplerstate state 7 setter (state table) (katamari sub_824DDA20)
BANJO_RENUT_HOOK(sub_8223CD30, SetSamplerStateHook<8>);  // D3DDevice_SetSamplerState_MaxMipLevel  // katamari-nx: N&B sub_821FE6D8, sampler state 8 setter (state tables, this game index 8)  // gears-nx: samplerstate state 8 setter (state table) (katamari sub_824DDAC0)
BANJO_RENUT_HOOK(sub_8223CB70, SetSamplerStateHook<9>);  // D3DDevice_SetSamplerState_MaxAnisotropy  // katamari-nx: N&B sub_82636938, sampler state 9 setter (state tables, this game index 9)  // gears-nx: samplerstate state 9 setter (state table) (katamari sub_824DD900)
BANJO_RENUT_HOOK(sub_8223C9E8, SetSamplerStateHook<10>);  // D3DDevice_SetSamplerState_MagFilterZ  // katamari-nx: N&B sub_826367D8, sampler state 10 setter (state tables, this game index 10)  // gears-nx: samplerstate state 10 setter (state table) (katamari sub_824DD778)
BANJO_RENUT_HOOK(sub_8223C860, SetSamplerStateHook<11>);  // D3DDevice_SetSamplerState_MinFilterZ  // katamari-nx: N&B sub_826366F8, sampler state 11 setter (state tables, this game index 11)  // gears-nx: samplerstate state 11 setter (state table) (katamari sub_824DD5E8)
BANJO_RENUT_HOOK(sub_8223CAD8, SetSamplerStateHook<12>);  // D3DDevice_SetSamplerState_SeparateZFilterEnable  // katamari-nx: N&B sub_82636890, sampler state 12 setter (state tables, this game index 12)  // gears-nx: samplerstate state 12 setter (state table) (katamari sub_824DD868)
BANJO_RENUT_HOOK(sub_8223CDB0, SetSamplerStateHook<13>);  // D3DDevice_SetSamplerState_MinMipLevel  // katamari-nx: N&B sub_82636B10, sampler state 13 setter (state tables, this game index 13)  // gears-nx: samplerstate state 13 setter (state table) (katamari sub_824DDB40)
BANJO_RENUT_HOOK(sub_8223CF90, SetSamplerStateHook<14>);  // D3DDevice_SetSamplerState_TrilinearThreshold  // katamari-nx: N&B sub_82636C80, sampler state 14 setter (state tables, this game index 14)  // gears-nx: samplerstate state 14 setter (state table) (katamari sub_824DDD20)
BANJO_RENUT_HOOK(sub_8223CBE8, SetSamplerStateHook<15>);  // D3DDevice_SetSamplerState_AnisotropyBias  // katamari-nx: N&B sub_826369B0, sampler state 15 setter (state tables, this game index 15)  // gears-nx: samplerstate state 15 setter (state table) (katamari sub_824DD978)
BANJO_RENUT_HOOK(sub_8223CFE8, SetSamplerStateHook<16>);  // D3DDevice_SetSamplerState_HGradientExpBias  // katamari-nx: N&B sub_82636CD8, sampler state 16 setter (state tables, this game index 16)  // gears-nx: samplerstate state 16 setter (state table) (katamari sub_824DDD78)
BANJO_RENUT_HOOK(sub_8223D040, SetSamplerStateHook<17>);  // D3DDevice_SetSamplerState_VGradientExpBias  // katamari-nx: N&B sub_82636D30, sampler state 17 setter (state tables, this game index 17)  // gears-nx: samplerstate state 17 setter (state table) (katamari sub_824DDDD0)
BANJO_RENUT_HOOK(sub_8223D098, SetSamplerStateHook<18>);  // D3DDevice_SetSamplerState_WhiteBorderColorW  // katamari-nx: N&B sub_82636D88, sampler state 18 setter (state tables, this game index 18)  // gears-nx: samplerstate state 18 setter (state table) (katamari sub_824DDE28)
BANJO_RENUT_HOOK(sub_8223D0F0, SetSamplerStateHook<19>);  // D3DDevice_SetSamplerState_PointBorderEnable  // katamari-nx: N&B sub_82636DE0, sampler state 19 setter (state tables, this game index 19)  // gears-nx: samplerstate state 19 setter (state table) (katamari sub_824DDE80)

BANJO_RENUT_HOOK(sub_82232E78, D3DDevice_SetTexture_hook);  // D3DDevice_SetTexture  // katamari-nx: N&B sub_821FE558, signature 0.82 (next 0.39)  // gears-nx: D3DDevice_SetTexture(device, sampler r4, texture r5): `addi r11,r4,3068` -> Textures 0x2FF0 + 4 * sampler, `mulli r11,r4,24` -> the sampler's fetch constant (19 engine calls) (katamari sub_824D2640)
BANJO_RENUT_UNHOOKED_HOOK(sub_824A3D40, D3DDevice_SetTexture_hook);  // D3DDevice_SetTexture_Inline  // katamari-nx: N&B sub_82BF2578, signature 1.00 (next 0.71)  // gears-nx: unhooked (katamari sub_824A3D40)
BANJO_RENUT_HOOK(sub_8223D440, D3DDevice_SetStreamSource_hook);  // D3DDevice_SetStreamSource  // katamari-nx: N&B sub_821F9438, signature 0.83 (next 0.38)  // gears-nx: D3DDevice_SetStreamSource(device, stream r4, buffer r5, offset r6, stride r7): `subfic r11,r29,17` -> the stream's vertex fetch constant (8 bytes), then StreamSources (11 engine calls) (katamari sub_824DDFE0)
BANJO_RENUT_HOOK(sub_8223D5F8, D3DDevice_SetIndices_hook);  // D3DDevice_SetIndices  // katamari-nx: N&B sub_821DE438, signature 0.76 (next 0.34)  // gears-nx: D3DDevice_SetIndices: the only D3D function storing IndexBuffer (Gears 0x2F84; Katamari 0x308C) (katamari sub_824DE188)
BANJO_RENUT_HOOK(sub_82235418, D3DDevice_SetVertexDeclaration_hook);  // D3DDevice_SetVertexDeclaration  // katamari-nx: N&B sub_821D5060, D3DDevice_SetVertexDeclaration: 5 instructions, VertexDeclaration +11812 (N&B +11824); sig 0.67/0.43  // gears-nx: D3DDevice_SetVertexDeclaration: `stw r4,11536(r3)` (VertexDeclaration 0x2D10) and its pending bit, 8 instructions (Katamari's: 5) (katamari sub_824D4B48)
BANJO_RENUT_HOOK(sub_8223D218, D3DDevice_SetViewport_hook);  // D3DDevice_SetViewport  // katamari-nx: N&B sub_821F2090, D3DDevice_SetViewport: sig 0.63/0.30  // gears-nx: D3DDevice_SetViewport(device, pViewport r4): stores the viewport 0x3058-0x306C and the viewport scale / offset packet 0x2888-0x289C (Katamari 0x2908..., -0x80); Present calls it with a viewport on its stack (19 calls from the engine) (katamari sub_824DE730)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DE4B8, D3D_SetViewport_hook);  // D3D_SetViewport  // katamari-nx: N&B sub_821F2110, D3D_SetViewport: sig 0.64/0.27  // gears-nx: unhooked (katamari sub_824DE4B8)
BANJO_RENUT_HOOK(sub_8223D150, D3DDevice_SetScissorRect_hook);  // D3DDevice_SetScissorRect  // katamari-nx: N&B sub_821F2368, D3DDevice_SetScissorRect: Present's tail calls it; sig 0.49/0.24  // gears-nx: D3DDevice_SetScissorRect(device, rect r4): reads the viewport 0x3058-0x3064 and ScissorTestEnable 0x2D40, stores ScissorRect 0x3070-0x307C and the window scissor packet; Present calls it with a rect on its stack (katamari sub_824DDEE0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DB8C8, D3D_SetSurfaceClip_hook);  // D3D_SetSurfaceClip  // katamari-nx: N&B sub_821F2460, signature 0.83 (next 0.37)  // gears-nx: unhooked (katamari sub_824DB8C8)
BANJO_RENUT_HOOK(sub_8223D688, D3DDevice_SetRenderTarget_hook);  // D3DDevice_SetRenderTarget  // katamari-nx: N&B sub_82248BD0, D3DDevice_SetRenderTarget: InitializePresentationParameters calls it after CreateSurface, as N&B's; sig 0.62/0.31  // gears-nx: D3DDevice_SetRenderTarget(device, index r4, surface r5): `addi r11,r4,3042` (RenderTargets 0x2F88 + 4i), reads the surface's +28; Present passes it the back buffer with index 0 (katamari sub_824DE868)
BANJO_RENUT_HOOK(sub_8223D9B8, D3DDevice_SetDepthStencilSurface_hook);  // D3DDevice_SetDepthStencilSurface  // katamari-nx: N&B sub_82248FB0, D3DDevice_SetDepthStencilSurface: likewise after the depth surface; sig 0.71/0.30  // gears-nx: D3DDevice_SetDepthStencilSurface: stores DepthStencil 0x2F98 with the depth packets (0x2800 / 0x2808), DepthControl 0x28B4, the ZEnable / StencilEnable copies (katamari sub_824DEBD0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DE7D0, D3D_SetSurfaceInfo_hook);  // D3D_SetSurfaceInfo  // katamari-nx: N&B sub_82248F20, D3D_SetSurfaceInfo: sig 0.57/0.19; full viewport 0x820FAEB4  // gears-nx: unhooked (katamari sub_824DE7D0)
BANJO_RENUT_HOOK(sub_82248990, D3DDevice_SetPredication_hook);  // D3DDevice_SetPredication  // katamari-nx: N&B sub_821F9A48, D3DDevice_SetPredication: sig 0.69 (SetCommandBufferPredication's best is the same function at 0.63: XDK 2.0.5632 has one)  // gears-nx: D3DDevice_SetPredication(device, mask): stores TilePredication 0x2A30, RunPredication 0x2A34, Flags 0x2A38, Predication 0x3090, RunPredicationState 0x3094, PredicationSet 0x3098 (Katamari's 0x2AB4 / 0x2AB8 / 0x2ABC / 0x319C / 0x31A0 / 0x31A4); called by Clear, EndTiling, UE3's tiling (katamari sub_824EFA58)
BANJO_RENUT_UNHOOKED_HOOK_SHARED(sub_826411C0, D3DDevice_SetCommandBufferPredication_hook);  // D3DDevice_SetCommandBufferPredication  // katamari-nx: not hooked (D3DDevice_SetCommandBufferPredication: see SetPredication)
BANJO_RENUT_HOOK(sub_82235518, D3DDevice_SetShaderGPRAllocation_hook);  // D3DDevice_SetShaderGPRAllocation  // katamari-nx: N&B sub_821EFD38, signature 0.78 (next 0.30)  // gears-nx: D3DDevice_SetShaderGPRAllocation(device, flags, vs r5, ps r6): GprAllocation 0x2A28 and its PM4 packet (katamari sub_824D4CD8)
BANJO_RENUT_UNHOOKED_HOOK(sub_824D3FE0, D3D_CleanupGprAllocationSetup_hook);  // D3D_CleanupGprAllocationSetup  // katamari-nx: N&B sub_82637208, signature 0.98 (next 0.13)  // gears-nx: unhooked (katamari sub_824D3FE0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824E67C8, D3DDevice_SetScreenExtentQueryMode_hook);  // D3DDevice_SetScreenExtentQueryMode  // katamari-nx: N&B sub_826414C0, signature 1.00 (next 0.75)  // gears-nx: unhooked (katamari sub_824E67C8)
BANJO_RENUT_UNHOOKED_HOOK(sub_824D0488, D3DDevice_UnsetAll_hook);  // D3DDevice_UnsetAll  // katamari-nx: N&B sub_82634C10, signature 0.81 (next 0.34)  // gears-nx: unhooked (katamari sub_824D0488)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DE3C0, D3D_ResetAllState_hook);  // D3D_ResetAllState  // katamari-nx: N&B sub_82255C98, D3D_ResetAllState: sig 0.73/0.33; the device init sub_824E18D0 calls it last  // gears-nx: unhooked (katamari sub_824DE3C0)
BANJO_RENUT_UNHOOKED_HOOK_SHARED(sub_82634B90, D3D_InvalidateConstants_hook);  // D3D_InvalidateConstants  // katamari-nx: not hooked (D3D_InvalidateConstants: ambiguous (0.65 / 0.61))
BANJO_RENUT_UNHOOKED_HOOK(sub_824E0518, D3DDevice_BlockUntilIdle_hook);  // D3DDevice_BlockUntilIdle  // katamari-nx: N&B sub_82640010, signature 0.87 (next 0.63)  // gears-nx: unhooked (katamari sub_824E0518)
// Through a thunk (j_D3DDevice_SetRenderTarget 0x82636EC8).
BANJO_RENUT_UNHOOKED_HOOK(sub_82636EC8, D3DDevice_SetRenderTarget_hook);  // D3DDevice_SetRenderTarget_Thunk  // katamari-nx: not hooked (signature too weak or ambiguous (sub_8257F318 1.00, next 1.00))  // gears-nx: unhooked (katamari sub_82636EC8)
BANJO_RENUT_UNHOOKED_HOOK(sub_82636ED0, D3DDevice_GetRenderTarget_hook);  // D3DDevice_GetRenderTarget  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824B12B8 0.63, next 0.63))  // gears-nx: unhooked (katamari sub_82636ED0)
BANJO_RENUT_UNHOOKED_HOOK(sub_82636F10, D3DDevice_GetDepthStencilSurface_hook);  // D3DDevice_GetDepthStencilSurface  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824B12B8 0.69, next 0.69))  // gears-nx: unhooked (katamari sub_82636F10)
BANJO_RENUT_UNHOOKED_HOOK(sub_82636E40, D3DDevice_GetStreamSource_hook);  // D3DDevice_GetStreamSource  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824DE100 0.56, next 0.42))  // gears-nx: unhooked (katamari sub_82636E40)
BANJO_RENUT_UNHOOKED_HOOK(sub_82244B18, D3DDevice_GetViewport_hook);  // D3DDevice_GetViewport  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824DC1A0 0.20, next 0.11))  // gears-nx: unhooked (katamari sub_82244B18)
BANJO_RENUT_UNHOOKED_HOOK(sub_826370E8, D3DDevice_SetClipPlane_hook);  // D3DDevice_SetClipPlane  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824D5048 0.34, next 0.33))  // gears-nx: unhooked (katamari sub_826370E8)
BANJO_RENUT_UNHOOKED_HOOK(sub_82637138, D3DDevice_SetVertexFetchConstant_hook);  // D3DDevice_SetVertexFetchConstant  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824DE100 0.38, next 0.29))  // gears-nx: unhooked (katamari sub_82637138)
BANJO_RENUT_UNHOOKED_HOOK(sub_824D4470, D3DDevice_SetVertexShaderConstantB_hook);  // D3DDevice_SetVertexShaderConstantB  // katamari-nx: N&B sub_821F0B40, signature 0.84 (next 0.77)  // gears-nx: unhooked (katamari sub_824D4470)
BANJO_RENUT_UNHOOKED_HOOK(sub_824D44D0, D3DDevice_SetPixelShaderConstantB_hook);  // D3DDevice_SetPixelShaderConstantB  // katamari-nx: N&B sub_82237208, signature 0.84 (next 0.77)  // gears-nx: unhooked (katamari sub_824D44D0)
BANJO_RENUT_UNHOOKED_HOOK(sub_826374B0, D3DDevice_SetVertexShaderConstantI_hook);  // D3DDevice_SetVertexShaderConstantI  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824D4588 0.33, next 0.33))  // gears-nx: unhooked (katamari sub_826374B0)
BANJO_RENUT_UNHOOKED_HOOK(sub_82637500, D3DDevice_SetPixelShaderConstantI_hook);  // D3DDevice_SetPixelShaderConstantI  // katamari-nx: not hooked (signature too weak or ambiguous (sub_824D4588 0.33, next 0.33))  // gears-nx: unhooked (katamari sub_82637500)
BANJO_RENUT_UNHOOKED_HOOK(sub_8263ED90, D3DDevice_EndIndexedVertices_hook);  // D3DDevice_EndIndexedVertices  // katamari-nx: not hooked (signature too weak or ambiguous (sub_8255A1E8 0.63, next 0.31))  // gears-nx: unhooked (katamari sub_8263ED90)

// Render state getters, by their index in N&B's table (off_82E506F0, field 0).
BANJO_RENUT_HOOK(sub_8223B5D0, GetRenderStateHook<10>);  // D3DDevice_GetRenderState_ZEnable  // katamari-nx: N&B sub_82635778, render state 10 getter (state tables, this game index 10)  // gears-nx: renderstate state 10 getter (state table) (katamari sub_824DC330)
BANJO_RENUT_HOOK(sub_8223B638, GetRenderStateHook<11>);  // D3DDevice_GetRenderState_ZFunc  // katamari-nx: N&B sub_826357B0, render state 11 getter (state tables, this game index 11)  // gears-nx: renderstate state 11 getter (state table) (katamari sub_824DC390)
BANJO_RENUT_HOOK(sub_8223B5F8, GetRenderStateHook<12>);  // D3DDevice_GetRenderState_ZWriteEnable  // katamari-nx: N&B sub_826357A0, render state 12 getter (state tables, this game index 12)  // gears-nx: renderstate state 12 getter (state table) (katamari sub_824DC358)
BANJO_RENUT_HOOK(sub_8223AF68, GetRenderStateHook<13>);  // D3DDevice_GetRenderState_FillMode  // katamari-nx: N&B sub_82635488, render state 13 getter (state tables, this game index 13)  // gears-nx: renderstate state 13 getter (state table) (katamari sub_824DBBF8)
BANJO_RENUT_HOOK(sub_8223AF38, GetRenderStateHook<14>);  // D3DDevice_GetRenderState_CullMode  // katamari-nx: N&B sub_82635478, render state 14 getter (state tables, this game index 14)  // gears-nx: renderstate state 14 getter (state table) (katamari sub_824DBBC8)
BANJO_RENUT_HOOK(sub_8223B038, GetRenderStateHook<15>);  // D3DDevice_GetRenderState_AlphaBlendEnable  // katamari-nx: N&B sub_826354D0, render state 15 getter (state tables, this game index 15)  // gears-nx: renderstate state 15 getter (state table) (katamari sub_824DBCC0)
BANJO_RENUT_HOOK(sub_8223B3D0, GetRenderStateHook<16>);  // D3DDevice_GetRenderState_SeparateAlphaBlendEnable  // katamari-nx: N&B sub_82635540, render state 16 getter (state tables, this game index 16)  // gears-nx: renderstate state 16 getter (state table) (katamari sub_824DC058)
BANJO_RENUT_HOOK(sub_8223B510, GetRenderStateHook<17>);  // D3DDevice_GetRenderState_BlendFactor  // katamari-nx: N&B sub_826355E8, render state 17 getter (state tables, this game index 17)  // gears-nx: renderstate state 17 getter (state table) (katamari sub_824DC1A0)
BANJO_RENUT_HOOK(sub_8223B158, GetRenderStateHook<18>);  // D3DDevice_GetRenderState_SrcBlend  // katamari-nx: N&B sub_826354F0, render state 18 getter (state tables, this game index 18)  // gears-nx: renderstate state 18 getter (state table) (katamari sub_824DBDE0)
BANJO_RENUT_HOOK(sub_8223B1E8, GetRenderStateHook<19>);  // D3DDevice_GetRenderState_DestBlend  // katamari-nx: N&B sub_82635500, render state 19 getter (state tables, this game index 19)  // gears-nx: renderstate state 19 getter (state table) (katamari sub_824DBE70)
BANJO_RENUT_HOOK(sub_8223B0C8, GetRenderStateHook<20>);  // D3DDevice_GetRenderState_BlendOp  // katamari-nx: N&B sub_826354E0, render state 20 getter (state tables, this game index 20)  // gears-nx: renderstate state 20 getter (state table) (katamari sub_824DBD50)
BANJO_RENUT_HOOK(sub_8223B2C8, GetRenderStateHook<21>);  // D3DDevice_GetRenderState_SrcBlendAlpha  // katamari-nx: N&B sub_82635520, render state 21 getter (state tables, this game index 21)  // gears-nx: renderstate state 21 getter (state table) (katamari sub_824DBF50)
BANJO_RENUT_HOOK(sub_8223B338, GetRenderStateHook<22>);  // D3DDevice_GetRenderState_DestBlendAlpha  // katamari-nx: N&B sub_82635530, render state 22 getter (state tables, this game index 22)  // gears-nx: renderstate state 22 getter (state table) (katamari sub_824DBFC0)
BANJO_RENUT_HOOK(sub_8223B258, GetRenderStateHook<23>);  // D3DDevice_GetRenderState_BlendOpAlpha  // katamari-nx: N&B sub_82635510, render state 23 getter (state tables, this game index 23)  // gears-nx: renderstate state 23 getter (state table) (katamari sub_824DBEE0)
BANJO_RENUT_HOOK(sub_8223AFA8, GetRenderStateHook<24>);  // D3DDevice_GetRenderState_AlphaTestEnable  // katamari-nx: N&B sub_826354C0, render state 24 getter (state tables, this game index 24)  // gears-nx: renderstate state 24 getter (state table) (katamari sub_824DBC30)
BANJO_RENUT_HOOK(sub_8223B418, GetRenderStateHook<25>);  // D3DDevice_GetRenderState_AlphaRef  // katamari-nx: N&B sub_82635588, render state 25 getter (state tables, this game index 25)  // gears-nx: renderstate state 25 getter (state table) (katamari sub_824DC0A0)
BANJO_RENUT_HOOK(sub_8223B468, GetRenderStateHook<26>);  // D3DDevice_GetRenderState_AlphaFunc  // katamari-nx: N&B sub_826355D8, render state 26 getter (state tables, this game index 26)  // gears-nx: renderstate state 26 getter (state table) (katamari sub_824DC0F0)
BANJO_RENUT_HOOK(sub_8223B688, GetRenderStateHook<27>);  // D3DDevice_GetRenderState_StencilEnable  // katamari-nx: N&B sub_826357F8, render state 27 getter (state tables, this game index 27)  // gears-nx: renderstate state 27 getter (state table) (katamari sub_824DC3D8)
BANJO_RENUT_HOOK(sub_8223B6C0, GetRenderStateHook<28>);  // D3DDevice_GetRenderState_TwoSidedStencilMode  // katamari-nx: N&B sub_82635828, render state 28 getter (state tables, this game index 28)  // gears-nx: renderstate state 28 getter (state table) (katamari sub_824DC408)
BANJO_RENUT_HOOK(sub_8223B730, GetRenderStateHook<29>);  // D3DDevice_GetRenderState_StencilFail  // katamari-nx: N&B sub_82635890, render state 29 getter (state tables, this game index 29)  // gears-nx: renderstate state 29 getter (state table) (katamari sub_824DC470)
BANJO_RENUT_HOOK(sub_8223B770, GetRenderStateHook<30>);  // D3DDevice_GetRenderState_StencilZFail  // katamari-nx: N&B sub_826358C8, render state 30 getter (state tables, this game index 30)  // gears-nx: renderstate state 30 getter (state table) (katamari sub_824DC4A8)
BANJO_RENUT_HOOK(sub_8223B7A0, GetRenderStateHook<31>);  // D3DDevice_GetRenderState_StencilPass  // katamari-nx: N&B sub_826358F8, render state 31 getter (state tables, this game index 31)  // gears-nx: renderstate state 31 getter (state table) (katamari sub_824DC4D8)
BANJO_RENUT_HOOK(sub_8223B6F0, GetRenderStateHook<32>);  // D3DDevice_GetRenderState_StencilFunc  // katamari-nx: N&B sub_82635858, render state 32 getter (state tables, this game index 32)  // gears-nx: renderstate state 32 getter (state table) (katamari sub_824DC438)
BANJO_RENUT_HOOK(sub_8223B8A8, GetRenderStateHook<33>);  // D3DDevice_GetRenderState_StencilRef  // katamari-nx: N&B sub_826359F0, render state 33 getter (state tables, this game index 33)  // gears-nx: renderstate state 33 getter (state table) (katamari sub_824DC5D0)
BANJO_RENUT_HOOK(sub_8223B8C8, GetRenderStateHook<34>);  // D3DDevice_GetRenderState_StencilMask  // katamari-nx: N&B sub_82635A10, render state 34 getter (state tables, this game index 34)  // gears-nx: renderstate state 34 getter (state table) (katamari sub_824DC5F0)
BANJO_RENUT_HOOK(sub_8223B8E8, GetRenderStateHook<35>);  // D3DDevice_GetRenderState_StencilWriteMask  // katamari-nx: N&B sub_82635A30, render state 35 getter (state tables, this game index 35)  // gears-nx: renderstate state 35 getter (state table) (katamari sub_824DC610)
BANJO_RENUT_HOOK(sub_8223B810, GetRenderStateHook<36>);  // D3DDevice_GetRenderState_CCWStencilFail  // katamari-nx: N&B sub_82635960, render state 36 getter (state tables, this game index 36)  // gears-nx: renderstate state 36 getter (state table) (katamari sub_824DC540)
BANJO_RENUT_HOOK(sub_8223B850, GetRenderStateHook<37>);  // D3DDevice_GetRenderState_CCWStencilZFail  // katamari-nx: N&B sub_82635998, render state 37 getter (state tables, this game index 37)  // gears-nx: renderstate state 37 getter (state table) (katamari sub_824DC578)
BANJO_RENUT_HOOK(sub_8223B880, GetRenderStateHook<38>);  // D3DDevice_GetRenderState_CCWStencilPass  // katamari-nx: N&B sub_826359C8, render state 38 getter (state tables, this game index 38)  // gears-nx: renderstate state 38 getter (state table) (katamari sub_824DC5A8)
BANJO_RENUT_HOOK(sub_8223B7D0, GetRenderStateHook<39>);  // D3DDevice_GetRenderState_CCWStencilFunc  // katamari-nx: N&B sub_82635928, render state 39 getter (state tables, this game index 39)  // gears-nx: renderstate state 39 getter (state table) (katamari sub_824DC508)
BANJO_RENUT_HOOK(sub_8223B908, GetRenderStateHook<40>);  // D3DDevice_GetRenderState_CCWStencilRef  // katamari-nx: N&B sub_82635A50, render state 40 getter (state tables, this game index 40)  // gears-nx: renderstate state 40 getter (state table) (katamari sub_824DC630)
BANJO_RENUT_HOOK(sub_8223B928, GetRenderStateHook<41>);  // D3DDevice_GetRenderState_CCWStencilMask  // katamari-nx: N&B sub_82635A70, render state 41 getter (state tables, this game index 41)  // gears-nx: renderstate state 41 getter (state table) (katamari sub_824DC650)
BANJO_RENUT_HOOK(sub_8223B948, GetRenderStateHook<42>);  // D3DDevice_GetRenderState_CCWStencilWriteMask  // katamari-nx: N&B sub_82635A90, render state 42 getter (state tables, this game index 42)  // gears-nx: renderstate state 42 getter (state table) (katamari sub_824DC670)
BANJO_RENUT_HOOK(sub_8223B990, GetRenderStateHook<43>);  // D3DDevice_GetRenderState_ClipPlaneEnable  // katamari-nx: N&B sub_82635A98, render state 43 getter (state tables, this game index 43)  // gears-nx: renderstate state 43 getter (state table) (katamari sub_824DC6B8)
BANJO_RENUT_HOOK(sub_8223BCB8, GetRenderStateHook<44>);  // D3DDevice_GetRenderState_PointSize  // katamari-nx: N&B sub_82635D10, render state 44 getter (state tables, this game index 44)  // gears-nx: renderstate state 44 getter (state table) (katamari sub_824DC9F0)
BANJO_RENUT_HOOK(sub_8223BD10, GetRenderStateHook<45>);  // D3DDevice_GetRenderState_PointSizeMin  // katamari-nx: N&B sub_82635D68, render state 45 getter (state tables, this game index 45)  // gears-nx: renderstate state 45 getter (state table) (katamari sub_824DCA48)
BANJO_RENUT_HOOK(sub_8223BC60, GetRenderStateHook<46>);  // D3DDevice_GetRenderState_PointSpriteEnable  // katamari-nx: N&B sub_82635CB8, render state 46 getter (state tables, this game index 46)  // gears-nx: renderstate state 46 getter (state table) (katamari sub_824DC998)
BANJO_RENUT_HOOK(sub_8223BD68, GetRenderStateHook<47>);  // D3DDevice_GetRenderState_PointSizeMax  // katamari-nx: N&B sub_82635D78, render state 47 getter (state tables, this game index 47)  // gears-nx: renderstate state 47 getter (state table) (katamari sub_824DCAA0)
BANJO_RENUT_HOOK(sub_8223BB48, GetRenderStateHook<48>);  // D3DDevice_GetRenderState_MultiSampleAntiAlias  // katamari-nx: N&B sub_82635BB8, render state 48 getter (state tables, this game index 48)  // gears-nx: renderstate state 48 getter (state table) (katamari sub_824DC860)
BANJO_RENUT_HOOK(sub_8223BB70, GetRenderStateHook<49>);  // D3DDevice_GetRenderState_MultiSampleMask  // katamari-nx: N&B sub_82635BE0, render state 49 getter (state tables, this game index 49)  // gears-nx: renderstate state 49 getter (state table) (katamari sub_824DC888)
BANJO_RENUT_HOOK(sub_8223B9B0, GetRenderStateHook<50>);  // D3DDevice_GetRenderState_ScissorTestEnable  // katamari-nx: N&B sub_82635AB8, render state 50 getter (state tables, this game index 50)  // gears-nx: renderstate state 50 getter (state table) (katamari sub_824DC6C8)
BANJO_RENUT_HOOK(sub_8223BA60, GetRenderStateHook<51>);  // D3DDevice_GetRenderState_SlopeScaleDepthBias  // katamari-nx: N&B sub_82635B68, render state 51 getter (state tables, this game index 51)  // gears-nx: renderstate state 51 getter (state table) (katamari sub_824DC778)
BANJO_RENUT_HOOK(sub_8223BB18, GetRenderStateHook<52>);  // D3DDevice_GetRenderState_DepthBias  // katamari-nx: N&B sub_82635B88, render state 52 getter (state tables, this game index 52)  // gears-nx: renderstate state 52 getter (state table) (katamari sub_824DC830)
BANJO_RENUT_HOOK(sub_8223BBA8, GetRenderStateHook<53>);  // D3DDevice_GetRenderState_ColorWriteEnable  // katamari-nx: N&B sub_82635BE8, render state 53 getter (state tables, this game index 53)  // gears-nx: renderstate state 53 getter (state table) (katamari sub_824DC8C8)
BANJO_RENUT_HOOK(sub_8223BBE0, GetRenderStateHook<54>);  // D3DDevice_GetRenderState_ColorWriteEnable1  // katamari-nx: N&B sub_82635C28, render state 54 getter (state tables, this game index 54)  // gears-nx: renderstate state 54 getter (state table) (katamari sub_824DC908)
BANJO_RENUT_HOOK(sub_8223BC18, GetRenderStateHook<55>);  // D3DDevice_GetRenderState_ColorWriteEnable2  // katamari-nx: N&B sub_82635C68, render state 55 getter (state tables, this game index 55)  // gears-nx: renderstate state 55 getter (state table) (katamari sub_824DC948)
BANJO_RENUT_HOOK(sub_8223BC50, GetRenderStateHook<56>);  // D3DDevice_GetRenderState_ColorWriteEnable3  // katamari-nx: N&B sub_82635CA8, render state 56 getter (state tables, this game index 56)  // gears-nx: renderstate state 56 getter (state table) (katamari sub_824DC988)
BANJO_RENUT_HOOK(sub_8223C4A0, GetRenderStateHook<57>);  // D3DDevice_GetRenderState_TessellationMode  // katamari-nx: N&B sub_826363F0, render state 57 getter (state tables, this game index 57)  // gears-nx: renderstate state 57 getter (state table) (katamari sub_824DD1B8)
BANJO_RENUT_HOOK(sub_8223C430, GetRenderStateHook<58>);  // D3DDevice_GetRenderState_MinTessellationLevel  // katamari-nx: N&B sub_82636380, render state 58 getter (state tables, this game index 58)  // gears-nx: renderstate state 58 getter (state table) (katamari sub_824DD148)
BANJO_RENUT_HOOK(sub_8223C468, GetRenderStateHook<59>);  // D3DDevice_GetRenderState_MaxTessellationLevel  // katamari-nx: N&B sub_826363B8, render state 59 getter (state tables, this game index 59)  // gears-nx: renderstate state 59 getter (state table) (katamari sub_824DD180)
BANJO_RENUT_HOOK(sub_8223C058, GetRenderStateHook<60>);  // D3DDevice_GetRenderState_Wrap0  // katamari-nx: N&B sub_82635FE8, render state 60 getter (state tables, this game index 60)  // gears-nx: renderstate state 60 getter (state table) (katamari sub_824DCD10)
BANJO_RENUT_HOOK(sub_8223C068, GetRenderStateHook<61>);  // D3DDevice_GetRenderState_Wrap1  // katamari-nx: N&B sub_82635FF8, render state 61 getter (state tables, this game index 61)  // gears-nx: renderstate state 61 getter (state table) (katamari sub_824DCD20)
BANJO_RENUT_HOOK(sub_8223C078, GetRenderStateHook<62>);  // D3DDevice_GetRenderState_Wrap2  // katamari-nx: N&B sub_82636008, render state 62 getter (state tables, this game index 62)  // gears-nx: renderstate state 62 getter (state table) (katamari sub_824DCD30)
BANJO_RENUT_HOOK(sub_8223C088, GetRenderStateHook<63>);  // D3DDevice_GetRenderState_Wrap3  // katamari-nx: N&B sub_82636018, render state 63 getter (state tables, this game index 63)  // gears-nx: renderstate state 63 getter (state table) (katamari sub_824DCD40)
BANJO_RENUT_HOOK(sub_8223C098, GetRenderStateHook<64>);  // D3DDevice_GetRenderState_Wrap4  // katamari-nx: N&B sub_82636028, render state 64 getter (state tables, this game index 64)  // gears-nx: renderstate state 64 getter (state table) (katamari sub_824DCD50)
BANJO_RENUT_HOOK(sub_8223C0A8, GetRenderStateHook<65>);  // D3DDevice_GetRenderState_Wrap5  // katamari-nx: N&B sub_82636038, render state 65 getter (state tables, this game index 65)  // gears-nx: renderstate state 65 getter (state table) (katamari sub_824DCD60)
BANJO_RENUT_HOOK(sub_8223C0B8, GetRenderStateHook<66>);  // D3DDevice_GetRenderState_Wrap6  // katamari-nx: N&B sub_82636048, render state 66 getter (state tables, this game index 66)  // gears-nx: renderstate state 66 getter (state table) (katamari sub_824DCD70)
BANJO_RENUT_HOOK(sub_8223C0C8, GetRenderStateHook<67>);  // D3DDevice_GetRenderState_Wrap7  // katamari-nx: N&B sub_82636058, render state 67 getter (state tables, this game index 67)  // gears-nx: renderstate state 67 getter (state table) (katamari sub_824DCD80)
BANJO_RENUT_HOOK(sub_8223C0D8, GetRenderStateHook<68>);  // D3DDevice_GetRenderState_Wrap8  // katamari-nx: N&B sub_82636068, render state 68 getter (state tables, this game index 68)  // gears-nx: renderstate state 68 getter (state table) (katamari sub_824DCD90)
BANJO_RENUT_HOOK(sub_8223C0E8, GetRenderStateHook<69>);  // D3DDevice_GetRenderState_Wrap9  // katamari-nx: N&B sub_82636078, render state 69 getter (state tables, this game index 69)  // gears-nx: renderstate state 69 getter (state table) (katamari sub_824DCDA0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCDB0, GetRenderStateHook<70>);  // D3DDevice_GetRenderState_Wrap10  // katamari-nx: N&B sub_82636088, render state 70 getter (state tables, this game index 70)  // gears-nx: unhooked: renderstate 70 getter 0x821823A8 is shared by 6 states (katamari sub_824DCDB0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCDC0, GetRenderStateHook<71>);  // D3DDevice_GetRenderState_Wrap11  // katamari-nx: N&B sub_82636098, render state 71 getter (state tables, this game index 71)  // gears-nx: unhooked: renderstate 71 getter 0x821823A8 is shared by 6 states (katamari sub_824DCDC0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCDD0, GetRenderStateHook<72>);  // D3DDevice_GetRenderState_Wrap12  // katamari-nx: N&B sub_826360A8, render state 72 getter (state tables, this game index 72)  // gears-nx: unhooked: renderstate 72 getter 0x821823A8 is shared by 6 states (katamari sub_824DCDD0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCDE0, GetRenderStateHook<73>);  // D3DDevice_GetRenderState_Wrap13  // katamari-nx: N&B sub_826360B8, render state 73 getter (state tables, this game index 73)  // gears-nx: unhooked: renderstate 73 getter 0x821823A8 is shared by 6 states (katamari sub_824DCDE0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCDF0, GetRenderStateHook<74>);  // D3DDevice_GetRenderState_Wrap14  // katamari-nx: N&B sub_826360C8, render state 74 getter (state tables, this game index 74)  // gears-nx: unhooked: renderstate 74 getter 0x821823A8 is shared by 6 states (katamari sub_824DCDF0)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DCE00, GetRenderStateHook<75>);  // D3DDevice_GetRenderState_Wrap15  // katamari-nx: N&B sub_826360D8, render state 75 getter (state tables, this game index 75)  // gears-nx: unhooked: renderstate 75 getter 0x821823A8 is shared by 6 states (katamari sub_824DCE00)
BANJO_RENUT_HOOK(sub_8223C138, GetRenderStateHook<76>);  // D3DDevice_GetRenderState_ViewportEnable  // katamari-nx: N&B sub_826360E8, render state 76 getter (state tables, this game index 76)  // gears-nx: renderstate state 76 getter (state table) (katamari sub_824DCE50)
BANJO_RENUT_HOOK(sub_8223C1F0, GetRenderStateHook<77>);  // D3DDevice_GetRenderState_HighPrecisionBlendEnable  // katamari-nx: N&B sub_82636188, render state 77 getter (state tables, this game index 77)  // gears-nx: renderstate state 77 getter (state table) (katamari sub_824DCF08)
BANJO_RENUT_HOOK(sub_8223C2A0, GetRenderStateHook<78>);  // D3DDevice_GetRenderState_HighPrecisionBlendEnable1  // katamari-nx: N&B sub_82636220, render state 78 getter (state tables, this game index 78)  // gears-nx: renderstate state 78 getter (state table) (katamari sub_824DCFB8)
BANJO_RENUT_HOOK(sub_8223C350, GetRenderStateHook<79>);  // D3DDevice_GetRenderState_HighPrecisionBlendEnable2  // katamari-nx: N&B sub_826362B8, render state 79 getter (state tables, this game index 79)  // gears-nx: renderstate state 79 getter (state table) (katamari sub_824DD068)
BANJO_RENUT_HOOK(sub_8223C400, GetRenderStateHook<80>);  // D3DDevice_GetRenderState_HighPrecisionBlendEnable3  // katamari-nx: N&B sub_82636350, render state 80 getter (state tables, this game index 80)  // gears-nx: renderstate state 80 getter (state table) (katamari sub_824DD118)
BANJO_RENUT_HOOK(sub_8223C4D8, GetRenderStateHook<81>);  // D3DDevice_GetRenderState_HalfPixelOffset  // katamari-nx: N&B sub_82636428, render state 81 getter (state tables, this game index 81)  // gears-nx: renderstate state 81 getter (state table) (katamari sub_824DD1F0)
BANJO_RENUT_HOOK(sub_8223C508, GetRenderStateHook<82>);  // D3DDevice_GetRenderState_PrimitiveResetEnable  // katamari-nx: N&B sub_82636458, render state 82 getter (state tables, this game index 82)  // gears-nx: renderstate state 82 getter (state table) (katamari sub_824DD220)
BANJO_RENUT_HOOK(sub_8223C530, GetRenderStateHook<83>);  // D3DDevice_GetRenderState_PrimitiveResetIndex  // katamari-nx: N&B sub_82636488, render state 83 getter (state tables, this game index 83)  // gears-nx: renderstate state 83 getter (state table) (katamari sub_824DD250)
BANJO_RENUT_HOOK(sub_8223C558, GetRenderStateHook<84>);  // D3DDevice_GetRenderState_AlphaToMaskEnable  // katamari-nx: N&B sub_826364B0, render state 84 getter (state tables, this game index 84)  // gears-nx: renderstate state 84 getter (state table) (katamari sub_824DD278)
BANJO_RENUT_HOOK(sub_8223C588, GetRenderStateHook<85>);  // D3DDevice_GetRenderState_AlphaToMaskOffsets  // katamari-nx: N&B sub_826364E0, render state 85 getter (state tables, this game index 85)  // gears-nx: renderstate state 85 getter (state table) (katamari sub_824DD2A8)
BANJO_RENUT_HOOK(sub_8223C5C8, GetRenderStateHook<86>);  // D3DDevice_GetRenderState_GuardBand_X  // katamari-nx: N&B sub_82636510, render state 86 getter (state tables, this game index 86)  // gears-nx: renderstate state 86 getter (state table) (katamari sub_824DD2E8)
BANJO_RENUT_HOOK(sub_8223C5F8, GetRenderStateHook<87>);  // D3DDevice_GetRenderState_GuardBand_Y  // katamari-nx: N&B sub_82636540, render state 87 getter (state tables, this game index 87)  // gears-nx: renderstate state 87 getter (state table) (katamari sub_824DD318)
BANJO_RENUT_HOOK(sub_8223C620, GetRenderStateHook<88>);  // D3DDevice_GetRenderState_DiscardBand_X  // katamari-nx: N&B sub_82636568, render state 88 getter (state tables, this game index 88)  // gears-nx: renderstate state 88 getter (state table) (katamari sub_824DD340)
BANJO_RENUT_HOOK(sub_8223C650, GetRenderStateHook<89>);  // D3DDevice_GetRenderState_DiscardBand_Y  // katamari-nx: N&B sub_82636598, render state 89 getter (state tables, this game index 89)  // gears-nx: renderstate state 89 getter (state table) (katamari sub_824DD370)
BANJO_RENUT_HOOK(sub_8223C6B0, GetRenderStateHook<90>);  // D3DDevice_GetRenderState_HiStencilEnable  // katamari-nx: N&B sub_82636600, render state 90 getter (state tables, this game index 90)  // gears-nx: renderstate state 90 getter (state table) (katamari sub_824DD430)
BANJO_RENUT_HOOK(sub_8223C6E0, GetRenderStateHook<91>);  // D3DDevice_GetRenderState_HiStencilWriteEnable  // katamari-nx: N&B sub_82636630, render state 91 getter (state tables, this game index 91)  // gears-nx: renderstate state 91 getter (state table) (katamari sub_824DD460)
BANJO_RENUT_HOOK(sub_8223C710, GetRenderStateHook<92>);  // D3DDevice_GetRenderState_HiStencilFunc  // katamari-nx: N&B sub_82636660, render state 92 getter (state tables, this game index 92)  // gears-nx: renderstate state 92 getter (state table) (katamari sub_824DD490)
BANJO_RENUT_HOOK(sub_8223C738, GetRenderStateHook<93>);  // D3DDevice_GetRenderState_HiStencilRef  // katamari-nx: N&B sub_82636688, render state 93 getter (state tables, this game index 93)  // gears-nx: renderstate state 93 getter (state table) (katamari sub_824DD4B8)
BANJO_RENUT_HOOK(sub_8223C748, GetRenderStateHook<94>);  // D3DDevice_GetRenderState_PresentInterval  // katamari-nx: N&B sub_82636698, render state 94 getter (state tables, this game index 94)  // gears-nx: renderstate state 94 getter (state table) (katamari sub_824DD4C8)
BANJO_RENUT_HOOK(sub_8223C760, GetRenderStateHook<95>);  // D3DDevice_GetRenderState_PresentImmediateThreshold  // katamari-nx: N&B sub_826366B0, render state 95 getter (state tables, this game index 95)  // gears-nx: renderstate state 95 getter (state table) (katamari sub_824DD4E0)
BANJO_RENUT_HOOK(sub_8223C680, GetRenderStateHook<96>);  // D3DDevice_GetRenderState_HiZEnable  // katamari-nx: N&B sub_826365C0, render state 96 getter (state tables, this game index 96)  // gears-nx: renderstate state 96 getter (state table) (katamari sub_824DD398)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DD400, GetRenderStateHook<97>);  // D3DDevice_GetRenderState_HiZWriteEnable  // katamari-nx: N&B sub_826365D0, render state 97 getter (state tables, this game index 97)  // gears-nx: unhooked: renderstate state 97 is not in XDK 2.0.3529 (katamari sub_824DD400)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC248, GetRenderStateHook<98>);  // D3DDevice_GetRenderState_LastPixel  // katamari-nx: N&B sub_82635688, render state 98 getter (state tables, this game index 98)  // gears-nx: unhooked: renderstate state 98 is not in XDK 2.0.3529 (katamari sub_824DC248)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC298, GetRenderStateHook<99>);  // D3DDevice_GetRenderState_LineWidth  // katamari-nx: N&B sub_826356D8, render state 99 getter (state tables, this game index 99)  // gears-nx: unhooked: renderstate state 99 is not in XDK 2.0.3529 (katamari sub_824DC298)
BANJO_RENUT_UNHOOKED_HOOK(sub_824DC2E8, GetRenderStateHook<100>);  // D3DDevice_GetRenderState_Buffer2Frames  // katamari-nx: N&B sub_82635730, render state 100 getter (state tables, this game index 100)  // gears-nx: unhooked: renderstate state 100 is not in XDK 2.0.3529 (katamari sub_824DC2E8)

// Sampler state getters (off_82E50BD0, field 0).
BANJO_RENUT_HOOK(sub_8223CED8, GetSamplerStateHook<0>);  // D3DDevice_GetSamplerState_AddressU  // katamari-nx: N&B sub_82636C00, sampler state 0 getter (state tables, this game index 0)  // gears-nx: samplerstate state 0 getter (state table) (katamari sub_824DDC68)
BANJO_RENUT_HOOK(sub_8223CF28, GetSamplerStateHook<1>);  // D3DDevice_GetSamplerState_AddressV  // katamari-nx: N&B sub_82636C18, sampler state 1 getter (state tables, this game index 1)  // gears-nx: samplerstate state 1 getter (state table) (katamari sub_824DDCB8)
BANJO_RENUT_HOOK(sub_8223CF78, GetSamplerStateHook<2>);  // D3DDevice_GetSamplerState_AddressW  // katamari-nx: N&B sub_82636C68, sampler state 2 getter (state tables, this game index 2)  // gears-nx: samplerstate state 2 getter (state table) (katamari sub_824DDD08)
BANJO_RENUT_HOOK(sub_8223CE80, GetSamplerStateHook<3>);  // D3DDevice_GetSamplerState_BorderColor  // katamari-nx: N&B sub_82636BD8, sampler state 3 getter (state tables, this game index 3)  // gears-nx: samplerstate state 3 getter (state table) (katamari sub_824DDC10)
BANJO_RENUT_HOOK(sub_8223C9B8, GetSamplerStateHook<4>);  // D3DDevice_GetSamplerState_MagFilter  // katamari-nx: N&B sub_826367A0, sampler state 4 getter (state tables, this game index 4)  // gears-nx: samplerstate state 4 getter (state table) (katamari sub_824DD740)
BANJO_RENUT_HOOK(sub_8223C830, GetSamplerStateHook<5>);  // D3DDevice_GetSamplerState_MinFilter  // katamari-nx: N&B sub_826366C0, sampler state 5 getter (state tables, this game index 5)  // gears-nx: samplerstate state 5 getter (state table) (katamari sub_824DD5B0)
BANJO_RENUT_HOOK(sub_8223CAC0, GetSamplerStateHook<6>);  // D3DDevice_GetSamplerState_MipFilter  // katamari-nx: N&B sub_82636878, sampler state 6 getter (state tables, this game index 6)  // gears-nx: samplerstate state 6 getter (state table) (katamari sub_824DD850)
BANJO_RENUT_HOOK(sub_8223CCF0, GetSamplerStateHook<7>);  // D3DDevice_GetSamplerState_MipMapLodBias  // katamari-nx: N&B sub_82636AB8, sampler state 7 getter (state tables, this game index 7)  // gears-nx: samplerstate state 7 getter (state table) (katamari sub_824DDA80)
BANJO_RENUT_HOOK(sub_8223CDA0, GetSamplerStateHook<8>);  // D3DDevice_GetSamplerState_MaxMipLevel  // katamari-nx: N&B sub_82636B00, sampler state 8 getter (state tables, this game index 8)  // gears-nx: samplerstate state 8 getter (state table) (katamari sub_824DDB30)
BANJO_RENUT_HOOK(sub_8223CBD8, GetSamplerStateHook<9>);  // D3DDevice_GetSamplerState_MaxAnisotropy  // katamari-nx: N&B sub_826369A0, sampler state 9 getter (state tables, this game index 9)  // gears-nx: samplerstate state 9 getter (state table) (katamari sub_824DD968)
BANJO_RENUT_HOOK(sub_8223CA70, GetSamplerStateHook<10>);  // D3DDevice_GetSamplerState_MagFilterZ  // katamari-nx: N&B sub_82636868, sampler state 10 getter (state tables, this game index 10)  // gears-nx: samplerstate state 10 getter (state table) (katamari sub_824DD800)
BANJO_RENUT_HOOK(sub_8223C8E8, GetSamplerStateHook<11>);  // D3DDevice_GetSamplerState_MinFilterZ  // katamari-nx: N&B sub_82636790, sampler state 11 getter (state tables, this game index 11)  // gears-nx: samplerstate state 11 getter (state table) (katamari sub_824DD670)
BANJO_RENUT_HOOK(sub_8223CB60, GetSamplerStateHook<12>);  // D3DDevice_GetSamplerState_SeparateZFilterEnable  // katamari-nx: N&B sub_82636928, sampler state 12 getter (state tables, this game index 12)  // gears-nx: samplerstate state 12 getter (state table) (katamari sub_824DD8F0)
BANJO_RENUT_HOOK(sub_8223CE20, GetSamplerStateHook<13>);  // D3DDevice_GetSamplerState_MinMipLevel  // katamari-nx: N&B sub_82636B80, sampler state 13 getter (state tables, this game index 13)  // gears-nx: samplerstate state 13 getter (state table) (katamari sub_824DDBB0)
BANJO_RENUT_HOOK(sub_8223CFD0, GetSamplerStateHook<14>);  // D3DDevice_GetSamplerState_TrilinearThreshold  // katamari-nx: N&B sub_82636CC0, sampler state 14 getter (state tables, this game index 14)  // gears-nx: samplerstate state 14 getter (state table) (katamari sub_824DDD60)
BANJO_RENUT_HOOK(sub_8223CC48, GetSamplerStateHook<15>);  // D3DDevice_GetSamplerState_AnisotropyBias  // katamari-nx: N&B sub_82636A10, sampler state 15 getter (state tables, this game index 15)  // gears-nx: samplerstate state 15 getter (state table) (katamari sub_824DD9D8)
BANJO_RENUT_HOOK(sub_8223D028, GetSamplerStateHook<16>);  // D3DDevice_GetSamplerState_HGradientExpBias  // katamari-nx: N&B sub_82636D18, sampler state 16 getter (state tables, this game index 16)  // gears-nx: samplerstate state 16 getter (state table) (katamari sub_824DDDB8)
BANJO_RENUT_HOOK(sub_8223D080, GetSamplerStateHook<17>);  // D3DDevice_GetSamplerState_VGradientExpBias  // katamari-nx: N&B sub_82636D70, sampler state 17 getter (state tables, this game index 17)  // gears-nx: samplerstate state 17 getter (state table) (katamari sub_824DDE10)
BANJO_RENUT_HOOK(sub_8223D0D8, GetSamplerStateHook<18>);  // D3DDevice_GetSamplerState_WhiteBorderColorW  // katamari-nx: N&B sub_82636DC8, sampler state 18 getter (state tables, this game index 18)  // gears-nx: samplerstate state 18 getter (state table) (katamari sub_824DDE68)
BANJO_RENUT_HOOK(sub_8223D138, GetSamplerStateHook<19>);  // D3DDevice_GetSamplerState_PointBorderEnable  // katamari-nx: N&B sub_82636E28, sampler state 19 getter (state tables, this game index 19)  // gears-nx: samplerstate state 19 getter (state table) (katamari sub_824DDEC8)
