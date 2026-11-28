// gears-nx (2026-11-28, Chansey's guide, renut_nx_ultimate_base docs/media-compression.md "RAD Bink 1"): Gears of War's
// Bink 1 movies (WarGame/Movies/*.bik, 'BIKi', 1280x720) with H.265 pictures.
//
// NAME.bik.hevc (tools/gears_bik_hevc_pack.py; the web installer later) stands for NAME.bik (the SDK's RXSFDH01
// stand-in, sdk/include/rex/filesystem/sfd_hevc.h): the game reads its movie byte for byte, header, frame offsets and
// Bink audio as they were, but each frame's video data is a 10-byte tag (the movie id and the frame's index) and
// zeros. Bink 1's video decode into the frame buffers is hooked here (sub_82EB2B30, called by BinkDoFrame,
// sub_82EABCE8, as `bl` after its stw r3,736): with a tag at the start of the frame's video data, the H.265 picture of
// that index is decoded on NVDEC (nxvideo, renut_nxvideo) and written into the frame buffers where Bink would have put
// its pixels; without one (an original .bik), Bink decodes as before.
//
// How it was found: BinkOpen is sub_82EA9F20 (the only user of "Not a Bink file." at 0x8201FB68); the frame decode,
// sub_82EB2B30, reads RAD's BINKFRAMEBUFFERS (r3): FrameNum at +20, the set it decodes into FrameNum ^ 1 (which it
// stores itself, as Kameo's build does), sets of 48 bytes from +24 (Y, cR, cB, A, each {Allocate, Buffer, Pitch}), the
// Y plane's size at +4 / +8 and the chroma planes' at +12 / +16; r6 is the frame's video data, which Bink has byte-
// swapped in 32-bit words by then (the guide's first trap), so the tag is read both ways.
#include <switch.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

#include <rex/cvar.h>
#include <rex/filesystem/sfd_hevc.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>
#include <rex/system/xmemory.h>

#if defined(RENUT_NXVIDEO)
#include "nxvideo.h"
#endif

REXCVAR_DEFINE_BOOL(gears_hevc_movies, true, "Gears/Movies",
                    "The movies' H.265 stand-ins (NAME.bik.hevc beside or instead of NAME.bik): their pictures decoded "
                    "on NVDEC into Bink's frame buffers. false: Bink decodes every frame (a stand-in then shows "
                    "nothing). Read at start")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_INT32(gears_hevc_decode_priority, 0x2C, "Gears/Movies",
                     "The game thread's priority while it decodes a movie picture (the base's guide: 0x2C, so the "
                     "thread NVDEC wakes is not left waiting for a core); not on the system core (3). 0: unchanged")
    .range(0, 0x3F)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
// gears-nx (2026-11-28, the intro's stutter): during the start's loading the movie player's thread, at the game's 0x3B,
// waited behind the loading threads (Horizon does not time-slice equal priorities): every picture was written, but late
// and then in a rush. This keeps the thread at this priority from a movie's first picture to its last, and only for a
// thread that cannot run on the system core (its core mask without core 3).
REXCVAR_DEFINE_INT32(gears_hevc_player_priority, 0x2C, "Gears/Movies",
                     "The movie player thread's priority from a movie's first picture to its last (a thread kept off "
                     "the system core only). 0: only while a picture is decoded (gears_hevc_decode_priority)")
    .range(0, 0x3F)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REX_EXTERN(__imp__sub_82EB2B30);  // Bink 1: the video decode into the frame buffers (BinkDoFrame's)

namespace {

using rex::filesystem::SfdHevcMovie;

inline uint32_t Ld32(const uint8_t* base, uint32_t address) {
  uint32_t v;
  std::memcpy(&v, base + address, 4);
  return __builtin_bswap32(v);
}
inline void St32(uint8_t* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, 4);
}

bool On() {
  static const bool on = REXCVAR_GET(gears_hevc_movies);
  return on;
}

// The tag at the start of the frame's video data, as it is or through Bink's 32-bit word swap.
bool FindTag(const uint8_t* p, uint32_t* id, uint32_t* index) {
  if (rex::filesystem::ParseSfdHevcTag(p, id, index)) return true;
  uint8_t s[12];
  for (int w = 0; w < 3; ++w)
    for (int b = 0; b < 4; ++b) s[w * 4 + b] = p[w * 4 + 3 - b];
  return rex::filesystem::ParseSfdHevcTag(s, id, index);
}

#if defined(RENUT_NXVIDEO)
struct Player {
  uint32_t id = 0;
  std::shared_ptr<const SfdHevcMovie> movie;
  NxvDecoder* decoder = nullptr;
  int64_t last = -1;  // the last frame decoded
  std::vector<uint8_t> bytes;
  uint64_t pictures = 0, missed = 0;
  // The time from one picture to the next (index + 1): how evenly the player asked for them.
  uint64_t last_tick = 0;
  int64_t last_index = -1;
  uint32_t late = 0;  // gaps of 45 ms or more (a picture is 33.4 ms)
  uint64_t worst_ticks = 0;
  int64_t worst_index = -1;
  // The player thread raised for the whole movie (gears_hevc_player_priority): its priority before, -1 when not.
  s32 held_priority = -1;
  u64 held_thread = 0;
};
Player g_player;
std::mutex g_mutex;

