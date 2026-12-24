// The game's own controller and mouse icons, drawn from its texture dictionary, so they look the same as its hints and follow a mod that
// replaces them. The same file is in Campfire Queue and Bulk Buy. Included inside namespace keys, after Box and g_screen.
// Seen in the game 2026-12-22: the dictionary is there at once, and both sets use the same numbers.
#pragma once

namespace icons {
constexpr const char* kDictionary = "gamepad_icons_pc";
// The numbers of the buttons are in pad.h.
// In 1920x1080 pixels. A texture has an empty edge: drawn 32 wide, LT is 29 x 27.5 and B 27.5 across, as in the game's hints.
// The game centres them where it centres its keys, and as far apart (measured at Pages in the catalogue, 2026-12-22).
constexpr float kSize = 32, kPlateWidth = 29;
// A mouse fills 28 x 29 of 44. The game's key mapping shows it 22 across, but beside the keys of 31 in a hint that was too small (seen 2026-12-22).
constexpr float kMouseSize = 44;
// How the game shows a button pressed that is not to be held, measured at Zoom in the photo mode (2026-12-24): a grey, see-through disc of
// 36 over the button, without an edge. A waiting button has nothing round it. (The white ring belongs to hints that must be held.)
constexpr float kDiscRadius = 18, kDiscOff = 0.2f;                       // the game's lies a little to the right of and below the button's middle
constexpr int kDiscAlpha = 118, kPressedShade = 205;                    // the button is then 228, and its black letters 118

// False until the dictionary has loaded; the mod draws its own icons meanwhile. It is kept, since the game uses it all the time.
bool Loaded(const char* dictionary = kDictionary) {
    if (Invoke<int>(0x54D6900929CCF162, dictionary)) return true;      // HAS_STREAMED_TEXTURE_DICT_LOADED
    if (Invoke<int>(0x7332461FC59EB7EC, dictionary))                   // DOES_STREAMED_TEXTURE_DICT_EXIST
        Invoke<void>(0xC1BA29DF5631B0F8, dictionary, 0);               // REQUEST_STREAMED_TEXTURE_DICT
    return false;
}

void Sprite(const char* texture, float x, float y, float size, int shade, const char* dictionary = kDictionary, int alpha = 255) {
    Invoke<void>(0xC9884ECADE94CB34, dictionary, texture, g_screen.X(x) / g_screen.width, g_screen.Y(y) / g_screen.height,             // DRAW_SPRITE
                 g_screen.Px(size) / g_screen.width, g_screen.Px(size) / g_screen.height, 0.0f, shade, shade, shade, alpha, 0);
}

// The wheel or a side button of a mouse; false for a key. The dictionary has no keys: the game draws those as a plate with text,
// and so does the mod. All of 100 to 117 are mice (all numbers up to 9999 were asked for in the game).
bool DrawMouse(int key, float x, float y, bool pressed) {
    const char* texture = key == VK_MBUTTON ? "button_102_img" : key == VK_XBUTTON1 ? "button_103_img" : key == VK_XBUTTON2 ? "button_104_img" : nullptr;
    if (!texture || !Loaded()) return false;
    Sprite(texture, x, y, kMouseSize, pressed ? 160 : 255);
    return true;
}

// Over a pressed button. The disc also lifts the black shadow in the button's texture to its own grey, as in the game.
// One real row of pixels at a time and only whole pixels, so none is drawn twice; the ones the edge goes through get half the strength.
void Disc(float x, float y) {
    const float centerX = g_screen.X(x + kDiscOff), centerY = g_screen.Y(y + kDiscOff), radius = g_screen.Px(kDiscRadius);
    const auto half = [radius](float off) { return off < radius ? std::sqrt(radius * radius - off * off) : 0.0f; };
    for (float top = std::floor(centerY - radius); top < centerY + radius; top += 1) {
        const float above = std::abs(top - centerY), below = std::abs(top + 1 - centerY);
        const float inner = half((std::max)(above, below)), outer = half(top < centerY && top + 1 > centerY ? 0.0f : (std::min)(above, below));
        const float edges[4] = {std::round(centerX - outer), std::round(centerX - inner), std::round(centerX + inner), std::round(centerX + outer)};
        for (int i = 0; i < 3; ++i) {
            const float width = edges[i + 1] - edges[i];
            if (width > 0)
                Invoke<void>(0x405224591DF02025, (edges[i] + width / 2) / g_screen.width, (top + 0.5f) / g_screen.height, width / g_screen.width,          // DRAW_RECT
                             1 / g_screen.height, 255, 255, 255, i == 1 ? kDiscAlpha : kDiscAlpha / 2, 0, 0);
        }
    }
}

void Draw(int button, bool playStation, float x, float y, bool pressed = false) {
    char texture[32];
    snprintf(texture, sizeof(texture), "%sbutton_%d_img", playStation ? "ps4_" : "", button);
    Sprite(texture, x, y, kSize, pressed ? kPressedShade : 255);
    if (pressed) Disc(x, y);
}
}  // namespace icons
