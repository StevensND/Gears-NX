// gears-nx (2026-11-22, the user: a "Gyro" row in the game's own controller options menu): probes into UE3's object
// system, step 1 of finding the menu's widgets. gears_probe_find: every 20 s, guest memory 0x30000000-0x9FFFFFFF (the
// mirrors above it left out) is searched for a text, as ASCII and as UTF-16 big-endian, each with its terminating zero;
// every match (16 at most) is logged with the 48 bytes before it, and gears_probe_refs_to, when set (hex), the places
// holding that address as a big-endian word (16 at most) with the 32 bytes around them. A diagnostic only: off unless
// the toml names a text.
#include <switch.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include "cpu/banjo_hot_common.h"

REXCVAR_DEFINE_STRING(gears_probe_find, "", "Gears/Diagnostics",
                      "Diagnostic: search guest memory for this text (ASCII and UTF-16) every 20 s and log the matches")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_name_objects, "", "Gears/Diagnostics",
                      "Diagnostic: with gears_probe_find, also log the objects named by these name indices (hex, comma "
                      "separated): a big-endian {index, 0} pair with a code-segment word (a vtable) 0x20-0x30 bytes "
                      "before it")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_dump_objects, "", "Gears/Diagnostics",
                      "Diagnostic: with gears_probe_find, also log these objects (hex addresses or names, Outer.Name, comma "
                      "separated): name, class, "
                      "outer chain, and their first 0x400 bytes with each word that is an object named")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_gnames, "82FED4F0", "Gears/Diagnostics",
                      "Diagnostic: the address of UE3's name table, a TArray {data, count, max} of FNameEntry pointers "
                      "(COGBox Gears1-Native cheats.cpp, TU5; its data moves between runs)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_gobjects, "82FDD1C4", "Gears/Diagnostics",
                      "Diagnostic: the address of UE3's object table, a TArray of UObject pointers (the same source)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_names_like, "", "Gears/Diagnostics",
                      "Diagnostic: with gears_probe_find, also log the names containing these texts (comma separated)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_class_instances, "", "Gears/Diagnostics",
                      "Diagnostic: with gears_probe_find, also log the objects of these classes (names, comma separated)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);
REXCVAR_DEFINE_STRING(gears_probe_refs_to, "", "Gears/Diagnostics",
                      "Diagnostic: with gears_probe_find, also log the words in guest memory equal to these addresses "
                      "(hex, comma separated)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_BOOL(gears_menu_gyro_row, true, "Gears/Input",
                    "A Gyro row in the game's controller menu (below Triggers): gyro aiming on or off at once, kept "
                    "in this file (gears_gyro_aiming) and in the profile")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REXCVAR_DECLARE(std::string, gears_gyro_aiming);  // gears_gyro.cpp

REX_EXTERN(__imp__sub_8222A6E0);  // FEngineLoop::Tick (COGBox's override, TU5)
REX_EXTERN(__imp__sub_822C7950);  // StaticConstructObject
REX_EXTERN(__imp__sub_822DF090);  // UIScreenObject::GetFocusedControl (r4 recurse, r5 player)
REX_EXTERN(__imp__sub_821A5C10);  // FArray::Insert (r3 array, r4 index, r5 count, r6 element size, r7 align)
REX_EXTERN(__imp__sub_822DD750);  // UIScreenObject::ActivateStateByClass (r4 class, r5 player, r6 out state)
REX_EXTERN(__imp__sub_822E37A8);  // a widget's data store markup (r4 an FString): what SetDescription calls

namespace gears::probes {
uint8_t *GuestBase();
extern std::atomic<int> g_gyro_menu_mode;  // gears_gyro.cpp
}

