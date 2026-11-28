// gears-nx (2026-11-28, the user: the disclaimer as LM-NX's): the notice shown once at every start (disclaimer_screen.cpp).
#pragma once

struct ImFontAtlas;
namespace rex::ui {
class ImGuiDrawer;
}

// From RenutApp::OnConfigureFonts: Delfino (LM-NX's notice font) at the notice's sizes for 720 and 1080 lines: the body
// 28 px and the title 46 px on a 720-line screen (the Switch's atlas is fixed: other sizes would be scaled, blurred).
void AddDisclaimerFonts(ImFontAtlas* atlas);
// From RenutApp::OnCreateDialogs: the full-screen notice, drawn only while it is up, and the file hook that shows it
// when the game opens its first movie (WarGame\Movies\EpicLogo.bik).
void RegisterDisclaimerScreen(rex::ui::ImGuiDrawer* drawer);
// On the thread that opens the first movie: the notice up until A, B or + is pressed (not in its first 2.5 s). Once per
// run; nothing when gears_disclaimer is false or off the Switch.
void ShowDisclaimer();
