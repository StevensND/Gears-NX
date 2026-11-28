// gears-nx (2026-11-28, the user: "add the disclaimer" as LM-NX's, its title in red, the text adapted to Gears): the
// notice shown once at every start, before the game draws: who made the port, that it must not be sold, that update
// tools and download sites have nothing to do with it. LM-NX's platforms/switch/aviso.cpp, on this port's ImGui drawer:
// ShowDisclaimer holds the movie player's thread as it opens the first movie (BeforeOpen below), so the intro and the
// startup movies begin only after it. It stays until A (or B, or +) is
// pressed; presses in its first 2.5 s do not count, so it is read. "Press (A) to continue" then fades in and breathes
// (0 -> 1 -> 0 every 1.6 s), the A in a drawn circle like the button. Every line centred.
#include "disclaimer_screen.h"

#if defined(__SWITCH__)
#include <switch.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string_view>

#include <imgui.h>

#include <rex/cvar.h>
#include <rex/kernel/xboxkrnl/io_hooks.h>
#include <rex/logging.h>
#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>

#include "disclaimer_font.h"  // kDisclaimerFontDelfino (made by app/CMakeLists.txt from app/fonts/Delfino.ttf)

REXCVAR_DEFINE_BOOL(gears_disclaimer, true, "Gears/Startup",
                    "The disclaimer at every start, before the game draws, until A, B or + is pressed")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {

constexpr float kMinimumS = 2.5f;  // before this, a press does not close it

std::atomic<bool> g_up{false};
std::atomic<bool> g_closed{false};
std::atomic<uint64_t> g_start{0};
// Delfino at the body's and the title's sizes: [0] for a 720-line display, [1] for a 1080-line one.
constexpr float kBodyPx[2] = {28.0f, 42.0f}, kTitlePx[2] = {46.0f, 69.0f};
ImFont* g_body[2] = {};
ImFont* g_title[2] = {};

// The font, or the drawer's own at that size when Delfino is not in the atlas.
void PushNoticeFont(ImFont* font, float px) { ImGui::PushFont(font, font ? font->LegacySize : px); }

float Elapsed() { return float(armTicksToNs(armGetSystemTick() - g_start.load()) / 1e9); }

// The text wrapped at `width` and each line centred in the window.
void Centred(const char* text, float width) {
  ImFont* f = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  const char* end = text + std::strlen(text);
  const float x0 = ImGui::GetCursorPosX();
  const float room = ImGui::GetContentRegionAvail().x;
  for (const char* p = text; p < end;) {
    const char* cut = f->CalcWordWrapPosition(size, p, end, width);
    if (cut == p) cut = p + 1;  // a word wider than the line: at least one character
    const char* line_end = cut;
    while (line_end > p && line_end[-1] == ' ') --line_end;
    const float w = ImGui::CalcTextSize(p, line_end).x;
    ImGui::SetCursorPosX(x0 + std::max(0.0f, (room - w) * 0.5f));
    ImGui::TextUnformatted(p, line_end);
    p = cut;
    while (p < end && *p == ' ') ++p;
  }
}

class DisclaimerDialog final : public rex::ui::ImGuiDialog {
 public:
  explicit DisclaimerDialog(rex::ui::ImGuiDrawer* drawer) : ImGuiDialog(drawer) {}

  bool WantsFrame() const override { return g_up.load(std::memory_order_relaxed); }

 protected:
  void OnDraw(ImGuiIO& io) override {
    if (!g_up.load(std::memory_order_relaxed)) return;
    const float t = Elapsed();
    const float scale = io.DisplaySize.y / 720.0f;  // laid out for a 720-line screen
    const float width = io.DisplaySize.x * 0.62f;
    const int big = io.DisplaySize.y > 900.0f ? 1 : 0;
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 0, 0, 255));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(width + 40.0f * scale, 0), ImGuiCond_Always);
    ImGui::Begin("##disclaimer", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground);
    PushNoticeFont(g_title[big], kTitlePx[0] * scale);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(214, 32, 32, 255));  // the intro's red
    Centred("Disclaimer", width);
    ImGui::PopStyleColor();
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 10.0f * scale));
    PushNoticeFont(g_body[big], kBodyPx[0] * scale);
    Centred("This is a community-made port made by StevensND and is free.", width);
    ImGui::Dummy(ImVec2(0, 8.0f * scale));
    Centred("Selling it isn't allowed. If you paid for it or for having it installed, you were scammed.", width);
    ImGui::Dummy(ImVec2(0, 8.0f * scale));
    // (the user: "endorsed by this project" kept together on its own line)
    Centred("Tools like AIO Switch Updater or CNX Updater and similar and sites like NXMaster aren't affiliated with or",
            width);
    Centred("endorsed by this project.", width);
    ImGui::Dummy(ImVec2(0, 8.0f * scale));
    Centred("Gears of War is a trademark of Microsoft. This project is not affiliated with Microsoft or Epic Games.",
            width);
    ImGui::Dummy(ImVec2(0, 24.0f * scale));
    {
      const float u = t - kMinimumS;
      const float alpha = u >= 0.0f ? 0.5f - 0.5f * std::cos(6.2831853f * u / 1.6f) : 0.0f;
      const ImU32 col = IM_COL32(200, 206, 212, int(255.0f * alpha));
      const char* left = "Press ";
      const char* right = " to continue";
      const float size = ImGui::GetFontSize();
      const float r = size * 0.6f;
      const float w_left = ImGui::CalcTextSize(left).x, w_right = ImGui::CalcTextSize(right).x;
      const float total = w_left + 2.0f * r + w_right;
      const float x = ImGui::GetWindowPos().x + (ImGui::GetWindowSize().x - total) * 0.5f;
      const float y = ImGui::GetCursorScreenPos().y;
      ImDrawList* dl = ImGui::GetWindowDrawList();
      dl->AddText(ImVec2(x, y), col, left);
      const ImVec2 centre(x + w_left + r, y + size * 0.52f);
      dl->AddCircle(centre, r, col, 0, std::max(2.0f, size * 0.09f));
      const ImVec2 wa = ImGui::CalcTextSize("A");
      dl->AddText(ImVec2(centre.x - wa.x * 0.5f, centre.y - wa.y * 0.5f), col, "A");
      dl->AddText(ImVec2(x + w_left + 2.0f * r, y), col, right);
      ImGui::Dummy(ImVec2(total, size));
    }
    ImGui::PopFont();
    const bool pressed = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceDown, false) ||
                         ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) ||
                         ImGui::IsKeyPressed(ImGuiKey_GamepadStart, false) ||
                         ImGui::IsKeyPressed(ImGuiKey_Enter, false);
    ImGui::End();
    if (pressed && t >= kMinimumS) g_closed.store(true);
  }
};

}  // namespace