namespace {

constexpr uint32_t kChunk = 0x10000;

bool Readable(uint32_t address) {
  auto *kernel = rex::system::kernel_state();
  auto *memory = kernel ? kernel->memory() : nullptr;
  auto *heap = memory ? memory->LookupHeap(address) : nullptr;
  if (!heap) return false;
  const auto access = heap->QueryRangeAccess(address, address + kChunk - 1);
  return (uint32_t(access) & uint32_t(rex::memory::PageAccess::kReadOnly)) != 0;
}

std::string Hex(const uint8_t *p, size_t n) {
  static const char *digits = "0123456789ABCDEF";
  std::string s;
  for (size_t i = 0; i < n; ++i) {
    s += digits[p[i] >> 4];
    s += digits[p[i] & 15];
    if ((i & 3) == 3) s += ' ';
  }
  return s;
}

std::string Ascii(const uint8_t *p, size_t n) {
  std::string s;
  for (size_t i = 0; i < n; ++i) s += (p[i] >= 32 && p[i] < 127) ? char(p[i]) : '.';
  return s;
}

// Calls fn(address, host pointer, length) for each run of readable chunks.
template <typename F>
void ForEachRange(uint8_t *base, F &&fn) {
  uint32_t start = 0, end = 0;
  for (uint64_t a = 0x30000000u; a < 0xA0000000u; a += kChunk) {
    const bool ok = Readable(uint32_t(a));
    if (ok && end == uint32_t(a)) {
      end += kChunk;
      continue;
    }
    if (end > start) fn(start, ::banjo::hot::Raw(base, start), end - start);
    start = end = ok ? uint32_t(a) : 0;
    if (ok) end = uint32_t(a) + kChunk;
  }
  if (end > start) fn(start, ::banjo::hot::Raw(base, start), end - start);
}

void Search(uint8_t *base, const std::string &text) {
  std::string ascii = text;
  ascii.push_back('\0');
  std::string utf16;
  for (char c : text) {
    utf16.push_back('\0');
    utf16.push_back(c);
  }
  utf16.append(2, '\0');
  int found = 0;
  for (const std::string *needle : {&ascii, &utf16}) {
    ForEachRange(base, [&](uint32_t guest, const uint8_t *p, uint32_t length) {
      const uint8_t *cur = p, *end = p + length;
      while (found < 16) {
        const void *hit = memmem(cur, size_t(end - cur), needle->data(), needle->size());
        if (!hit) break;
        const auto *h = static_cast<const uint8_t *>(hit);
        const uint32_t at = guest + uint32_t(h - p);
        const size_t back = std::min<size_t>(48, size_t(h - p));
        REXLOG_WARN("[gears ue3] '{}' ({}) at {:08X}; the {} bytes before: {} | {}", text,
                    needle == &ascii ? "ASCII" : "UTF-16", at, back, Hex(h - back, back), Ascii(h - back, back));
        ++found;
        cur = h + 1;
      }
    });
  }
  if (found == 0) REXLOG_WARN("[gears ue3] '{}' not found", text);
}

void Refs(uint8_t *base, const std::string &list) {
  size_t at = 0;
  while (at < list.size()) {
    size_t end = list.find(',', at);
    if (end == std::string::npos) end = list.size();
    const uint32_t value = uint32_t(std::stoul(list.substr(at, end - at), nullptr, 16));
    at = end + 1;
    uint8_t needle[4] = {uint8_t(value >> 24), uint8_t(value >> 16), uint8_t(value >> 8), uint8_t(value)};
    int found = 0;
    ForEachRange(base, [&](uint32_t guest, const uint8_t *p, uint32_t length) {
      const uint8_t *cur = p, *e = p + length;
      while (found < 16) {
        const void *hit = memmem(cur, size_t(e - cur), needle, 4);
        if (!hit) break;
        const auto *h = static_cast<const uint8_t *>(hit);
        const uint32_t where = guest + uint32_t(h - p);
        if ((where & 3) == 0) {
          const size_t back = std::min<size_t>(16, size_t(h - p)), fwd = std::min<size_t>(20, size_t(e - h));
          REXLOG_WARN("[gears ue3] {:08X} held at {:08X}: {}", value, where, Hex(h - back, back + fwd));
          ++found;
        }
        cur = h + 1;
      }
    });
    if (found == 0) REXLOG_WARN("[gears ue3] {:08X}: no word holds it", value);
  }
}

// UE3's UObject keeps its FName {Index, Number} a few words after its vtable (about +0x28 in this engine's age): every
// pair {index, 0} with a word in the code segment 0x20-0x30 bytes before it is a candidate object.
void NameObjects(uint8_t *base, const std::string &list) {
  size_t at = 0;
  while (at < list.size()) {
    size_t end = list.find(',', at);
    if (end == std::string::npos) end = list.size();
    const uint32_t index = uint32_t(std::stoul(list.substr(at, end - at), nullptr, 16));
    at = end + 1;
    const uint8_t needle[8] = {uint8_t(index >> 24), uint8_t(index >> 16), uint8_t(index >> 8), uint8_t(index), 0, 0, 0, 0};
    int found = 0;
    ForEachRange(base, [&](uint32_t guest, const uint8_t *p, uint32_t length) {
      const uint8_t *cur = p, *e = p + length;
      while (found < 24) {
        const void *hit = memmem(cur, size_t(e - cur), needle, 8);
        if (!hit) break;
        const auto *h = static_cast<const uint8_t *>(hit);
        cur = h + 1;
        const uint32_t where = guest + uint32_t(h - p);
        if ((where & 3) != 0) continue;
        for (uint32_t off = 0x20; off <= 0x30; off += 4) {
          if (size_t(h - p) < off || size_t(e - h) < 0x40) continue;
          const uint8_t *o = h - off;
          const uint32_t vt = uint32_t(o[0]) << 24 | uint32_t(o[1]) << 16 | uint32_t(o[2]) << 8 | o[3];
          if (vt < 0x82000000u || vt >= 0x83200000u) continue;
          REXLOG_WARN("[gears ue3] name {:X}: object? {:08X} (name at +{:X}), vtable {:08X}: {}", index, where - off, off,
                      vt, Hex(o, 0x50));
          ++found;
        }
      }
    });
    if (found == 0) REXLOG_WARN("[gears ue3] name {:X}: no object found", index);
  }
}

uint32_t Word(uint8_t *base, uint32_t address) {
  if (address < 0x30000000u || (address & 3) || !Readable(address & ~(kChunk - 1))) return 0;
  const uint8_t *p = ::banjo::hot::Raw(base, address);
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

// UE3's FNameEntry in the name table (read on the console, 2026-11-22): {Index, Flags (8 bytes), HashNext, Name}, the
// name always UTF-16 big-endian. (butInvertLook's copy found by gears_probe_find, {index << 1 | 1, ...}, is another
// structure: the table's entry 0x22DD is another name.)
// The name table's data and count, read again at each pass (OnFrameUe3).
uint32_t g_names = 0, g_name_count = 0;

std::string NameOf(uint8_t *base, uint32_t index) {
  if (index >= g_name_count) return "?";
  const uint32_t entry = Word(base, g_names + index * 4);
  if (!entry) return "?";
  if (Word(base, entry) != index) return "?";
  std::string s;
  const uint8_t *p = ::banjo::hot::Raw(base, entry + 16);
  for (int i = 0; i < 64; ++i) {
    const uint32_t c = uint32_t(p[2 * i]) << 8 | p[2 * i + 1];
    if (c == 0) break;
    s += (c >= 32 && c < 127) ? char(c) : '?';
  }
  return s;
}

// 2026-11-22: a non-zero first word (vtables can sit outside the main code range) and a name that reads back.
bool IsObject(uint8_t *base, uint32_t address) {
  const uint32_t vt = Word(base, address);
  return vt >= 0x80000000u && Word(base, address + 0x2C) < 0x100000 && NameOf(base, Word(base, address + 0x2C)) != "?";
}

// The name table's entries in order; stops after a run of empty slots.
template <typename F>
void ForEachName(uint8_t *base, F &&fn) {
  uint32_t misses = 0;
  for (uint32_t i = 0; i < g_name_count && misses < 4096; ++i) {
    const std::string n = NameOf(base, i);
    if (n == "?") {
      ++misses;
      continue;
    }
    misses = 0;
    if (!fn(i, n)) return;
  }
}

void NamesLike(uint8_t *base, const std::string &list) {
  size_t at = 0;
  while (at < list.size()) {
    size_t end = list.find(',', at);
    if (end == std::string::npos) end = list.size();
    const std::string want = list.substr(at, end - at);
    at = end + 1;
    std::string line;
    int count = 0;
    ForEachName(base, [&](uint32_t i, const std::string &n) {
      if (n.find(want) == std::string::npos) return true;
      line += fmt::format(" {:X}={}", i, n);
      if (++count % 12 == 0) {
        REXLOG_WARN("[gears ue3] names like '{}':{}", want, line);
        line.clear();
      }
      return count < 240;
    });
    if (!line.empty() || count == 0) REXLOG_WARN("[gears ue3] names like '{}':{}", want, count ? line : " none");
  }
}

std::string Describe(uint8_t *base, uint32_t object);

// The objects of the object table whose class (+0x34) is named 'name' (40 at most per class).
void ClassInstances(uint8_t *base, const std::string &list) {
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  const uint32_t objects = Word(base, table), count = Word(base, table + 4);
  REXLOG_WARN("[gears ue3] object table {:08X}: {} objects", objects, count);
  if (!objects || count > 0x100000) return;
  size_t at = 0;
  while (at < list.size()) {
    size_t end = list.find(',', at);
    if (end == std::string::npos) end = list.size();
    const std::string want = list.substr(at, end - at);
    at = end + 1;
    int found = 0;
    for (uint32_t i = 0; i < count && found < 40; ++i) {
      const uint32_t object = Word(base, objects + i * 4);
      if (!object) continue;
      const uint32_t klass = Word(base, object + 0x34);
      if (!klass || NameOf(base, Word(base, klass + 0x2C)) != want) continue;
      REXLOG_WARN("[gears ue3] {} #{}: {:08X} {}", want, found, object, Describe(base, object));
      ++found;
    }
    if (found == 0) REXLOG_WARN("[gears ue3] class '{}': no instances", want);
  }
}

std::string Describe(uint8_t *base, uint32_t object) {
  std::string s = NameOf(base, Word(base, object + 0x2C));
  const uint32_t klass = Word(base, object + 0x34);
  s += " (" + (IsObject(base, klass) ? NameOf(base, Word(base, klass + 0x2C)) : std::string("?")) + ")";
  uint32_t outer = Word(base, object + 0x28);
  for (int i = 0; i < 6 && outer && IsObject(base, outer); ++i) {
    s += " in " + NameOf(base, Word(base, outer + 0x2C));
    outer = Word(base, outer + 0x28);
  }
  return s;
}

// A UTF-16 big-endian FString {data, count, max} at 'address' (count with the terminating zero), or "".
std::string FStringAt(uint8_t *base, uint32_t address) {
  const uint32_t data = Word(base, address), count = Word(base, address + 4), max = Word(base, address + 8);
  if (data < 0x30000000u || (data & 1) || count < 2 || count > max || max > 1024) return "";
  if (!Readable(data & ~(kChunk - 1)) || !Readable((data + 2 * count) & ~(kChunk - 1))) return "";
  std::string s;
  const uint8_t *p = ::banjo::hot::Raw(base, data);
  for (uint32_t i = 0; i + 1 < count; ++i) {
    const uint32_t c = uint32_t(p[2 * i]) << 8 | p[2 * i + 1];
    if (c < 32 || c >= 127) return "";
    s += char(c);
  }
  return s;
}

void DumpOne(uint8_t *base, uint32_t object) {
  REXLOG_WARN("[gears ue3] {:08X}: {}", object, Describe(base, object));
  for (uint32_t off = 0; off < 0x400; off += 4) {
    const uint32_t w = Word(base, object + off);
    if (w >= 0x30000000u && w < 0xA0000000u && IsObject(base, w)) {
      REXLOG_WARN("[gears ue3]   +{:03X} {:08X} -> {}", off, w, Describe(base, w));
    } else if (w >= 0x30000000u && w < 0xA0000000u) {
      const std::string text = FStringAt(base, object + off);
      if (!text.empty()) {
        REXLOG_WARN("[gears ue3]   +{:03X} text '{}'", off, text);
        continue;
      }
      // An array {data, count, max}: its first element named when it is an object, else its first words.
      const uint32_t count = Word(base, object + off + 4), max = Word(base, object + off + 8);
      if (count == 0 || count > max || max >= 65536) {
        REXLOG_WARN("[gears ue3]   +{:03X} {:08X}", off, w);
        continue;
      }
      const uint32_t first = Word(base, w);
      if (IsObject(base, first))
        REXLOG_WARN("[gears ue3]   +{:03X} array {:08X} [{} of {}], [0] {:08X} -> {}", off, w, count, max, first,
                    Describe(base, first));
      else
        REXLOG_WARN("[gears ue3]   +{:03X} array {:08X} [{} of {}]: {:08X} {:08X} {:08X} {:08X} {:08X} {:08X} {:08X} "
                    "{:08X}", off, w, count, max, first, Word(base, w + 4), Word(base, w + 8), Word(base, w + 12),
                    Word(base, w + 16), Word(base, w + 20), Word(base, w + 24), Word(base, w + 28));
    } else if (w != 0) {
      REXLOG_WARN("[gears ue3]   +{:03X} {:08X}", off, w);
    }
  }
}

// Each entry: a hex address, or a name ("Outer.Name" for a name in that direct outer), looked up in the object table
// (the first 4 matches dumped).
void DumpObjects(uint8_t *base, const std::string &list) {
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  size_t at = 0;
  while (at < list.size()) {
    size_t end = list.find(',', at);
    if (end == std::string::npos) end = list.size();
    const std::string entry = list.substr(at, end - at);
    at = end + 1;
    if (entry.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
      const uint32_t object = uint32_t(std::stoul(entry, nullptr, 16));
      if (IsObject(base, object))
        DumpOne(base, object);
      else
        REXLOG_WARN("[gears ue3] {:08X}: not an object", object);
      continue;
    }
    const size_t dot = entry.rfind('.');
    const std::string name = dot == std::string::npos ? entry : entry.substr(dot + 1);
    const std::string outer = dot == std::string::npos ? "" : entry.substr(0, dot);
    const uint32_t objects = Word(base, table), count = Word(base, table + 4);
    int found = 0;
    for (uint32_t i = 0; i < count && count < 0x100000 && found < 4; ++i) {
      const uint32_t object = Word(base, objects + i * 4);
      if (!object || NameOf(base, Word(base, object + 0x2C)) != name) continue;
      if (!outer.empty() && NameOf(base, Word(base, Word(base, object + 0x28) + 0x2C)) != outer) continue;
      DumpOne(base, object);
      ++found;
    }
    if (found == 0) REXLOG_WARN("[gears ue3] '{}': no such object", entry);
  }
}

}  // namespace

namespace gears::probes {

void OnFrameUe3() {
  static const std::string text = REXCVAR_GET(gears_probe_find);
  if (text.empty()) [[likely]]
    return;
  static uint32_t frame = 0;
  if (++frame % 600 != 0) return;  // every 20 s at 30 fps
  // The memory's own base: GuestBase() is the navigation fix-up's, set only once a level has loaded (not in the menus).
  auto *kernel = rex::system::kernel_state();
  uint8_t *const base = kernel && kernel->memory() ? kernel->memory()->virtual_membase() : GuestBase();
  if (!base) return;
  const uint64_t t0 = armTicksToNs(armGetSystemTick());
  static const uint32_t gnames = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gnames), nullptr, 16));
  g_names = Word(base, gnames);
  g_name_count = std::min<uint32_t>(Word(base, gnames + 4), 0x100000);
  REXLOG_WARN("[gears ue3] name table {:08X}: {} names", g_names, g_name_count);
  Search(base, text);
  static const std::string refs = REXCVAR_GET(gears_probe_refs_to);
  if (!refs.empty()) Refs(base, refs);
  static const std::string names = REXCVAR_GET(gears_probe_name_objects);
  if (!names.empty()) NameObjects(base, names);
  static const std::string dumps = REXCVAR_GET(gears_probe_dump_objects);
  if (!dumps.empty()) DumpObjects(base, dumps);
  static const std::string like = REXCVAR_GET(gears_probe_names_like);
  if (!like.empty()) NamesLike(base, like);
  static const std::string classes = REXCVAR_GET(gears_probe_class_instances);
  if (!classes.empty()) ClassInstances(base, classes);
  REXLOG_WARN("[gears ue3] the search took {} ms", (armTicksToNs(armGetSystemTick()) - t0) / 1000000ull);
}

}  // namespace gears::probes

