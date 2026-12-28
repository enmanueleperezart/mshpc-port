// SPDX-License-Identifier: GPL-3.0-only
//
// Marvel Super Heroes: what the console menu (runtime/console.h, port/console.h) needs to know of the game. Found
// by running it: the show with a coin put in, the character choice with its sounds traced, the two speeds compared.
#include "start_button.h"
#include "console.h"
#include "colours.h"
#include "alternative.h"
#include "battle.h"
#include "msh.h"

#include "machine.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace msh;

    // The object tiles of the game's letters: small ones by their ASCII code, the slanted gold ones (digits, letters, ! ?, then
    // a full stop and a dash), and the large outlined ones, four tiles a letter
    constexpr uint32_t kSmall = 0x16000, kSlanted = 0x16390, kLarge = 0x16710;
    // The sounds of the character choice (the queue's requests as it asks for them): the cursor, a character taken; and Start's
    constexpr uint8_t kSounds[] = {0x62, 0x64, 0x39};
    // The round's speed: how often a frame is skipped (0 never, 0A turbo), and whether it is, set from the
    // operator's setting as a round starts (00CA42 in Japan's set)
    constexpr uint32_t kTurbo = 0xFF4898, kTurboOn = 0xFF4899, kMode = 0xFFFB4D, kTurboOnly = 0xFFFB4A, kDifficulty = 0xFFFB40;

    void Request(uint16_t code, uint32_t with) {
        const uint16_t at = Ram16(kSoundQueueEnd) & kSoundQueueMask;
        SetRam32(kSoundQueue + at, code);
        SetRam32(kSoundQueue + at + 4, with);
        SetRam32(kSoundQueue + at + 8, 0);
        SetRam32(kSoundQueue + at + 12, 0);
        SetRam16(kSoundQueueEnd, static_cast<uint16_t>((at + 0x10) & kSoundQueueMask));
    }

    uint32_t Glyph(int font, char c) {
        if (c <= ' ' || c > '~') {
            return 0;
        }
        if (font == 0) {
            return kSmall + static_cast<uint8_t>(c);
        }
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 32);
        }
        const bool letter = c >= 'A' && c <= 'Z', digit = c >= '0' && c <= '9';
        const int n = digit ? c - '0' : letter ? c - 'A' + 10 : c == '!' ? 36 : c == '?' ? 37 : c == '.' ? 38 : c == '-' ? 39 : -1;
        if (n < 0) {
            return 0;
        }
        // (the large ones: eight to a row of two)
        return font == 2 ? kLarge + static_cast<uint32_t>(n / 8 * 32 + n % 8 * 2) : kSlanted + static_cast<uint32_t>(n);
    }
    // Their pens: the small ones' ramp is 0-5 and 7, their shadow 6; the others' goes from C, above, by B, A, 9 and 8 to 0,
    // below, with E the shadow and D between the two. In the game's own large words the light is below: orange above, then
    // yellow, then white (FIGHT, K.O., a fighter's name and WINS)
    int Pen(int font, int pen) {
        if (font == 0) {
            return pen == 6 ? 6 : std::min(pen, 5);
        }
        return pen == 14 ? 6 : pen == 13 ? 7 : pen >= 8 ? pen - 7 : 0;
    }
    // (the colours of the fighters' panel)
    constexpr uint32_t kGold[10] = {0xFFFFEE, 0xFFF0A0, 0xFFDD55, 0xFFBB22, 0xFF9911, 0xFF7700, 0x331177, 0x886688, 0x886688, 0x886688};

    // "FREE PLAY", "INSERT COIN" and the title's lines say PRESS START, and the credits are not counted: the words are
    // data in the program ROM, each ending with @, changed in the copy the game reads
    void Words(bool ours) {
        static const struct {
            const char *was, *is;
        } kWords[] = {
            {"    FREE PLAY@", "  PRESS START@"},
            {" FREE PLAY@ ", "PRESS START@"},
            {"    INSERT COIN@", "    PRESS START@"},
            {"  INSERT COIN@", "  PRESS START@"},
            {"INSERT COIN@", "PRESS START@"},
            {"     INSERT COIN     @", "     PRESS START     @"},
            {"  INSERT COIN  @", "  PRESS START  @"},
            {"PUSH START BUTTON@", "   PRESS START   @"},
            {"PRESS 1 OR 2 START BUTTON@", "       PRESS START       @"},
            {" PRESS 1P START BUTTON@", "      PRESS START     @"},
            {" PRESS 2P START BUTTON@", "      PRESS START     @"},
            {"CREDIT  X@", "         @"},
            {"CREDITS X@", "         @"},
            // (EX's first screen: the title without its two letters, as the title screen has it)
            {"MARVEL SUPER HEROES EX/", " MARVEL SUPER HEROES  /"},
        };
        static constexpr uint32_t kWhere[][2] = {{0x3C00, 0x4900}, {0x3DA000, 0x3DB000}}; // (where the program keeps them, and EX its own)
        struct Change {
            uint32_t at;
            size_t size;
            uint8_t was[2][32], is[32];
        };
        static std::vector<Change> changes;
        static bool found = false, now = false;
        if (!found) {
            found = true;
            for (const auto &word : kWords) {
                const size_t size = strlen(word.was);
                for (const auto &where : kWhere)
                for (uint32_t at = where[0]; at + size < where[1]; at++) {
                    if (memcmp(Program(at), word.was, size) == 0 &&
                        std::none_of(changes.begin(), changes.end(), [&](const Change &c) { return at >= c.at && at < c.at + c.size; })) {
                        Change c = {at, size, {}, {}};
                        memcpy(c.was[0], Program(at), size);
                        memcpy(c.was[1], ProgramOpcodes(at), size);
                        memcpy(c.is, word.is, size);
                        changes.push_back(c);
                    }
                }
            }
        }
        if (ours != now) {
            now = ours;
            for (const Change &c : changes) {
                memcpy(Program(c.at), ours ? c.is : c.was[0], c.size);
            }
        }
    }

    // The panel's large words are objects, a word each: its PRESS START in place of FREE PLAY and INSERT COIN, its middle
    // where theirs was
    void PanelWords(uint16_t *list, int &last) {
        PressStartButton(list, last, kSmall);
        constexpr uint16_t kPressStart = 0x6AB3, kFreePlay = 0x6ABA, kInsertCoin = 0x6AC0; // (of the second 65,536 tiles)
        constexpr int kWide = 7;
        // (a survival's other side is the computer's, which the game takes to be a player who has gone: nobody is asked to
        // go on, nor to come in. The words are the tiles 16AB3-16AFC)
        const bool alone = SurvivalOn();
        for (int n = 0; n <= last; n += 4) {
            const uint16_t tile = list[n + 2];
            if ((list[n + 1] & 0x6000) == 0x2000 && ((tile >= 0xFF40 && tile <= 0xFF5F) || (tile >= 0xFFA2 && tile <= 0xFFA4)) && Ex()) {
                // (the title's "EX", tiles of the patch's own: the title is drawn as the game has it)
                list[n + 1] = static_cast<uint16_t>((list[n + 1] & 0xFC00) | 0x100);
                continue;
            }
            if (alone && (list[n + 1] & 0x6000) == 0x2000 && tile >= 0x6AB3 && tile <= 0x6AFC) {
                list[n + 1] = static_cast<uint16_t>((list[n + 1] & 0xFC00) | 0x100); // (under the picture)
                continue;
            }
            if ((list[n + 1] & 0x6000) == 0x2000 && (list[n + 2] == kFreePlay || list[n + 2] == kInsertCoin) && !(list[n + 3] & 0xF000)) {
                const int wide = ((list[n + 3] >> 8) & 0x0F) + 1;
                list[n] = static_cast<uint16_t>((list[n] & 0xE000) | ((list[n] + (wide - kWide) * 8) & 0x1FFF));
                list[n + 2] = kPressStart;
                list[n + 3] = static_cast<uint16_t>((list[n + 3] & 0x00FF) | ((kWide - 1) << 8));
            }
        }
    }

    // The colour editor on the city street: of the shadows on the glass, only the shown fighter's, turned and moved as the
    // editor shows him (model.cpp); not the other's, who is not shown. A shadow is told by the fighter's own object of the
    // same tile turned the same way, of this frame or one just before (the two fighters face each other)
    int g_glassAt = -1; // where he stands across, in the objects' own columns (-1: not there)
    void GlassShadows(uint16_t *list, int last) {
        static std::vector<uint32_t> his[3];
        static int now = 0;
        const auto what = [&](int n) {
            return static_cast<uint32_t>(list[n + 2]) << 16 | (static_cast<uint32_t>(list[n + 1] & 0x6000) >> 8) | ((list[n + 3] & 0x60) >> 5);
        };
        now = (now + 1) % 3;
        his[now].clear();
        for (int n = 0; n <= last; n += 4) {
            const unsigned set = list[n + 3] & 0x1F;
            if (set >= kPlayer1Set && set < kPlayer1Set + kPalettesInSet) {
                his[now].push_back(what(n));
            }
        }
        const int shift = colours::EditorShift();
        for (int n = 0; n <= last; n += 4) {
            if ((list[n + 3] & 0x1F) != kGlassSet) {
                continue;
            }
            const uint32_t piece = what(n);
            if (std::none_of(std::begin(his), std::end(his), [&](const auto &h) { return std::find(h.begin(), h.end(), piece) != h.end(); })) {
                list[n + 1] = static_cast<uint16_t>((list[n + 1] & 0xFC00) | 0x180); // (under the picture)
                continue;
            }
            int x = list[n] & 0x3FF;
            x = x >= 0x300 ? x - 0x400 : x;
            const int wide = (((list[n + 3] >> 8) & 0x0F) + 1) * 16;
            x = shift < 0 ? 2 * g_glassAt - (x + wide) - shift : x - shift;
            if (shift < 0) {
                list[n + 3] ^= 0x20;
            }
            list[n] = static_cast<uint16_t>((list[n] & 0xFC00) | (x & 0x3FF));
        }
    }

    ConsoleGame g_console;
} // namespace

