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
// The round ring of the game's hints, measured in 1920x1080 screenshots at the trapper (2026-12-23): 46.5 across, a faint white when
// waiting; when pressed white, with a grey disc inside and the button a little dimmer. The game's interface draws its own, so this is
// the ring round its cores from the HUD, which is as wide and thick when drawn 55 wide. It sits a little off in its texture.
constexpr const char *kRingDictionary = "rpg_meter", *kRingTexture = "rpg_meter_99";
constexpr float kRingSize = 55, kRingWidth = 46.5f, kRingLeft = 0.5f, kRingUp = 0.5f, kDiscRadius = 19;
constexpr float kRingDistance = 50;                                     // between two buttons, so that their rings do not touch
constexpr int kRingAlpha = 85, kDiscAlpha = 110;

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

// The ring round a button. As in the game it lies under a waiting button, whose corners cover it, and over a pressed one, so draw it
// before the first and after the second. Over a pressed button the disc also lifts the black shadow in the button's texture to its own grey, as in
// the game, where no shadow shows on a pressed button (compared 2026-12-23).
void Ring(float x, float y, bool pressed) {
    if (!Loaded(kRingDictionary)) return;
    if (pressed) {                                                      // the disc, one real row of pixels at a time, so no row is drawn twice
        const float centerX = g_screen.X(x), centerY = g_screen.Y(y), radius = g_screen.Px(kDiscRadius);
        for (float row = std::floor(centerY - radius) + 0.5f; row < centerY + radius; row += 1) {
            const float off = row - centerY, half = radius * radius - off * off;
            if (half <= 0) continue;
            Invoke<void>(0x405224591DF02025, centerX / g_screen.width, row / g_screen.height, 2 * std::sqrt(half) / g_screen.width,        // DRAW_RECT
                         1 / g_screen.height, 255, 255, 255, kDiscAlpha, 0, 0);
        }
    }
    Sprite(kRingTexture, x - kRingLeft, y - kRingUp, kRingSize, 255, kRingDictionary, pressed ? 255 : kRingAlpha);
}

// pressed: dimmer, so that it is 228 under the disc, as in the game; and clearly dimmer when the ring cannot be loaded.
void Draw(int button, bool playStation, float x, float y, bool pressed = false) {
    const bool ring = Loaded(kRingDictionary);                          // asked for from the start, so the first press has it
    char texture[32];
    snprintf(texture, sizeof(texture), "%sbutton_%d_img", playStation ? "ps4_" : "", button);
    Sprite(texture, x, y, kSize, !pressed ? 255 : ring ? 207 : 160);
}
}  // namespace icons