// gears-nx (2026-11-22, the Gyro row, step 1): gears_menu_gyro_row. The open controller menu is a Transient copy of
// GOWMenus_FrontEnd's ControllerSettings, made each time it opens; its butVibration is copied (StaticConstructObject,
// the template's class, outer panelSafeRegion, no name, the template butVibration, as the 360's Object.Clone calls it),
// moved below the last row (Top +0x40 = 434: the rows are 34 apart, butVibration's Top 332; its top dock target +0x170
// cleared) and given to the panel with InsertChild (the vtable's +216: child, index -1, rename). Once per panel.
namespace {

constexpr uint32_t kImageBase = 0x82000000u, kImageSize = 0x10F0000u;
constexpr uint32_t kCodeBase = 0x82180000u, kCodeSize = 0xD59FB8u;
constexpr uint32_t kGLog = 0x82F98D98u;  // COGBox's cheats.cpp (TU5)

void S32(uint8_t *base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(::banjo::hot::Raw(base, address), &value, 4);
}

void CallGuest(PPCContext &ctx, uint8_t *base, uint32_t target) {
  PPCFunc *function = nullptr;
  if (target - kCodeBase < kCodeSize)
    std::memcpy(&function, base + uint64_t(kImageBase) + kImageSize + uint64_t(target - kCodeBase) * 2,
                sizeof(function));
  if (!function) [[unlikely]] {
    ctx.last_indirect_target = target;
    function = rex::runtime::ResolveIndirectFunction(target);
  }
  function(ctx, base);
}

bool InTransient(uint8_t *base, uint32_t object) {
  uint32_t outer = Word(base, object + 0x28);
  for (int i = 0; i < 8 && outer; ++i) {
    const uint32_t next = Word(base, outer + 0x28);
    if (!next) return NameOf(base, Word(base, outer + 0x2C)) == "Transient";
    outer = next;
  }
  return false;
}



// The Gyro row's own profile setting: a copy of "Controller Vibration" (its values Off 0 / On 3 and their names) under
// Id kGyroId and the name butVibration (an existing name no setting has), appended to the live
// WarProfileSettings' ProfileSettingIds (+0x40), ProfileSettings (+0x4C: {owner, Id, type, value, value2}) and
// ProfileMappings (+0x70) with FArray::Insert. The game never reads it from the saved profile: the value lives in the
// toml (gears_gyro_aiming), set into the setting when it is made and written back when the row changes it.
constexpr uint32_t kGyroId = 7001;
uint32_t g_profile = 0, g_gyro_name = 0;
uint32_t g_gyro_values = 0;  // our array provider's Values array (names in ValueMappings' order: off, on)
int g_gyro_last = -1;

void ArrayInsert(PPCContext &ctx, uint8_t *base, uint32_t array, uint32_t index, uint32_t n, uint32_t size,
                 uint32_t align) {
  ctx.r3.u64 = array;
  ctx.r4.u64 = index;
  ctx.r5.u64 = n;
  ctx.r6.u64 = size;
  ctx.r7.u64 = align;
  __imp__sub_821A5C10(ctx, base);
}

uint32_t ValueEntry(uint8_t *base, uint32_t profile, uint32_t id) {
  const uint32_t data = Word(base, profile + 0x4C), n = Word(base, profile + 0x50);
  for (uint32_t i = 0; i < n && i < 4096; ++i)
    if (Word(base, data + i * 20 + 4) == id) return data + i * 20;
  return 0;
}

bool GyroOnNow() {
  const int menu = gears::probes::g_gyro_menu_mode.load(std::memory_order_relaxed);
  if (menu >= 0) return menu != 0;
  static const std::string mode = REXCVAR_GET(gears_gyro_aiming);
  return mode != "off";
}

bool EnsureGyroSetting(PPCContext &ctx, uint8_t *base, uint32_t profile) {
  const uint32_t ids = Word(base, profile + 0x40), id_count = Word(base, profile + 0x44);
  for (uint32_t i = 0; i < id_count && i < 4096; ++i)
    if (Word(base, ids + i * 4) == kGyroId) return true;
  const uint32_t map_count = Word(base, profile + 0x74);  // one id (the version number) may have no mapping
  const uint32_t saved_value = ValueEntry(base, profile, kGyroId);  // read back with a saved profile
  const uint32_t value_count_now = Word(base, profile + 0x50);
  if (id_count < 3 || value_count_now < id_count || value_count_now > id_count + 2 || map_count < 3 ||
      map_count > id_count) {
    REXLOG_WARN("[gears row] profile {:08X}: ids {} values {} mappings {}: not the expected layout", profile, id_count,
                Word(base, profile + 0x50), Word(base, profile + 0x74));
    return false;
  }
  // The mappings' stride: the second and third entries start with the second and third ids.
  const uint32_t maps = Word(base, profile + 0x70);
  // The mappings' stride: the first stride at which the next two entries also start with ids (not the first's).
  auto is_id = [&](uint32_t v) {
    for (uint32_t i = 0; i < id_count; ++i)
      if (Word(base, ids + i * 4) == v) return true;
    return false;
  };
  uint32_t stride = 0;
  for (uint32_t s = 8; s <= 256 && !stride; s += 4) {
    const uint32_t a = Word(base, maps), b = Word(base, maps + s), c = Word(base, maps + 2 * s);
    if (b != a && c != a && c != b && is_id(b) && is_id(c)) stride = s;
  }
  uint32_t vib = 0;
  for (uint32_t i = 0; i < map_count && stride; ++i)
    if (Word(base, maps + i * stride) == 1) vib = maps + i * stride;
  const uint32_t vib_value = ValueEntry(base, profile, 1);
  if (!stride || !vib || !vib_value || NameOf(base, Word(base, vib + 4)) != "Controller Vibration") {
    REXLOG_WARN("[gears row] profile {:08X}: stride {}, vibration mapping {:08X} ('{}'), value {:08X}: stopped", profile,
                stride, vib, vib ? NameOf(base, Word(base, vib + 4)) : std::string(), vib_value);
    return false;
  }
  // Its arrays: (data, count, max) triples; ValueMappings is the one with 2 elements.
  uint32_t vm_off = 0;
  for (uint32_t off = 12; off + 12 <= stride; off += 4) {
    const uint32_t d = Word(base, vib + off), c = Word(base, vib + off + 4), m = Word(base, vib + off + 8);
    if (d >= 0x30000000u && d < 0xA0000000u && c == 2 && m >= 2 && m < 64) vm_off = off;
  }
  if (!vm_off) {
    REXLOG_WARN("[gears row] vibration mapping: no ValueMappings array found (stride {})", stride);
    return false;
  }
  const uint32_t vm_count = Word(base, vib + vm_off + 4);
  const uint32_t vm_size = 12;  // {Id, Name}
  std::vector<uint8_t> entry(stride), values(vm_count * vm_size), value(20);
  std::memcpy(entry.data(), ::banjo::hot::Raw(base, vib), stride);
  std::memcpy(values.data(), ::banjo::hot::Raw(base, Word(base, vib + vm_off)), values.size());
  std::memcpy(value.data(), ::banjo::hot::Raw(base, vib_value), 20);

  ArrayInsert(ctx, base, profile + 0x70, map_count, 1, stride, 8);
  const uint32_t added = Word(base, profile + 0x70) + map_count * stride;
  std::memcpy(::banjo::hot::Raw(base, added), entry.data(), stride);
  S32(base, added, kGyroId);
  // Its name: an existing one no setting uses, butVibration (the widget's own: 0x45EB), as markup parses a name with a
  // number suffix ("Controller Vibration_7") into a new name rather than the index and number.
  S32(base, added + 4, g_gyro_name);
  S32(base, added + 8, 0);
  for (uint32_t off = 12; off + 12 <= stride; off += 4) {  // no array shared with the vibration's entry
    const uint32_t d = Word(base, added + off), c = Word(base, added + off + 4), m = Word(base, added + off + 8);
    if (off != vm_off && d >= 0x30000000u && d < 0xA0000000u && c <= m && m < 4096 && c == 0) {
      S32(base, added + off, 0);
      S32(base, added + off + 8, 0);
    }
  }
  S32(base, added + vm_off, 0);
  S32(base, added + vm_off + 4, 0);
  S32(base, added + vm_off + 8, 0);
  ArrayInsert(ctx, base, added + vm_off, 0, vm_count, vm_size, 4);
  std::memcpy(::banjo::hot::Raw(base, Word(base, added + vm_off)), values.data(), values.size());

  if (!saved_value) {
    const uint32_t value_count = Word(base, profile + 0x50);
    ArrayInsert(ctx, base, profile + 0x4C, value_count, 1, 20, 8);
    const uint32_t new_value = Word(base, profile + 0x4C) + value_count * 20;
    std::memcpy(::banjo::hot::Raw(base, new_value), value.data(), 20);
    S32(base, new_value + 4, kGyroId);
    S32(base, new_value + 12, GyroOnNow() ? 3 : 0);
  }

  ArrayInsert(ctx, base, profile + 0x40, id_count, 1, 4, 4);
  S32(base, Word(base, profile + 0x40) + id_count * 4, kGyroId);
  REXLOG_WARN("[gears row] profile {:08X}: setting {} added (mapping stride {}, ValueMappings at +{:X}, {} values), "
              "value {}", profile, kGyroId, stride, vm_off, vm_count, GyroOnNow() ? 3 : 0);
  return true;
}

// An array provider's Values: its (data, count, max) triple with 2 names.
uint32_t FindValues(uint8_t *base, uint32_t sub) {
  for (uint32_t off = 0x3C; off < 0x100; off += 4) {
    const uint32_t d = Word(base, sub + off), c = Word(base, sub + off + 4), m = Word(base, sub + off + 8);
    if (d >= 0x30000000u && d < 0xA0000000u && c == 2 && m >= 2 && m < 64 && d != Word(base, sub + 0x28) &&
        NameOf(base, Word(base, d)) != "?" && NameOf(base, Word(base, d + 8)) != "?")
      return sub + off;
  }
  return 0;
}

// The profile's data provider (UIDataProvider_OnlineProfileSettings) builds, once, ProfileSettingsArrayProviders: per
// id-mapped setting {Id, Name (8 bytes), a UIDataProvider_OnlineProfileSettingsArray}, through which an option button
// gets its values. Ours gets an entry: a copy of the vibration's array provider with our Id and name (found in it as the
// pair {1, "Controller Vibration"}) and its own copy of the Values (names, 8 bytes each).
bool EnsureGyroProvider(PPCContext &ctx, uint8_t *base, uint32_t provider) {
  uint32_t list_off = 0;
  for (uint32_t off = 0x3C; off < 0x200 && !list_off; off += 4) {
    const uint32_t d = Word(base, provider + off), c = Word(base, provider + off + 4), m = Word(base, provider + off + 8);
    if (d < 0x30000000u || d >= 0xA0000000u || c < 3 || c > m || m > 1024) continue;
    const uint32_t sub = Word(base, d + 12);
    if (sub && IsObject(base, sub) &&
        NameOf(base, Word(base, Word(base, sub + 0x34) + 0x2C)) == "UIDataProvider_OnlineProfileSettingsArray")
      list_off = off;
  }
  if (!list_off) {
    REXLOG_WARN("[gears row] provider {:08X}: no ProfileSettingsArrayProviders found", provider);
    return false;
  }
  const uint32_t list = Word(base, provider + list_off), n = Word(base, provider + list_off + 4);
  uint32_t vib_sub = 0, vib_name = 0;
  for (uint32_t i = 0; i < n; ++i) {
    if (Word(base, list + i * 16) == kGyroId) {
      g_gyro_values = FindValues(base, Word(base, list + i * 16 + 12));
      return true;
    }
    if (Word(base, list + i * 16) == 1) {
      vib_name = Word(base, list + i * 16 + 4);
      vib_sub = Word(base, list + i * 16 + 12);
    }
  }
  if (!vib_sub || !IsObject(base, vib_sub)) {
    REXLOG_WARN("[gears row] provider {:08X}: no vibration entry among {}", provider, n);
    return false;
  }
  ctx.r3.u64 = Word(base, vib_sub + 0x34);
  ctx.r4.u64 = Word(base, vib_sub + 0x28);
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = vib_sub;
  ctx.r8.u64 = Word(base, kGLog);
  ctx.r9.u64 = 0xFFFFFFFFu;
  ctx.r10.u64 = 0;
  __imp__sub_822C7950(ctx, base);
  const uint32_t sub = ctx.r3.u32;
  if (!sub || !IsObject(base, sub)) return false;
  bool patched = false;
  for (uint32_t off = 0x3C; off < 0x100; off += 4) {
    if (!patched && Word(base, sub + off) == 1 && Word(base, sub + off + 4) == vib_name) {
      S32(base, sub + off, kGyroId);
      S32(base, sub + off + 4, g_gyro_name);
      S32(base, sub + off + 8, 0);
      patched = true;
      continue;
    }
    // Values: an array of names (8 bytes each); our own copy of its elements.
    const uint32_t d = Word(base, sub + off), c = Word(base, sub + off + 4), m = Word(base, sub + off + 8);
    if (d >= 0x30000000u && d < 0xA0000000u && c >= 1 && c <= m && m < 64 && d != Word(base, sub + 0x28)) {
      std::vector<uint8_t> names(c * 8);
      std::memcpy(names.data(), ::banjo::hot::Raw(base, d), names.size());
      S32(base, sub + off, 0);
      S32(base, sub + off + 4, 0);
      S32(base, sub + off + 8, 0);
      ArrayInsert(ctx, base, sub + off, 0, c, 8, 4);
      std::memcpy(::banjo::hot::Raw(base, Word(base, sub + off)), names.data(), names.size());
      off += 8;
    }
  }
  ArrayInsert(ctx, base, provider + list_off, n, 1, 16, 4);
  const uint32_t entry = Word(base, provider + list_off) + n * 16;
  S32(base, entry, kGyroId);
  S32(base, entry + 4, g_gyro_name);
  S32(base, entry + 8, 0);
  S32(base, entry + 12, sub);
  g_gyro_values = FindValues(base, sub);
  REXLOG_WARN("[gears row] provider {:08X}: array provider {:08X} (copy of {:08X}, id/name {}) added at +{:X}[{}]",
              provider, sub, vib_sub, patched ? "patched" : "NOT FOUND", list_off, n);
  return patched;
}

// The toml's gears_gyro_aiming line, replaced or appended.
void SaveGyroMode(bool on) {
  static const char kPath[] = "/switch/gears-nx/gears.toml";
  std::string text;
  if (FILE *f = fopen(kPath, "rb")) {
    char buffer[4096];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0) text.append(buffer, n);
    fclose(f);
  }
  const std::string line = std::string("gears_gyro_aiming = \"") + (on ? "aim" : "off") + "\"";
  // gears-nx (2026-11-23): before the first [table]. Appended at the end, the line fell into the last table
  // ([input_p2]), where it is that table's key and not the setting. Every line of it is removed first, wherever it is.
  static const char kComment[] = "# gears-nx: the controller menu's Gyro row";
  std::string kept;
  for (size_t at = 0; at < text.size();) {
    size_t end = text.find('\n', at);
    end = end == std::string::npos ? text.size() : end + 1;
    const std::string_view one(text.data() + at, end - at);
    if (one.rfind("gears_gyro_aiming", 0) != 0 && one.rfind(kComment, 0) != 0) kept.append(one);
    at = end;
  }
  text = std::move(kept);
  if (!text.empty() && text.back() != '\n') text += '\n';
  const size_t table = text.rfind('[', 0) == 0 ? 0 : text.find("\n[");
  const size_t at = table == std::string::npos ? text.size() : table == 0 ? 0 : table + 1;
  text.insert(at, std::string(kComment) + "\n" + line + "\n");
  if (FILE *f = fopen(kPath, "wb")) {
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
  }
  REXLOG_WARN("[gears row] toml: {}", line);
}

