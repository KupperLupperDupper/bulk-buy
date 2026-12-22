// What a controller means to the mod: the buttons that change the amount and stop (LT, RT and B unless the ini names others), and
// the d-pad, stick and shoulders, which select items.
#pragma once
#include <cstdint>
#include <cstring>

namespace bb {

struct PadButton {
    const char *name, *playStation;     // what the ini may call it, and the line shows when the icons cannot be loaded
    uint16_t mask;                      // as XInput gives it, 0 for the triggers
    int icon;                           // its number in the game's icon textures (seen in the game 2026-12-22)
    bool plate;                         // LT, RT, LB and RB are plates, the rest is round
};
constexpr PadButton kPadButtons[] = {
    {"LT", "L2", 0, 35, true}, {"RT", "R2", 0, 37, true}, {"LB", "L1", 0x0100, 34, true}, {"RB", "R1", 0x0200, 36, true},
    {"LS", "L3", 0x0040, 16, false}, {"RS", "R3", 0x0080, 25, false},
    {"A", "CROSS", 0x1000, 30, false}, {"B", "CIRCLE", 0x2000, 31, false}, {"X", "SQUARE", 0x4000, 32, false}, {"Y", "TRIANGLE", 0x8000, 33, false},
};
constexpr int kLT = 0, kRT = 1, kB = 7;

// The button with a name from the ini, or the fallback when there is none.
inline int PadButtonFromName(const char* name, int fallback) {
    for (int i = 0; i < static_cast<int>(sizeof(kPadButtons) / sizeof(kPadButtons[0])); ++i)
        if (!_stricmp(name, kPadButtons[i].name) || !_stricmp(name, kPadButtons[i].playStation)) return i;
    return fallback;
}

struct PadChoice {
    int less = kLT, more = kRT, stop = kB;
    bool Uses(int button) const { return less == button || more == button; }
};
// One button cannot do both, so then the usual two are used.
inline PadChoice ChoosePad(const char* less, const char* more, const char* stop) {
    PadChoice c{PadButtonFromName(less, kLT), PadButtonFromName(more, kRT), PadButtonFromName(stop, kB)};
    if (c.less == c.more) { c.less = kLT; c.more = kRT; }
    return c;
}

struct PadState {
    uint16_t buttons = 0;       // as XInput gives them
    uint8_t leftTrigger = 0, rightTrigger = 0;
    int16_t stickY = 0;
};
struct PadInput {
    int steps = 0;
    int holding = 0;            // the amount button held down now: -1 for fewer, 1 for more
    bool stop = false, moved = false;
};

class PadReader {
public:
    // Call with no state when no controller is in use.
    void Reset() { known_ = false; }

    // now is real time in ms, not the game's: the game's timer runs ten times slower in some menus.
    PadInput Update(const PadState& s, int now, const PadChoice& c = {}) {
        constexpr uint16_t kSelect = 0x0001 | 0x0002 | 0x0100 | 0x0200;     // d-pad up and down, LB and RB
        const int side = Down(s, c.more) ? 1 : Down(s, c.less) ? -1 : 0;
        const bool stop = Down(s, c.stop);
        const bool tilted = s.stickY > 16000 || s.stickY < -16000;
        PadInput in;
        in.holding = side;
        if (known_) {           // what was already held down when reading began is not a press
            const uint16_t pressed = s.buttons & static_cast<uint16_t>(~buttons_);
            in.stop = stop && !stop_;
            in.moved = (pressed & kSelect) != 0 || (tilted && !tilted_);
            if (side && side != side_) { in.steps = side; repeatAt_ = now + 400; }
            else if (side && now >= repeatAt_) { in.steps = side; repeatAt_ = now + 50; }
        } else {
            repeatAt_ = now + 400;
        }
        known_ = true;
        buttons_ = s.buttons;
        side_ = side;
        stop_ = stop;
        tilted_ = tilted;
        return in;
    }

private:
    static bool Down(const PadState& s, int button) {
        if (button == kLT) return s.leftTrigger > 100;
        if (button == kRT) return s.rightTrigger > 100;
        return (s.buttons & kPadButtons[button].mask) != 0;
    }
    bool known_ = false, tilted_ = false, stop_ = false;
    uint16_t buttons_ = 0;
    int side_ = 0, repeatAt_ = 0;
};

}  // namespace bb
