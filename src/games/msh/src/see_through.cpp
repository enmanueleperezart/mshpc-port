// SPDX-License-Identifier: GPL-3.0-only
//
// Marvel Super Heroes: the fighters' shadows and what the game draws as a mesh, half there (video/see_through.h). Only
// the picture: the game runs the same. The shadows are objects of colour set 08 (msh.h, kShadowSet), told by their tiles
// too, 3FA82-3FAA4 (the ovals of Marvel vs. Capcom, found again here).
#include "msh.h"

#include "hook_calls.h"
#include "machine.h"
#include "../../../video/see_through.h"

#include <cstring>

namespace cps2recomp {

namespace {
    // The mountain turning over the machine of the Infinity Gem chamber (stage 10), a picture of light: the game draws it in
    // every other frame to look see-through. Here it is drawn in all of them, half there. Its step (068580) goes on to
    // the drawing (003706) or to its end (0685D6) by the frame's number; the other lights that blink are left as they are
    constexpr uint8_t kGemChamber = 10;
    constexpr unsigned kMountainSet = 0x1F;
    constexpr uint32_t kDraw = 0x003706;
    bool SteadyMountain() {
        return FeatureOn("smooth_meshes") && !OnlinePlay() && Ram8(msh::kStage) == kGemChamber;
    }
    // The two beams of light of the character choice: objects too, drawn in every other frame (05DCF6). Here in all of them,
    // half there
    constexpr uint32_t kDrawBeam = 0x00375C;
    bool Choosing() {
        return Ram16(msh::kGameStep) == msh::kGameChoosing && Ram8(msh::kPlaying) != 0;
    }
    bool SteadyBeams() {
        return FeatureOn("smooth_meshes") && !OnlinePlay() && Choosing();
    }
    // They are white, one towards blue and the other towards yellow: set 0A of the screen's colours (16B2CE). EX has a table of
    // its own, with that set taken for Anita's square, and the beams were in the colours of her hair. The game's own are
    // still in its ROM: they are put where the board would have the stars' colours, set 80, and the beams drawn in them
    constexpr unsigned kBeamSet = 0x0A, kOwnSet = 0x80;
    constexpr uint32_t kBeamColours = 0x16B2CE, kFirstBeam = 0x1EC00, kLastBeam = 0x1F6AF;
    bool Beam(uint32_t tile, uint16_t attributes) {
        return (attributes & 0x1F) == kBeamSet && tile >= kFirstBeam && tile <= kLastBeam;
    }
    // Player 1's cursor goes round four sets of blues, a set a step (1610CE to 16112E). EX has colours of its own, golds and
    // browns, in the place of the first, and the cursor blinked in them. The same blues are elsewhere in the program, not
    // changed (16B22E): they are in their place while the characters are chosen, and EX's own the rest of the time
    constexpr uint32_t kCursorBlues = 0x1610CE, kSameBlues = 0x16B22E;
    constexpr size_t kBluesSize = 0x1E;
    void CursorBlues() {
        static uint8_t was[kBluesSize];
        static bool ours = false;
        const bool wanted = Choosing() && !OnlinePlay() && InProgram(kSameBlues + 0x1F);
        if (wanted == ours) {
            return;
        }
        uint8_t *at = Program(kCursorBlues);
        if (wanted) {
            // (a set without EX's change has them already)
            if (memcmp(at, Program(kSameBlues), kBluesSize) == 0) {
                return;
            }
            memcpy(was, at, kBluesSize);
        }
        memcpy(at, wanted ? Program(kSameBlues) : was, kBluesSize);
        ours = wanted;
    }
    void BeamColours(Machine &machine) {
        machine.video.objectColours = nullptr;
        if (!Choosing() || OnlinePlay() || !InProgram(kBeamColours + 0x1F)) {
            return;
        }
        bool changed = false;
        for (uint32_t n = 0; n < 0x20; n += 2) {
            const uint8_t *from = Program(kBeamColours + n);
            const uint16_t colour = static_cast<uint16_t>(0xF000 | (from[0] & 0x0F) << 8 | from[1]);
            const uint32_t at = msh::kPaletteBuffer + kOwnSet * 0x20u + n;
            if (Ram16(at) != colour) {
                SetRam16(at, colour);
                changed = true;
            }
        }
        if (changed) {
            SetRam8(msh::kPaletteTakes, 1);
        }
        machine.video.objectColours = [](uint32_t tile, uint16_t attributes) {
            return Beam(tile, attributes) ? kOwnSet : attributes & 0x1Fu;
        };
    }
} // namespace

void SeeThroughBeforeFrame(Machine &machine) {
    // The fighters' shadows on the glass of Spider-Man's stage (stage 0), whole black figures: colour set 15 there, while
    // all its colours are the shadows' own
    static bool onGlass;
    using msh::kGlassSet;
    onGlass = Ram8(msh::kStage) == 0 && Ram16(msh::kGameStep) == 8;
    for (int n = 0; onGlass && n < 15; n++) {
        onGlass = (Ram16(msh::kPaletteBuffer + kGlassSet * 0x20u + n * 2u) & 0x0FFF) == 0x222;
    }
    static bool shadows, mountain, beams;
    shadows = FeatureOn("soft_shadows");
    mountain = SteadyMountain();
    beams = SteadyBeams();
    BeamColours(machine);
    CursorBlues();
    static constexpr auto kHalves = [](uint32_t tile, uint16_t attributes) {
        const unsigned set = attributes & 0x1F;
        return (shadows && ((set == msh::kShadowSet && tile >= 0x3FA82 && tile <= 0x3FAA4) || (set == kGlassSet && onGlass))) ||
               (mountain && set == kMountainSet && tile >= 0x1E080 && tile <= 0x1E1FF) || (beams && Beam(tile, attributes));
    };
    machine.video.seeThrough = shadows || mountain || beams ? +kHalves : nullptr;
    // The character choice: its beams of light, the buildings behind and the monitors' frames have the colours between theirs drawn as every other
    // pixel of two
    static constexpr auto kDithers = [](int which, uint32_t tile, uint16_t attributes) {
        return which == 2 || (which == 3 && (Beam(tile, attributes) || (tile >= 0x1F4F4 && tile <= 0x1F57F)));
    };
    machine.video.mixDithers = Choosing() ? +kDithers : nullptr;
    machine.video.SetSmoothMeshes(FeatureOn("smooth_meshes"));
}

void RegisterSeeThrough() {
    // (Magneto: his rays and dots are drawn as they came, though parts of them look like a mesh)
    native_video::MeshTiles::LeftAlone() = {{0x08A88, 0x0C78F}};
    AddHook(HookAt(msh::At(0x0685D6)), "GemMountain", [](M68K &c) {
        if (!SteadyMountain()) {
            return false;
        }
        c.pc = msh::At(kDraw);
        return true;
    });
    AddHook(HookAt(msh::At(0x05DD0A)), "Beams", [](M68K &c) {
        if (!SteadyBeams()) {
            return false;
        }
        c.pc = msh::At(kDrawBeam);
        return true;
    });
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