// The row's steps in the log (off: some twenty lines on the SD card at each opening took 25 to 60 ms, a frame or
// two; and a line at each opening and closing of the menu). Its errors are always logged.
constexpr bool kRowDetail = false;
#define ROW_DETAIL(...) do { if (kRowDetail) REXLOG_WARN(__VA_ARGS__); } while (0)

// gears-nx (2026-11-23): one entry per menu that got the row. Reopening the menu can leave the previous copy of
// the scene alive for a while (until the collector runs) next to the new one: each gets a row of its own, built
// only from its own widgets, and dies with it.
struct RowEntry {
  uint32_t row = 0, scene = 0, label = 0, description = 0, focused = 0;
  std::string shown;       // the value the row showed last
    bool first_seen = true;  // nothing shown yet (just built)
  uint32_t sibling = 0;                            // the menu's own butVibration (the engine's copy)
  uint32_t sibling_flags_hi = 0, sibling_flags_lo = 0;  // its flags (+8, 8 bytes) when the row was built
  bool marked = false;                             // its new flags already given to ours
  bool forgot = false;                             // the package let go of it once closed (before marking)
  std::unordered_set<uint32_t> menu;  // once closed: the menu's objects (ForgetReferences)
};
std::vector<RowEntry> g_rows;
uint32_t g_state_enabled = 0, g_state_disabled = 0;  // the glow: the label enabled

// While our row has the focus, ButtonBar's lblDescription says what it does (sub_822E37A8, as SetDescription does:
// r3 the label, r4 an FString, plain text being markup too; the text and the FString on a frame of our own).
// Still a live object: the object table's slot at its index (+4) still holds it. A destroyed object's slot is emptied
// or reused, while its memory can keep looking like an object for a while (the menu's scene, after the menu closed).
bool Alive(uint8_t *base, uint32_t object) {
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  if (!object) return false;
  const uint32_t objects = Word(base, table), count = Word(base, table + 4), index = Word(base, object + 4);
  return objects && index < count && count < 0x100000 && Word(base, objects + index * 4) == object;
}