u64 CurrentThreadId() {
  u64 id = 0;
  svcGetThreadId(&id, CUR_THREAD_HANDLE);
  return id;
}

// Only the thread that was raised can be put back (CUR_THREAD_HANDLE): the startup movies share one player thread.
void ReleasePriority(Player& p) {
  if (p.held_priority >= 0) {
    if (CurrentThreadId() == p.held_thread)
      svcSetThreadPriority(CUR_THREAD_HANDLE, p.held_priority);
    else
      REXLOG_WARN("[gears hevc] the raised player thread is not this one: its priority stays {:#x}",
                  REXCVAR_GET(gears_hevc_player_priority));
  }
  p.held_priority = -1;
}

void ClosePlayer(Player& p) {
  if (p.decoder) {
    NxvStats st{};
    nxv_stats(p.decoder, &st);
    REXLOG_INFO("[gears hevc] {}: {} pictures written, {} not decoded; NVDEC {} ({} frames, {:.2f} ms a frame); "
                "{} gaps of 45 ms or more, the worst {:.1f} ms before picture {}",
                p.movie ? p.movie->name : std::string("?"), p.pictures, p.missed, nxv_is_hw(p.decoder) ? "on" : "off",
                st.frames, st.frames ? (st.send_ms + st.receive_ms + st.transfer_ms) / double(st.frames) : 0.0,
                p.late, armTicksToNs(p.worst_ticks) / 1e6, p.worst_index);
    nxv_close(p.decoder);
  }
  ReleasePriority(p);
  p = Player{};
}

// From the movie's first picture to its last, on a thread kept off the system core.
void HoldPriority(Player& p, uint32_t index) {
  static const int32_t hold = REXCVAR_GET(gears_hevc_player_priority);
  if (hold <= 0) return;
  if (index + 1 >= p.movie->frames.size()) {
    ReleasePriority(p);
    return;
  }
  if (p.held_priority >= 0) return;
  s32 ideal = 0;
  u64 mask = 0;
  s32 old = 0;
  if (R_FAILED(svcGetThreadCoreMask(&ideal, &mask, CUR_THREAD_HANDLE)) || (mask & 0x8) ||
      R_FAILED(svcGetThreadPriority(&old, CUR_THREAD_HANDLE)) || old <= hold)
    return;
  svcSetThreadPriority(CUR_THREAD_HANDLE, hold);
  p.held_priority = old;
  p.held_thread = CurrentThreadId();
  REXLOG_INFO("[gears hevc] {}: the player thread at priority {:#x} (was {:#x}, core mask {:#x}) until its last picture",
              p.movie->name, hold, old, mask);
}

void TimePicture(Player& p, uint32_t index) {
  const uint64_t now = armGetSystemTick();
  if (p.last_index >= 0 && index == uint64_t(p.last_index) + 1) {
    const uint64_t gap = now - p.last_tick;
    if (armTicksToNs(gap) >= 45'000'000) ++p.late;
    if (gap > p.worst_ticks) {
      p.worst_ticks = gap;
      p.worst_index = index;
    }
  }
  p.last_tick = now;
  p.last_index = index;
}

// Frame `index` of the open movie into `pic`: in order from the last one, else from the keyframe at or before it.
bool DecodeFrame(Player& p, uint32_t index, NxvPicture* pic) {
  const auto& frames = p.movie->frames;
  if (index >= frames.size()) return false;
  uint32_t from = uint32_t(p.last + 1);
  if (p.last < 0 || index < from || index > from + 30) {
    uint32_t k = index;
    while (k > 0 && !frames[k].keyframe) --k;
    if (p.last >= 0) nxv_flush(p.decoder);
    from = k;
  }
  int got = 0;
  for (uint32_t i = from; i <= index; ++i) {
    if (!p.movie->ReadFrame(i, &p.bytes)) return false;
    got = nxv_decode(p.decoder, p.bytes.data(), int(p.bytes.size()), pic);
    if (got < 0) {
      p.last = -1;
      return false;
    }
  }
  p.last = index;
  return got == 1;
}

// The picture into one of Bink's planes: `w` x `h` bytes from rows `pitch` apart.
void WritePlane(uint8_t* base, uint32_t buffer, uint32_t pitch, uint32_t w, uint32_t h, const uint8_t* src,
                int src_pitch, int step) {
  if (!buffer || !pitch) return;
  for (uint32_t y = 0; y < h; ++y) {
    uint8_t* dst = base + buffer + size_t(y) * pitch;
    const uint8_t* s = src + size_t(y) * src_pitch;
    if (step == 1) {
      std::memcpy(dst, s, w);
    } else {
      for (uint32_t x = 0; x < w; ++x) dst[x] = s[size_t(x) * step];
    }
  }
  rex::memory::MarkStoreCards(buffer, pitch * h);
}