void ConsoleBeforeFrame(Machine &machine) {
    const bool on = FeatureOn("console_menu") && !OnlinePlay();
    Words(on);
    g_glassAt = colours::EditorShift() && Ram8(kStage) == 0 ? static_cast<int16_t>(Ram16(Player(0) + kX) - Ram16(CameraRecord() + kCameraX)) : -1;
    machine.video.objectsTaken = on ? +[](uint16_t *list, int &last) {
        PanelWords(list, last);
        if (g_glassAt >= 0) {
            GlassShadows(list, last);
        }
    } : nullptr;
    // (that title waits twenty seconds and goes: here for as long as it takes, the menu being over it. A word counted down
    // while the byte before it says so)
    constexpr uint32_t kTitleWaits = 0xFF2718, kTitleFrames = 0xFF271A;
    if (on && g_console.coinsNeeded && g_console.coinTitle() && Ram8(kTitleWaits) == 0xFF && Ram16(kTitleFrames) < 600) {
        SetRam16(kTitleFrames, 600);
    }
    // (the title that waits for Start: the count of credits is not drawn, nor its other words under the menu)
    static constexpr auto kCount = [](uint32_t tile, uint16_t) { return tile >= kSmall + '0' && tile <= kSmall + '9'; };
    static constexpr auto kAllWords = [](uint32_t tile, uint16_t) { return tile > kSmall && tile < kSmall + 0x80; };
    static bool mine = false;
    const bool hide = on && g_console.coinsNeeded && g_console.coinTitle();
    if (hide) {
        machine.video.hideObject = g_console.menuShown ? +kAllWords : +kCount;
    } else if (mine) {
        machine.video.hideObject = nullptr;
    }
    mine = hide;
}