// gears-nx (2026-11-23): the package's objects (GOWMenus_FrontEnd: the templates' Kismet events and sequence objects,
// 40E12660 and 40E126F0 in the crashes' dumps) keep pointers to the copied menu's objects (the row, its components,
// its states) after the menu is closed; the collector followed them once the menu was freed (reads of freed memory).
// While a closed copy of the menu is still alive: its objects are gathered (every object whose outer chain reaches its
// scene), and every reference to one of them in the package's objects (words up to the next object's header, and the
// elements of their arrays) is set to 0. An exact match against live objects: nothing else is touched.
uint32_t RawWord(uint8_t *base, uint32_t address);
uint32_t g_vibration_template = 0, g_label_template = 0;  // the package's butVibration and lblVibration
uint32_t g_scene_template = 0;                            // ... and their scene, ControllerSettings
std::atomic<bool> g_menu_opening{false};  // StaticConstructObject made a copy of one of them
uint32_t g_engine_frame = 0;               // FEngineLoop::Tick's count
std::atomic<uint32_t> g_menu_made_frame{0};  // the frame the menu's copy was made in (the hook saw it)
uint32_t g_name_vibration = 0;  // the name butVibration (RowTest resolves it)
const char *g_build_where = "by the periodic scan";  // where the next row is built (the build's log line)
int ForgetReferences(uint8_t *base, RowEntry &e, const char *when) {
  const uint32_t scene = e.scene;
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  const uint32_t objects = Word(base, table), count = Word(base, table + 4);
  if (!objects || count > 0x100000 || !g_vibration_template || !scene) return 0;
  std::unordered_map<uint32_t, bool> readable;  // by 64 KB chunk: Readable's heap query once each
  auto ok = [&](uint32_t a) {
    if (a < 0x30000000u || a >= 0xA0000000u) return false;
    const uint32_t chunk = a & ~(kChunk - 1);
    const auto it = readable.find(chunk);
    if (it != readable.end()) return it->second;
    return readable[chunk] = Readable(chunk);
  };
  // The package: the templates' outermost outer.
  uint32_t package = g_vibration_template;
  for (int n = 0; n < 16 && ok(package + 0x28) && RawWord(base, package + 0x28); ++n)
    package = RawWord(base, package + 0x28);
  // The package's objects once (it stays loaded), the closed menu's once per closing (it makes no new ones).
  static std::vector<uint32_t> package_objects;
  std::unordered_set<uint32_t> &menu = e.menu;
  const bool gather_package = package_objects.empty(), gather_menu = menu.empty();
  for (uint32_t i = 0; i < count && (gather_package || gather_menu); ++i) {
    const uint32_t object = RawWord(base, objects + i * 4);
    if (!object || !ok(object)) continue;
    uint32_t o = object, top = object;
    bool in_menu = false;
    for (int n = 0; n < 16 && o; ++n) {
      if (o == scene) {
        in_menu = true;
        break;
      }
      top = o;
      o = ok(o + 0x28) ? RawWord(base, o + 0x28) : 0;
    }
    if (in_menu && gather_menu) menu.insert(object);
    else if (!in_menu && top == package && gather_package) package_objects.push_back(object);
  }
  int found = 0;
  for (const uint32_t object : package_objects) {
    for (uint32_t off = 0x3C; off < 0x400; off += 4) {
      const uint32_t a = object + off;
      if (!ok(a)) break;
      const uint32_t w = RawWord(base, a);
      if (off > 0x3C && w >= 0x82000000u && w < 0x82180000u && IsObject(base, a)) break;  // the next object
      if (menu.count(w)) {
        ROW_DETAIL("[gears row] {}: {} +{:X} pointed to {}: cleared", when, Describe(base, object), off,
                    Describe(base, w));
        S32(base, a, 0);
        ++found;
        continue;
      }
      if (w < 0x30000000u || w >= 0xA0000000u || off + 12 > 0x400 || !ok(a + 8)) continue;
      const uint32_t c = RawWord(base, a + 4), m = RawWord(base, a + 8);
      if (c == 0 || c > m || m > 4096 || !ok(w) || !ok(w + c * 4 - 1)) continue;
      for (uint32_t k = 0; k < c; ++k) {
        const uint32_t e = RawWord(base, w + k * 4);
        if (!menu.count(e)) continue;
        ROW_DETAIL("[gears row] {}: {} +{:X}[{}] pointed to {}: cleared", when, Describe(base, object), off, k,
                    Describe(base, e));
        S32(base, w + k * 4, 0);
        ++found;
      }
    }
  }
  if (found)
    ROW_DETAIL("[gears row] {}: scene {:08X} ({} objects): {} references from the package's {} objects cleared", when,
                scene, menu.size(), found, package_objects.size());
  return found;
}

// gears-nx (2026-11-23): the crashes' mechanism. Closing the menu marks its objects (the engine's flags) and the
// collector purges them even while referenced; ours (the row, its label and their subobjects, made by StaticConstructObject)
// were not marked: a package event (+E8, the activator) kept the row alive while its panel was purged, and the next
// pass followed the row's outer into freed memory. The menu's own butVibration shows the flags closing sets (those it
// did not have when the row was built): ours get them too, and go with the menu.
void MarkLikeSibling(uint8_t *base, RowEntry &e) {
  // Closed, and the package's references cleared first: once marked, the row can be purged at the next pass, and a
  // reference left to it then points into freed memory (U38's crash: the template's EnteredStateEvent +E8).
  if (e.marked || !e.forgot || !e.sibling || !e.shown.empty() || e.first_seen || !Alive(base, e.sibling)) return;
  const uint32_t hi = Word(base, e.sibling + 8) & ~e.sibling_flags_hi;
  const uint32_t lo = Word(base, e.sibling + 12) & ~e.sibling_flags_lo;
  if (!hi && !lo) return;
  e.marked = true;
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  const uint32_t objects = Word(base, table), count = Word(base, table + 4);
  int marked = 0;
  for (uint32_t i = 0; objects && i < count && count < 0x100000; ++i) {
    const uint32_t object = RawWord(base, objects + i * 4);
    if (!object) continue;
    bool ours = false;  // the row, the label, or an object inside them
    for (uint32_t o = object, n = 0; o && n < 8 && !ours; ++n) {
      ours = o == e.row || (e.label && o == e.label);
      o = RawWord(base, o + 0x28);
    }
    if (!ours) continue;
    S32(base, object + 8, Word(base, object + 8) | hi);
    S32(base, object + 12, Word(base, object + 12) | lo);
    ++marked;
  }
  ROW_DETAIL("[gears row] menu closing: butVibration {:08X} got flags {:08X}{:08X}; {} objects of ours marked too",
              e.sibling, hi, lo, marked);
}

void OnFrameRow(PPCContext &ctx, uint8_t *base) {
  // gears-nx (2026-11-23): the game crashed in the pause menu's controller options after the front end's menu had been
  // used: these calls went on into its destroyed scene. Every object used here must still be in the object table.
  for (RowEntry &e : g_rows) {
    if (e.description && !Alive(base, e.description)) e.description = 0;  // ButtonBar's, another scene
    MarkLikeSibling(base, e);
  }
  std::erase_if(g_rows, [&](const RowEntry &e) {
    // (Nothing searched once dead: its address belongs to other objects by then.)
    return !Alive(base, e.row) || !Alive(base, e.scene) || (e.label && !Alive(base, e.label)) ||
           Word(base, e.row + 0x114) != 7;
  });
  if (g_profile && !Alive(base, g_profile)) g_profile = 0;
  // The toml keeps the value once it has been the same for a second (one write for a change).
  static int saved_mode = GyroOnNow() ? 1 : 0;
  static uint32_t stable_frames = 0;
  if (g_gyro_last >= 0 && g_gyro_last != saved_mode && ++stable_frames >= 30) {
    saved_mode = g_gyro_last;
    stable_frames = 0;
    SaveGyroMode(saved_mode != 0);
  }
  if (g_rows.empty()) return;
  const PPCContext saved = ctx;
  const uint32_t frame = ctx.r1.u32 - 512;
  S32(base, frame, ctx.r1.u32);
  ctx.r1.u64 = frame;
  static uint32_t forget_frame = 0;
  const bool forget_now = ++forget_frame % 6 == 0;
  for (RowEntry &e : g_rows) {
    // A closed copy of the menu (the row shows nothing) still alive: the package lets go of its objects.
    if (forget_now && e.shown.empty() && !e.first_seen) ForgetReferences(base, e, "menu closed");
    // Real time: the value the row shows (+0x280, the option's text) is one of our Values' names; [1] is on. Only a
    // change of it counts (the user's: the first value shown is the one the menu opened with), so a hidden copy of
    // the menu changes nothing. The gyro follows it at once, the profile's entry too, the toml a second later.
    if (g_gyro_values) {
      const std::string shown = FStringAt(base, e.row + 0x280);
      if (shown != e.shown) {
        const bool first = e.first_seen;
        e.first_seen = false;
        e.shown = shown;
        if (shown.empty() && !first) {  // the menu has just closed: the package lets go of it now
          ForgetReferences(base, e, "menu closed");
          e.forgot = true;
        }
        const uint32_t names = Word(base, g_gyro_values);
        auto same = [](const std::string &x, const std::string &y) {
          if (x.size() != y.size() || x.empty()) return false;
          for (size_t i = 0; i < x.size(); ++i)
            if (std::tolower(uint8_t(x[i])) != std::tolower(uint8_t(y[i]))) return false;
          return true;
        };
        int on = -1;
        if (same(shown, NameOf(base, Word(base, names)))) on = 0;
        if (same(shown, NameOf(base, Word(base, names + 8)))) on = 1;
        ROW_DETAIL("[gears row] row {:08X} shows '{}' (values '{}', '{}'): {}{}", e.row, shown,
                    NameOf(base, Word(base, names)), NameOf(base, Word(base, names + 8)),
                    on < 0 ? "?" : on ? "on" : "off", first ? " (as opened)" : "");
        if (!first && on >= 0 && on != g_gyro_last) {
          g_gyro_last = on;
          stable_frames = 0;
          gears::probes::g_gyro_menu_mode.store(on, std::memory_order_relaxed);
          if (g_profile) {
            const uint32_t entry = ValueEntry(base, g_profile, kGyroId);
            if (entry) S32(base, entry + 12, on ? 3 : 0);
          }
        }
      }
    }
    ctx.r3.u64 = e.scene;
    ctx.r4.u64 = 1;  // recurse: the widget itself, not the panel
    ctx.r5.u64 = 0;
    __imp__sub_822DF090(ctx, base);
    const uint32_t focused = ctx.r3.u32;
    // The glow: each row's event sequence (UIAction_EnableOnFocus) enables its label (LabelBackground lit) while it
    // has the focus and disables it after; ours shares the template's sequence, so it is done here
    // (ActivateStateByClass).
    auto label_state = [&](uint32_t state_class) {
      if (!e.label || !state_class) return;
      S32(base, frame + 64, 0);
      ctx.r3.u64 = e.label;
      ctx.r4.u64 = state_class;
      ctx.r5.u64 = 0;
      ctx.r6.u64 = frame + 64;
      __imp__sub_822DD750(ctx, base);
    };
    if (focused == e.row && e.focused != e.row) label_state(g_state_enabled);
    if (focused != e.row && e.focused == e.row) label_state(g_state_disabled);
    if (focused == e.row && e.focused != e.row && e.description) {
      static const char kText[] = "Active o desactive el apuntado con el giroscopio del mando.";
      const uint32_t text = frame + 128, string = frame + 96;
      uint8_t *p = ::banjo::hot::Raw(base, text);
      for (uint32_t i = 0; i < sizeof(kText); ++i) {
        p[2 * i] = 0;
        p[2 * i + 1] = uint8_t(kText[i]);
      }
      S32(base, string, text);
      S32(base, string + 4, sizeof(kText));
      S32(base, string + 8, sizeof(kText));
      ctx.r3.u64 = e.description;
      ctx.r4.u64 = string;
      __imp__sub_822E37A8(ctx, base);
      ROW_DETAIL("[gears row] focus on the Gyro row {:08X}: description set", e.row);
    }
    e.focused = focused;
  }
  ctx = saved;
}

