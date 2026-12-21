// What a controller means to the mod: LT and RT change the amount, B stops, and the d-pad, stick and shoulders select items.
#pragma once
#include <cstdint>

namespace bb {

struct PadState {
    uint16_t buttons = 0;       // as XInput gives them
    uint8_t leftTrigger = 0, rightTrigger = 0;
    int16_t stickY = 0;
};
struct PadInput {
    int steps = 0;
    int holding = 0;            // the trigger held down now: -1 for LT, 1 for RT
    bool stop = false, moved = false;
};

class PadReader {
public:
    // Call with no state when no controller is in use.
    void Reset() { known_ = false; }

    // now is real time in ms, not the game's: the game's timer runs ten times slower in the some menus.
    PadInput Update(const PadState& s, int now) {
        constexpr uint16_t kB = 0x2000, kSelect = 0x0001 | 0x0002 | 0x0100 | 0x0200;     // d-pad up and down, LB and RB
        const int side = s.rightTrigger > 100 ? 1 : s.leftTrigger > 100 ? -1 : 0;
        const bool tilted = s.stickY > 16000 || s.stickY < -16000;
        PadInput in;
        in.holding = side;
        if (known_) {           // what was already held down when reading began is not a press
            const uint16_t pressed = s.buttons & static_cast<uint16_t>(~buttons_);
            in.stop = (pressed & kB) != 0;
            in.moved = (pressed & kSelect) != 0 || (tilted && !tilted_);
            if (side && side != side_) { in.steps = side; repeatAt_ = now + 400; }
            else if (side && now >= repeatAt_) { in.steps = side; repeatAt_ = now + 50; }
        } else {
            repeatAt_ = now + 400;
        }
        known_ = true;
        buttons_ = s.buttons;
        side_ = side;
        tilted_ = tilted;
        return in;
    }

private:
    bool known_ = false, tilted_ = false;
    uint16_t buttons_ = 0;
    int side_ = 0, repeatAt_ = 0;
};

}  // namespace bb
