// SPDX-License-Identifier: GPL-3.0-only
//
// Marvel Super Heroes: the fighters' shadows and what the game draws as a mesh, half there (video/see_through.h). Only
// the picture: the game runs the same. The shadows are objects of colour set 08 (msh.h, kShadowSet), told by their tiles
// too, 3FA82-3FAA4 (the ovals of Marvel vs. Capcom, found again here).
#include "msh.h"

#include "machine.h"

namespace cps2recomp {

void SeeThroughBeforeFrame(Machine &machine) {
    // The fighters' shadows on the glass of Spider-Man's stage (stage 0), whole black figures: colour set 15 there, while
    // all its colours are the shadows' own
    static bool onGlass;
    constexpr int kGlassSet = 0x15;
    onGlass = Ram8(msh::kStage) == 0 && Ram16(msh::kGameStep) == 8;
    for (int n = 0; onGlass && n < 15; n++) {
        onGlass = (Ram16(msh::kPaletteBuffer + kGlassSet * 0x20u + n * 2u) & 0x0FFF) == 0x222;
    }
    static constexpr auto kShadow = [](uint32_t tile, uint16_t attributes) {
        const int set = attributes & 0x1F;
        return (set == msh::kShadowSet && tile >= 0x3FA82 && tile <= 0x3FAA4) || (set == kGlassSet && onGlass);
    };
    machine.video.seeThrough = FeatureOn("soft_shadows") ? +kShadow : nullptr;
    // The character choice: its beams of light, the buildings behind and the monitors' frames have the colours between theirs drawn as every other
    // pixel of two
    static constexpr auto kDithers = [](int which, uint32_t tile, uint16_t attributes) {
        return which == 2 || (which == 3 && (((attributes & 0x1F) == 0x0A && tile < 0x1F690) || (tile >= 0x1F4F4 && tile <= 0x1F57F)));
    };
    machine.video.mixDithers = Ram16(msh::kGameStep) == msh::kGameChoosing && Ram8(msh::kPlaying) != 0 ? +kDithers : nullptr;
    machine.video.SetSmoothMeshes(FeatureOn("smooth_meshes"));
}

void RegisterSeeThrough() {
    // (the character choice: the monitors' shaded borders, and the players' cursors)
    Video::closedMeshes = {{0x1F4F4, 0x1F57F}, {0x1F5BE, 0x1F662}, {0x1E1AA, 0x1E1AA}};
    TheGame().features.push_back({"soft_shadows", "Display", "See-through shadows",
                                  "The fighters' shadows are half see-through: the floor is seen under them. The board can only draw them solid.",
                                  kFeatureEnhanced});
    TheGame().features.push_back({"smooth_meshes", "Display", "Real transparency",
                                  "What the game draws as a mesh of dots, to look see-through, is drawn whole and really half see-through.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