// A guest word read without the mapping check (Word's heap query is slow over 74,000 objects): only for addresses
// known to be mapped (the object table's entries and the objects they point to).
uint32_t RawWord(uint8_t *base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, ::banjo::hot::Raw(base, address), 4);
  return __builtin_bswap32(value);
}

// Writes 'text' over a UTF-16 FString's characters when it fits in the buffer the string already has.
bool SetFString(uint8_t *base, uint32_t address, const char *text) {
  const uint32_t data = Word(base, address), max = Word(base, address + 8);
  const uint32_t length = uint32_t(std::strlen(text)) + 1;
  if (!data || length > max) return false;
  uint8_t *p = ::banjo::hot::Raw(base, data);
  for (uint32_t i = 0; i < length; ++i) {
    p[2 * i] = 0;
    p[2 * i + 1] = uint8_t(text[i]);
  }
  S32(base, address + 4, length);
  return true;
}


// StaticConstructObject leaves the copy's arrays and strings on the template's buffers: destroyed later (its scene
// closed, the garbage collected), the copy would free them, and the package's template would point into freed memory
// (the collector then crashed reading it). Each (data, count, max) triple of the copy whose data is the template's
// gets its own buffer (GMalloc's Malloc) with the same bytes, read at up to 8 bytes an element. Scanned up to the next
// object header.
uint32_t DetachShared(PPCContext &ctx, uint8_t *base, uint32_t copy, uint32_t archetype, uint32_t limit) {
  const uint32_t gmalloc = Word(base, 0x82FCDE14u);
  if (!gmalloc) return 0;
  uint32_t detached = 0;
  for (uint32_t off = 0x3C; off + 12 <= limit; off += 4) {
    if (off > 0x40 && Word(base, copy + off) >= 0x82000000u && Word(base, copy + off) < 0x82180000u &&
        IsObject(base, copy + off))
      break;  // the next object
    const uint32_t d = Word(base, copy + off), c = Word(base, copy + off + 4), m = Word(base, copy + off + 8);
    if (d < 0x30000000u || d >= 0xA0000000u || d != Word(base, archetype + off) || c == 0 || c > m || m > 4096)
      continue;
    ctx.r3.u64 = gmalloc;
    ctx.r4.u64 = m * 8;
    ctx.r5.u64 = 8;
    CallGuest(ctx, base, Word(base, Word(base, gmalloc) + 4));
    const uint32_t buffer = ctx.r3.u32;
    if (!buffer) continue;
    std::memcpy(::banjo::hot::Raw(base, buffer), ::banjo::hot::Raw(base, d), c * 8);
    S32(base, copy + off, buffer);
    ++detached;
    off += 8;
  }
  return detached;
}

// The copy's event provider (+0xA4, UIComp_Event) is the template's, whose Kismet sequence keeps the activator of its
// events (the value-changed event's: our row) in the package's objects, a dead pointer once the copy is destroyed: the
// next opening of the menu duplicates the template with it and crashes. A widget needs one (initializing it calls
// it), so the copy gets its own: a copy of the template component's archetype (the class default's
// WidgetEventComponent, without editor-linked events), its outer the copy.
void OwnEventProvider(PPCContext &ctx, uint8_t *base, uint32_t widget) {
  const uint32_t comp = Word(base, widget + 0xA4);
  if (!comp || !IsObject(base, comp)) return;
  const uint32_t def = Word(base, comp + 0x38);
  if (!def || !IsObject(base, def)) return;
  ctx.r3.u64 = Word(base, comp + 0x34);
  ctx.r4.u64 = widget;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = def;
  ctx.r8.u64 = Word(base, kGLog);
  ctx.r9.u64 = 0xFFFFFFFFu;
  ctx.r10.u64 = 0;
  __imp__sub_822C7950(ctx, base);
  const uint32_t own = ctx.r3.u32;
  ROW_DETAIL("[gears row] {:08X}: event provider {} -> {:08X} (from {})", widget, Describe(base, comp), own,
              Describe(base, def));
  if (!own || !IsObject(base, own)) return;
  S32(base, widget + 0xA4, own);
  // gears-nx (2026-11-23): the copy still shared the template component's subobjects (its UISequence, with the
  // template's state events): our row's focus changes went into the package's sequence (EnteredStateEvent and
  // LeftStateEvent +E8, the sequence's lists), which outlived the menu and kept the row for the collector after its
  // panel was freed (the crash). Each subobject of the template component (its outer) gets a new, empty one of the
  // same class (the class default), its outer the copy.
  for (uint32_t off = 0x3C; off < 0x100; off += 4) {
    const uint32_t sub = Word(base, own + off);
    if (!sub || !IsObject(base, sub) || Word(base, sub + 0x28) != def) continue;
    ctx.r3.u64 = Word(base, sub + 0x34);
    ctx.r4.u64 = own;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = Word(base, kGLog);
    ctx.r9.u64 = 0xFFFFFFFFu;
    ctx.r10.u64 = 0;
    __imp__sub_822C7950(ctx, base);
    const uint32_t fresh = ctx.r3.u32;
    ROW_DETAIL("[gears row] {:08X}: event provider +{:X} {} -> new {:08X}", widget, off, Describe(base, sub), fresh);
    if (fresh && IsObject(base, fresh)) S32(base, own + off, fresh);
  }
}

// A copy of 'archetype' in 'outer' (StaticConstructObject, as the 360's Object.Clone calls it), made ready for
// InsertChild: its own WidgetTag number (+0x114) and WidgetID (+0x100), no owner (+0x118) or owner scene (+0x11C).
uint32_t Copy(PPCContext &ctx, uint8_t *base, uint32_t archetype, uint32_t outer) {
  ctx.r3.u64 = Word(base, archetype + 0x34);
  ctx.r4.u64 = outer;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = archetype;
  ctx.r8.u64 = Word(base, kGLog);
  ctx.r9.u64 = 0xFFFFFFFFu;  // INVALID_OBJECT
  ctx.r10.u64 = 0;
  __imp__sub_822C7950(ctx, base);
  const uint32_t copy = ctx.r3.u32;
  if (!copy || !IsObject(base, copy)) return 0;
  const uint32_t detached = DetachShared(ctx, base, copy, archetype, 0x358);
  ROW_DETAIL("[gears row] copy {:08X} of {}: {} shared arrays or strings given their own buffer", copy,
              NameOf(base, Word(base, archetype + 0x2C)), detached);
  S32(base, copy + 0x114, 7);
  S32(base, copy + 0x100, Word(base, copy + 0x100) ^ 0x5A5A0001u);
  S32(base, copy + 0x118, 0);
  S32(base, copy + 0x11C, 0);
  return copy;
}

int32_t Insert(PPCContext &ctx, uint8_t *base, uint32_t parent, uint32_t child) {
  ctx.r3.u64 = parent;
  ctx.r4.u64 = child;
  ctx.r5.u64 = 0xFFFFFFFFu;  // INDEX_NONE: at the end
  ctx.r6.u64 = 1;
  CallGuest(ctx, base, Word(base, Word(base, parent) + 216));
  return int32_t(ctx.r3.u32);
}