void AddDisclaimerFonts(ImFontAtlas* atlas) {
  if (!atlas || !REXCVAR_GET(gears_disclaimer)) return;
#if defined(GEARS_DISCLAIMER_FONT)
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false;  // the data lives in the NRO
  config.OversampleH = 2;
  config.OversampleV = 1;
  void* data = const_cast<unsigned char*>(kDisclaimerFontDelfino);
  const int size = int(sizeof(kDisclaimerFontDelfino));
  for (int i = 0; i < 2; ++i) {
    g_body[i] = atlas->AddFontFromMemoryTTF(data, size, kBodyPx[i], &config);
    g_title[i] = atlas->AddFontFromMemoryTTF(data, size, kTitlePx[i], &config);
  }
#endif  // without app/fonts/Delfino.ttf the notice draws with the drawer's own font (PushNoticeFont)
}

// NtCreateFile's look at each path (rex/kernel/xboxkrnl/io_hooks.h): the first movie's opening waits for the notice.
// Gears of War's Direct3D device comes from its own code (CreateDevice inlined by LTCG), so the CreateDevice hook the
// shader preparation uses never runs here; the movie's opening does, on the movie player's thread, before Bink's clock
// starts: the intro is shown whole afterwards, and the game's other threads go on loading behind the notice.
void BeforeOpen(std::string_view path) {
  constexpr std::string_view kFirstMovie = "\\movies\\epiclogo.bik";
  if (path.size() < kFirstMovie.size()) return;
  const std::string_view tail = path.substr(path.size() - kFirstMovie.size());
  for (size_t i = 0; i < tail.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(tail[i])) != kFirstMovie[i]) return;
  ShowDisclaimer();
}

void RegisterDisclaimerScreen(rex::ui::ImGuiDrawer* drawer) {
  drawer->AddDialog(new DisclaimerDialog(drawer));
  if (REXCVAR_GET(gears_disclaimer)) rex::kernel::xboxkrnl::SetBeforeOpenHook(BeforeOpen);
}

void ShowDisclaimer() {
  static std::atomic<bool> ran{false};
  if (ran.exchange(true) || !REXCVAR_GET(gears_disclaimer)) return;  // once: a game may make a second device
  g_start.store(armGetSystemTick());
  g_up.store(true);
  REXLOG_INFO("[disclaimer] up");
  while (!g_closed.load()) svcSleepThread(16'000'000);
  g_up.store(false);
  REXLOG_INFO("[disclaimer] closed after {:.1f} s", Elapsed());
}
#else
void AddDisclaimerFonts(ImFontAtlas*) {}
void RegisterDisclaimerScreen(rex::ui::ImGuiDrawer*) {}
void ShowDisclaimer() {}
#endif
