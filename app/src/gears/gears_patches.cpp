// gears-nx (2026-11-19): Gears of War's data patches, written into guest memory once the title update 5 image is loaded
// and before the game runs (RenutApp::OnPostSetup), as Xenia Canary applies its patch files.
//
// gears_black_shading_fix: boma's "Black Shading Fix" from xenia-canary/game-patches ("4D5307D5 - Gears of War
// (TU5).patch.toml", hash 34849A59634915F6, MIT; found by the user). Two engine globals: GUseTilingCode (0x82F9779B)
// FALSE and GTilingMode (0x82F97733) 4, which "effectively turns off MSAA, solving the dynamic lighting artifacts
// caused by MSAA resolve imperfections". Under Renut the faces and armour lit by Jack's light showed blocky shadow
// steps (the emulated route: jagged black triangles; the console: smooth): the 2x MSAA scene's resolved depth, which
// the modulated shadow's projection reads, against the light passes' single-sampled pixels.
#include <cstdint>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>

REXCVAR_DEFINE_BOOL(gears_black_shading_fix, true, "Gears/Graphics",
                    "boma's Black Shading Fix (Xenia Canary's TU5 patch): the engine's MSAA tiling off "
                    "(GUseTilingCode = FALSE, GTilingMode = 4), which removes the blocky shadows on the characters "
                    "lit by dynamic lights. Off: the game's MSAA as shipped")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace gears::patches {

namespace {

struct BytePatch {
  uint32_t address;
  uint8_t expected;  // what title update 5's image holds there
  uint8_t value;
  const char *name;
};

constexpr BytePatch kBlackShadingFix[] = {
    {0x82F9779Bu, 0x01, 0x00, "GUseTilingCode = FALSE"},
    {0x82F97733u, 0x01, 0x04, "GTilingMode = 4"},
};

}  // namespace

void Apply() {
  if (!REXCVAR_GET(gears_black_shading_fix))
    return;
  auto *kernel = rex::system::kernel_state();
  auto *memory = kernel ? kernel->memory() : nullptr;
  if (!memory) {
    REXLOG_WARN("[gears] Black Shading Fix not applied: no guest memory yet");
    return;
  }
  // Every byte checked first: another image (not title update 5) is left alone.
  for (const BytePatch &p : kBlackShadingFix) {
    const uint8_t *byte = memory->TranslateVirtual(p.address);
    if (!byte || *byte != p.expected) {
      REXLOG_WARN("[gears] Black Shading Fix not applied: {:08X} holds {:02X}, not {:02X} (not title update 5?)",
                  p.address, byte ? *byte : 0u, p.expected);
      return;
    }
  }
  for (const BytePatch &p : kBlackShadingFix)
    *memory->TranslateVirtual(p.address) = p.value;
  REXLOG_INFO("[gears] Black Shading Fix applied (boma, Xenia Canary's TU5 patch): {}, {}", kBlackShadingFix[0].name,
              kBlackShadingFix[1].name);
}

}  // namespace gears::patches