// A copy keeps the template's references to the package's widgets (its DockTargets +0x16C..+0x178, its forced
// navigation targets +0x150..+0x15C): each becomes the open menu's widget of the same name.
void Remap(uint8_t *base, uint32_t copy, const std::unordered_map<std::string, uint32_t> &open_widgets) {
  for (uint32_t off = 0x13C; off < 0x180; off += 4) {
    const uint32_t w = Word(base, copy + off);
    if (w < 0x30000000u || w >= 0xA0000000u || !IsObject(base, w) || InTransient(base, w)) continue;
    const auto it = open_widgets.find(NameOf(base, Word(base, w + 0x2C)));
    if (it == open_widgets.end()) continue;
    ROW_DETAIL("[gears row]   {:08X} +{:03X}: {} -> {:08X}", copy, off, Describe(base, w), it->second);
    S32(base, copy + off, it->second);
  }
}

// A new UTF-16 FString {data, count, max} at 'address' saying 'text', in a buffer of its own (GMalloc's Malloc, its
// vtable +4): the copy's own string may share the template's buffer.
bool NewFString(PPCContext &ctx, uint8_t *base, uint32_t address, const char *text) {
  const uint32_t gmalloc = Word(base, 0x82FCDE14u), length = uint32_t(std::strlen(text)) + 1;
  if (!gmalloc) return false;
  ctx.r3.u64 = gmalloc;
  ctx.r4.u64 = length * 2;
  ctx.r5.u64 = 8;
  CallGuest(ctx, base, Word(base, Word(base, gmalloc) + 4));
  const uint32_t buffer = ctx.r3.u32;
  if (!buffer) return false;
  uint8_t *q = ::banjo::hot::Raw(base, buffer);
  for (uint32_t i = 0; i < length; ++i) {
    q[2 * i] = 0;
    q[2 * i + 1] = uint8_t(text[i]);
  }
  S32(base, address, buffer);
  S32(base, address + 4, length);
  S32(base, address + 8, length);
  return true;
}

void BuildRow(PPCContext &ctx, uint8_t *base, uint32_t vibration, uint32_t label, uint32_t description,
              uint32_t vibration_archetype, uint32_t label_archetype, uint32_t profile_object,
              uint32_t provider_object);

void RowTest(PPCContext &ctx, uint8_t *base) {
  static const uint32_t gnames = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gnames), nullptr, 16));
  static const uint32_t table = uint32_t(std::stoul(REXCVAR_GET(gears_probe_gobjects), nullptr, 16));
  g_names = Word(base, gnames);
  g_name_count = std::min<uint32_t>(Word(base, gnames + 4), 0x100000);
  const uint32_t objects = Word(base, table), count = Word(base, table + 4);
  if (!objects || count > 0x100000) return;
  // The names looked for, as name indices (resolved from the name table, again every 10 passes until all are there):
  // the scan compares indices, without building a string per object (74,000 objects, every second, in game too).
  static uint32_t n_vib, n_lblvib, n_prof, n_prov, n_en, n_dis, n_desc, n_class;
  g_name_vibration = n_vib;  // (0 until resolved)
  static uint32_t resolve_pass = 0;
  if ((!n_vib || !n_lblvib || !n_prof || !n_prov || !n_en || !n_dis || !n_desc || !n_class) && resolve_pass++ % 10 == 0) {
    ForEachName(base, [&](uint32_t i, const std::string &n) {
      if (n == "butVibration") n_vib = i;
      else if (n == "lblVibration") n_lblvib = i;
      else if (n == "WarProfileSettings") n_prof = i;
      else if (n == "UIDataProvider_OnlineProfileSettings") n_prov = i;
      else if (n == "UIState_Enabled") n_en = i;
      else if (n == "UIState_Disabled") n_dis = i;
      else if (n == "lblDescription") n_desc = i;
      else if (n == "Class") n_class = i;
      return true;
    });
  }
  // The open menu's (Transient) and the package's (never initialized) butVibration and lblVibration, the profile's UI
  // data provider, ButtonBar's lblDescription, the two state classes.
  // Every Transient copy: reopening the menu can leave the previous copy of the scene alive next to the new one.
  uint32_t vibration_archetype = 0, label_archetype = 0, provider_object = 0;
  std::vector<uint32_t> vibrations, labels_found, descriptions;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t object = RawWord(base, objects + i * 4);
    if (!object) continue;
    const uint32_t idx = RawWord(base, object + 0x2C);
    if (!idx) continue;
    if (idx == n_vib) {
      if (InTransient(base, object)) vibrations.push_back(object);
      else vibration_archetype = object;
    } else if (idx == n_lblvib) {
      if (InTransient(base, object)) labels_found.push_back(object);
      else label_archetype = object;
    } else if (idx == n_prov) {
      if (InTransient(base, object)) provider_object = object;
    } else if (idx == n_desc) {
      if (InTransient(base, object)) descriptions.push_back(object);
    } else if ((idx == n_en || idx == n_dis) && Word(base, Word(base, object + 0x34) + 0x2C) == n_class) {
      (idx == n_en ? g_state_enabled : g_state_disabled) = object;
    }
  }
  // The profile: the provider's (a WarProfileSettings it points to). The game replaces it when the profile is saved and
  // read again; the new one brings our value back (saved with the profile): the gyro follows it.
  uint32_t profile_object = 0;
  for (uint32_t off = 0x3C; off < 0x100 && provider_object && !profile_object; off += 4) {
    const uint32_t w = Word(base, provider_object + off);
    if (w >= 0x30000000u && w < 0xA0000000u && IsObject(base, w) &&
        Word(base, Word(base, w + 0x34) + 0x2C) == n_prof)
      profile_object = w;
  }
  if (profile_object && profile_object != g_profile) {
    g_profile = profile_object;
    const uint32_t entry = ValueEntry(base, profile_object, kGyroId);
    if (entry) {
      g_gyro_last = Word(base, entry + 12) != 0 ? 1 : 0;
      gears::probes::g_gyro_menu_mode.store(g_gyro_last, std::memory_order_relaxed);
    } else {
      g_gyro_last = GyroOnNow() ? 1 : 0;
    }
    ROW_DETAIL("[gears row] profile {:08X}: the Gyro setting {}", profile_object,
                entry ? (g_gyro_last ? "saved on" : "saved off") : "not saved yet");
  }
  // The templates as soon as the package is loaded (the front end), so that the menu's next opening is seen at once
  // (StaticConstructObject's hook): butVibration, lblVibration and their scene, ControllerSettings (the outer whose own
  // outer is the package).
  if (vibration_archetype && label_archetype && !g_scene_template) {
    g_vibration_template = vibration_archetype;
    g_label_template = label_archetype;
    uint32_t o = vibration_archetype;
    for (int n = 0; n < 16 && Word(base, o + 0x28) && Word(base, Word(base, o + 0x28) + 0x28); ++n)
      o = Word(base, o + 0x28);
    g_scene_template = o;
    ROW_DETAIL("[gears row] templates: {} / {}", Describe(base, g_scene_template), Describe(base, vibration_archetype));
  }
  if (vibrations.empty() || labels_found.empty() || !vibration_archetype || !label_archetype) return;
  // gears-nx (2026-11-23): the row, its label and the description from the same scene (OwnerScene, +0x11C). Taken
  // apart (the last of each in the table), the row could go into the new menu docked to the old one's label: the
  // collector freed the old menu and the new one kept pointing into it (the crash after reopening the menu).
  for (const uint32_t vibration : vibrations) {
    const uint32_t scene = Word(base, vibration + 0x11C);
    if (!scene || !Alive(base, scene)) continue;
    uint32_t label = 0, description = 0;
    for (const uint32_t l : labels_found)
      if (Word(base, l + 0x11C) == scene) label = l;
    for (const uint32_t d : descriptions)
      if (Alive(base, d) && (!description || Word(base, d + 0x11C) == scene)) description = d;
    if (label)
      BuildRow(ctx, base, vibration, label, description, vibration_archetype, label_archetype, profile_object,
               provider_object);
  }
}