void RegisterConsole() {
    ConsoleGame &c = g_console;
    c.booted = [] { return Ram16(kSoundQueueEnd) != 0 || Ram8(kShowStep) != 0; };
    c.playing = [] { return Ram8(kPlaying) != 0; };
    c.playersIn = [] { return static_cast<int>(Ram8(kPlayersIn) & 3); };
    c.coinTitle = [] { return Ram8(kPlaying) == 0 && Ram8(kCredits) != 0; };
    c.fighting = [] { return Ram8(kPlaying) != 0 && Ram16(kGameStep) == kGameMatch && Ram8(kFight) == kFighting; };
    c.versusOver = [] { return Ram8(kPlaying) != 0 && Ram16(kGameStep) != kGameMatch && (Ram8(kPlayersIn) & 3) != 3; };
    c.credits = [](int count) { SetRam8(kCredits, static_cast<uint8_t>(count)); };
    // (the stages' order is taken from the random numbers when a game begins; 001356 in Japan's: those)
    c.shuffle = [](uint32_t with) { SetRam16(0xFF4C06, static_cast<uint16_t>((with * 40503u >> 4) | 1)); };
    c.glyph = Glyph;
    c.pen = Pen;
    c.gold = kGold;
    c.sound = [](Machine &, ConsoleGame::Sound sound) { Request(kSounds[sound], 0x1000); };
    c.tune = [](Machine &, int code) {
        Request(0xFF05, 0);
        if (code) {
            Request(static_cast<uint16_t>(code), 0);
        }
    };
    // (a round has its stage's tune, 09 on, each a character's own; Anita has none)
    c.characterTune = [](int character) { return character >= 0 && character < kCharacters ? 0x09 + character : 0; };
    // (000962 in Japan's: the queue's oldest request written to the sound CPU's memory, if it has taken the last)
    c.forgetSounds = [] { SetRam16(0xFF4C28, Ram16(kSoundQueueEnd)); };
    c.soundsAsked = [] { return Ram16(kSoundQueueEnd); };
    c.forgetSoundsFrom = [](uint16_t end) {
        const int next = Ram16(0xFF4C28), now = Ram16(kSoundQueueEnd);
        // (one of them may have been handed over already: then up to there)
        const bool past = ((next - end) & kSoundQueueMask) <= ((now - end) & kSoundQueueMask);
        SetRam16(kSoundQueueEnd, past ? static_cast<uint16_t>(next) : end);
    };
    c.soundWhileStopped = [](Machine &machine) {
        constexpr uint32_t kNext = 0xFF4C28;
        static constexpr uint8_t kPlaces[12] = {0x07, 0x09, 0x01, 0x03, 0x05, 0x0D, 0x0F, 0x11, 0x17, 0x19, 0x13, 0x15};
        const uint16_t at = Ram16(kNext);
        if (at == Ram16(kSoundQueueEnd) || machine.Read8(0x61801F) != 0xFF) {
            return;
        }
        for (uint32_t n = 0; n < 12; n++) {
            machine.Write8(0x618000 + kPlaces[n], Ram8(kSoundQueue + at + n));
        }
        SetRam16(kNext, static_cast<uint16_t>((at + 0x10) & kSoundQueueMask));
        machine.Write8(0x61801F, 0);
    };
    c.difficulty = [](int level) { SetRam8(kDifficulty, static_cast<uint8_t>(level)); };
    c.speeds = 2; // (normal and turbo)
    c.speedFeature = "board_mode";
    c.difficultyAsSet = 4;
    c.speedSetting = [](int choice) {
        SetRam8(kMode, choice == 0);
        SetRam8(kTurboOnly, choice == 2);
    };
    c.speed = [] { return Ram8(kTurboOn) ? 1 : 0; };
    c.setSpeed = [](int speed) {
        SetRam8(kTurbo, speed ? 0x0A : 0);
        SetRam8(kTurboOn, speed != 0);
    };
    c.health = [](int player) { return Ram8(Player(player) + kCharacter + 1) * 0x1000 + static_cast<int16_t>(Ram16(Player(player) + kHealth)); };
    c.survival = true;
    TheGame().console = &g_console;
    TheGame().features.push_back({"console_menu", "Game", "Console menu",
                                  "The game as on a home console: Start puts a coin in and shows the title, Start again opens a menu "
                                  "(Arcade, Versus, Survival, Training, Colour edit, Option), and Start in a fight pauses it.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