// The hook's work; false: let Bink decode the frame.
bool DecodeIntoFrameBuffers(PPCContext& ctx, uint8_t* base) {
  const uint32_t fb = ctx.r3.u32, packet = ctx.r6.u32;
  if (!fb || !packet) return false;
  uint32_t id = 0, index = 0;
  if (!FindTag(base + packet, &id, &index)) return false;
  const uint32_t next = Ld32(base, fb + 20) ^ 1u;
  const uint32_t set = fb + 24 + 48 * next;
  const uint32_t y_buffer = Ld32(base, set + 4);
  if (!y_buffer) return false;  // the set Bink would skip too
  std::lock_guard<std::mutex> lock(g_mutex);
  Player& p = g_player;
  if (p.id != id || !p.movie) {
    auto movie = rex::filesystem::FindSfdHevcMovie(id);
    if (!movie) {
      static std::atomic<uint32_t> logged{0};
      if (logged++ < 8) REXLOG_WARN("[gears hevc] a tagged frame of movie id {}, which is not open: Bink decodes it", id);
      return false;
    }
    ClosePlayer(p);
    char why[160] = {};
    p.decoder = nxv_open(NXV_HEVC, nullptr, 0, int(movie->width), int(movie->height), 1, why, sizeof(why));
    if (!p.decoder) {
      REXLOG_ERROR("[gears hevc] {}: no H.265 decoder ({})", movie->name, why);
      return false;
    }
    REXLOG_INFO("[gears hevc] {}: {}x{}, {} frames; {}", movie->name, movie->width, movie->height,
                movie->frames.size(), why);
    p.id = id;
    p.movie = std::move(movie);
  }
  TimePicture(p, index);
  HoldPriority(p, index);
  // The game's threads run at 0x3B and Horizon does not time-slice them: the thread NVDEC wakes waits for a core
  // unless it is raised (the guide). Never above 0x3B on the system core.
  static const int32_t raise = REXCVAR_GET(gears_hevc_decode_priority);
  s32 old_priority = -1;
  if (raise > 0 && svcGetCurrentProcessorNumber() != 3 &&
      R_SUCCEEDED(svcGetThreadPriority(&old_priority, CUR_THREAD_HANDLE)) && old_priority > raise)
    svcSetThreadPriority(CUR_THREAD_HANDLE, raise);
  else
    old_priority = -1;
  NxvPicture pic{};
  const bool decoded = DecodeFrame(p, index, &pic);
  if (old_priority >= 0) svcSetThreadPriority(CUR_THREAD_HANDLE, old_priority);
  St32(base, fb + 20, next);  // as Bink's own decode does
  ctx.r3.u64 = 0;
  if (!decoded) {
    ++p.missed;
    return true;  // the frame's video data is zeros: Bink would draw nothing worth seeing either
  }
  const uint32_t yw = std::min<uint32_t>(Ld32(base, fb + 4), uint32_t(pic.width));
  const uint32_t yh = std::min<uint32_t>(Ld32(base, fb + 8), uint32_t(pic.height));
  const uint32_t cw = std::min<uint32_t>(Ld32(base, fb + 12), uint32_t(pic.width + 1) / 2);
  const uint32_t ch = std::min<uint32_t>(Ld32(base, fb + 16), uint32_t(pic.height + 1) / 2);
  WritePlane(base, y_buffer, Ld32(base, set + 8), yw, yh, pic.data[0], pic.linesize[0], 1);
  // U into cB (set + 24) and V into cR (set + 12), as Blur's hook.
  if (pic.nv12) {
    WritePlane(base, Ld32(base, set + 28), Ld32(base, set + 32), cw, ch, pic.data[1], pic.linesize[1], 2);
    WritePlane(base, Ld32(base, set + 16), Ld32(base, set + 20), cw, ch, pic.data[1] + 1, pic.linesize[1], 2);
  } else {
    WritePlane(base, Ld32(base, set + 28), Ld32(base, set + 32), cw, ch, pic.data[1], pic.linesize[1], 1);
    WritePlane(base, Ld32(base, set + 16), Ld32(base, set + 20), cw, ch, pic.data[2], pic.linesize[2], 1);
  }
  ++p.pictures;
  return true;
}
#endif

}  // namespace

extern "C" REX_FUNC(sub_82EB2B30) {
#if defined(RENUT_NXVIDEO)
  if (On() && DecodeIntoFrameBuffers(ctx, base)) return;
#endif
  __imp__sub_82EB2B30(ctx, base);
}