// The row and its label in one copy of the menu (vibration, label and description all its own).
void BuildRow(PPCContext &ctx, uint8_t *base, uint32_t vibration, uint32_t label, uint32_t description,
              uint32_t vibration_archetype, uint32_t label_archetype, uint32_t profile_object,
              uint32_t provider_object) {
  const uint32_t panel = Word(base, vibration + 0x28);
  // Already there? The panel's Children (+84 data, +88 count) hold our row: butVibration's tag with number 7. (Each
  // opening makes a new copy of the scene, often at the same address: an address remembered is not enough.)
  const uint32_t children = Word(base, panel + 84), child_count = Word(base, panel + 88);
  for (uint32_t i = 0; i < child_count && i < 256; ++i) {
    const uint32_t child = Word(base, children + i * 4);
    if (child && Word(base, child + 0x110) == Word(base, vibration + 0x110) && Word(base, child + 0x114) == 7) return;
  }
  const uint32_t labels = Word(base, label + 0x28);  // buttonPanels: the rows' names, stacked
  std::unordered_map<std::string, uint32_t> open_widgets;  // this menu's widgets in its two panels, by name
  // Other scenes have namesakes (ControllerDiagram's butTriggers...): this menu's own panel and buttonPanels win.
  for (const uint32_t parent : {panel, labels}) {
    const uint32_t list = Word(base, parent + 84), n = Word(base, parent + 88);
    for (uint32_t i = 0; i < n && i < 256; ++i) {
      const uint32_t w = Word(base, list + i * 4);
      if (w && IsObject(base, w)) open_widgets[NameOf(base, Word(base, w + 0x2C))] = w;
    }
  }
  const auto triggers_found = open_widgets.find("lblTriggers");
  if (triggers_found == open_widgets.end()) return;
  const uint32_t triggers_label = triggers_found->second;
  ROW_DETAIL("[gears row] open menu: panel {:08X}, labels {:08X} ({}), lblTriggers {:08X}", panel, labels,
              Describe(base, labels), triggers_label);

  const PPCContext saved = ctx;
  const uint32_t frame = ctx.r1.u32 - 256;
  S32(base, frame, ctx.r1.u32);  // a frame of our own: the back chain
  ctx.r1.u64 = frame;

  // The setting first: without its own setting and provider entry the row would show and change the vibration.
  g_gyro_name = Word(base, vibration_archetype + 0x2C);  // the name butVibration
  if (!profile_object || !provider_object || !EnsureGyroSetting(ctx, base, profile_object) ||
      !EnsureGyroProvider(ctx, base, provider_object)) {
    ROW_DETAIL("[gears row] no setting of its own (profile {:08X}, provider {:08X}): no row", profile_object,
                provider_object);
    ctx = saved;
    return;
  }

  // The name: a copy of lblVibration whose markup text (the first FString starting with '<') says GIROSCOPIO, its
  // top docked to lblTriggers' bottom (DockTargets: targets +0x16C.., faces the bytes at +0x18C.., 3 = bottom).
  const uint32_t name = Copy(ctx, base, label_archetype, labels);
  bool named = false;
  if (name) {
    for (uint32_t off = 0x120; off < 0x400 && !named; off += 4) {
      const std::string text = FStringAt(base, name + off);
      if (!text.empty() && text[0] == '<') {
        named = NewFString(ctx, base, name + off, "GIROSCOPIO");
        ROW_DETAIL("[gears row] label text at +{:03X}: '{}' -> {}", off, text, named ? "GIROSCOPIO" : "not set");
      }
    }
    ROW_DETAIL("[gears row] label docks: {:08X} {:08X} {:08X} {:08X}, faces {:08X}", Word(base, name + 0x16C),
                Word(base, name + 0x170), Word(base, name + 0x174), Word(base, name + 0x178),
                Word(base, name + 0x18C));
    Remap(base, name, open_widgets);
    S32(base, name + 0x170, triggers_label);
    ::banjo::hot::Raw(base, name + 0x18D)[0] = 3;
    // Its own states (the glow: OnFrameRow enables and disables it as the focus comes and goes).
    S32(base, name + 0x70, 0);
    S32(base, name + 0x74, 0);
    S32(base, name + 0x78, 0);
    // Its own event provider (OwnEventProvider: the template's kept a pointer to the copy in the package).
    OwnEventProvider(ctx, base, name);
    const int32_t label_index = Insert(ctx, base, labels, name);  // outside the log: it is off
    ROW_DETAIL("[gears row] label {:08X}: InsertChild {}", name, label_index);
  }
  // The value: a copy of butVibration, its top docked to the new name's top as butVibration's is to lblVibration's.
  const uint32_t row = Copy(ctx, base, vibration_archetype, panel);
  if (row && NewFString(ctx, base, row + 0x2BC, "<OnlinePlayerData:ProfileData.butVibration>"))
    ROW_DETAIL("[gears row] row markup: <OnlinePlayerData:ProfileData.butVibration>");
  if (row) {
    Remap(base, row, open_widgets);
    if (name) S32(base, row + 0x170, name);
    // The menu's forced navigation (+0x154 up, +0x15C down) wraps Gatillos to Invertir eje Y: put the row between.
    const auto triggers = open_widgets.find("butTriggers"), invert = open_widgets.find("butInvertY");
    if (triggers != open_widgets.end() && invert != open_widgets.end()) {
      ROW_DETAIL("[gears row] forced: butTriggers down {:08X}, butInvertY up {:08X}",
                  Word(base, triggers->second + 0x15C), Word(base, invert->second + 0x154));
      S32(base, row + 0x154, triggers->second);
      S32(base, row + 0x15C, invert->second);
      S32(base, triggers->second + 0x15C, row);
      S32(base, invert->second + 0x154, row);
    }
    // Its states (InactiveStates +0x70, the focused one's highlight among them) are the template's objects: emptied,
    // so that Initialize (in InsertChild) makes its own from DefaultStates (+0x60).
    S32(base, row + 0x70, 0);
    S32(base, row + 0x74, 0);
    S32(base, row + 0x78, 0);
    OwnEventProvider(ctx, base, row);  // see the label: its value-changed event stored the row in the template's
    const int32_t row_index = Insert(ctx, base, panel, row);  // outside the log: it is off
    ROW_DETAIL("[gears row] row {:08X}: InsertChild {}", row, row_index);
    ROW_DETAIL("[gears row] row states after: {} at {:08X}, [0] {}", Word(base, row + 0x74), Word(base, row + 0x70),
                Word(base, row + 0x74) ? Describe(base, Word(base, Word(base, row + 0x70))) : std::string("none"));
    // The dark box behind the rows: panelSafeRegion's UIImage, docked left/top/bottom to buttonPanels; buttonPanels
    // does not regrow for a label inserted later, so its bottom (+0x178) docks to the new label instead.
    const uint32_t scene_object = Word(base, panel + 0x11C);
    // The panel's Children read again: InsertChild grew the array, and may have moved it.
    const uint32_t kids = Word(base, panel + 84), kid_count = Word(base, panel + 88);
    for (uint32_t i = 0; i < kid_count && i < 256 && name; ++i) {
      const uint32_t box = Word(base, kids + i * 4);
      if (!box || !IsObject(base, box) || Word(base, box + 0x178) != labels ||
          NameOf(base, Word(base, Word(base, box + 0x34) + 0x2C)) != "UIImage")
        continue;
      S32(base, box + 0x178, name);
      ROW_DETAIL("[gears row] dark box {:08X}: bottom docked to the new label, face {:02X}", box,
                  ::banjo::hot::Raw(base, box + 0x18F)[0]);
    }
    // The description: UIAction_SetDescription (the other rows' focus sequences; the copy shares the template's, so
    // nothing runs for it) sets ButtonBar's lblDescription through sub_822E37A8. OnFrameRow does it for our row.
    RowEntry entry;
    entry.row = row;
    entry.scene = scene_object;
    entry.label = name;
    entry.description = description;
    entry.sibling = vibration;
    entry.sibling_flags_hi = Word(base, vibration + 8);
    entry.sibling_flags_lo = Word(base, vibration + 12);
    g_rows.push_back(entry);
    const uint32_t made = g_menu_made_frame.load(std::memory_order_relaxed);
    ROW_DETAIL("[gears row] row {:08X} built in scene {:08X} {}{}", row, scene_object, g_build_where,
                made ? fmt::format(", {} frames after the menu's copy was made", g_engine_frame - made)
                     : std::string(", the menu's copy not seen"));
    ROW_DETAIL("[gears row] lblDescription {:08X} ({}), {} rows alive", description,
                description ? Describe(base, description) : std::string("not found"), g_rows.size());
    // The scene's navigation links again (execRebuildNavigationLinks: the vtable's +220).
    const uint32_t scene = Word(base, panel + 0x11C);
    if (scene && IsObject(base, scene)) {
      ctx.r3.u64 = scene;
      CallGuest(ctx, base, Word(base, Word(base, scene) + 220));
      ROW_DETAIL("[gears row] scene {:08X} ({}): navigation rebuilt", scene, Describe(base, scene));
    }
  }
  ctx = saved;
}

}  // namespace

// gears-nx (2026-11-23): StaticConstructObject. The menu is opened by duplicating its template (each object built
// from its class's archetype, not from the template: a test on the template never matched, U40 to U42); the copies
// keep their names, so a new Transient butVibration means the controller menu is opening. The row is then built at the
// end of this frame, and shows from the menu's first frame on (U43, the user's videos: 39 openings of 40; the scan
// every sixth frame showed the menu without it for 1 to 7 frames).
extern "C" REX_FUNC(sub_822C7950) {
  __imp__sub_822C7950(ctx, base);
  const uint32_t made = ctx.r3.u32;
  if (g_name_vibration && made && RawWord(base, made + 0x2C) == g_name_vibration && InTransient(base, made))
      [[unlikely]] {
    g_menu_opening.store(true, std::memory_order_relaxed);
    g_menu_made_frame.store(g_engine_frame, std::memory_order_relaxed);
  }
}

extern "C" REX_FUNC(sub_8222A6E0) {
  __imp__sub_8222A6E0(ctx, base);
  static const bool on = REXCVAR_GET(gears_menu_gyro_row);
  if (!on) [[likely]]
    return;
  static uint32_t frame = 0, eager = 0;
  if (frame == 0) REXLOG_WARN("[gears row] FEngineLoop::Tick hooked");
  ++frame;
  g_engine_frame = frame;
  // The menu is opening: every frame (for a second at most) until a row is built, else every sixth frame (the menus
  // the hook does not see: the first opening, before the templates are known).
  if (g_menu_opening.exchange(false, std::memory_order_relaxed)) eager = 30;
  if (eager) {
    const size_t rows = g_rows.size();
    g_build_where = "at the end of a frame";
    RowTest(ctx, base);
    g_build_where = "by the periodic scan";
    eager = g_rows.size() > rows ? 0 : eager - 1;
  } else if (frame % 6 == 0) {
    RowTest(ctx, base);
  }
  OnFrameRow(ctx, base);
}
