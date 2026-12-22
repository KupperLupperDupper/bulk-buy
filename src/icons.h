// The game's own controller and mouse icons, drawn from its texture dictionary, so they look the same as its hints and follow a mod that
// replaces them. The same file is in Campfire Queue and Bulk Buy. Included inside namespace keys, after Box and g_screen.
// Seen in the game 2026-12-22: the dictionary is there at once, and both sets use the same numbers.
#pragma once

namespace icons {
constexpr const char* kDictionary = "gamepad_icons_pc";
// The numbers of the buttons are in pad.h.
// In 1920x1080 pixels. A texture has an empty edge: drawn 32 wide, LT is 29 x 27.5 and B 27.5 across, as in the game's hints.
// The game centres them where it centres its keys, and as far apart (measured at Pages in the catalogue, 2026-12-22).
constexpr float kSize = 32, kPlateWidth = 29, kPlateHeight = 27.5f;
// A mouse fills 28 x 29 of 44. The game's key mapping shows it 22 across, but beside the keys of 31 in a hint that was too small (seen 2026-12-22).
constexpr float kMouseSize = 44;

// False until the dictionary has loaded; the mod draws its own icons meanwhile. It is kept, since the game uses it all the time.
bool Loaded() {
    if (Invoke<int>(0x54D6900929CCF162, kDictionary)) return true;      // HAS_STREAMED_TEXTURE_DICT_LOADED
    if (Invoke<int>(0x7332461FC59EB7EC, kDictionary))                   // DOES_STREAMED_TEXTURE_DICT_EXIST
        Invoke<void>(0xC1BA29DF5631B0F8, kDictionary, 0);               // REQUEST_STREAMED_TEXTURE_DICT
    return false;
}

void Sprite(const char* texture, float x, float y, float size, int shade) {
    Invoke<void>(0xC9884ECADE94CB34, kDictionary, texture, g_screen.X(x) / g_screen.width, g_screen.Y(y) / g_screen.height,             // DRAW_SPRITE
                 g_screen.Px(size) / g_screen.width, g_screen.Px(size) / g_screen.height, 0.0f, shade, shade, shade, 255, 0);
}

// The wheel or a side button of a mouse; false for a key. The dictionary has no keys: the game draws those as a plate with text,
// and so does the mod. All of 100 to 117 are mice (all numbers up to 9999 were asked for in the game).
bool DrawMouse(int key, float x, float y, bool pressed) {
    const char* texture = key == VK_MBUTTON ? "button_102_img" : key == VK_XBUTTON1 ? "button_103_img" : key == VK_XBUTTON2 ? "button_104_img" : nullptr;
    if (!texture || !Loaded()) return false;
    Sprite(texture, x, y, kMouseSize, pressed ? 160 : 255);
    return true;
}

// pressed: the same grey frame and dimmer face as the keys, or for a round button only a dimmer face. The letters are holes in the texture, so the frame is four boxes
// around them and not a plate behind; it reaches a little in under the ragged edge.
void Draw(int button, bool plate, bool playStation, float x, float y, bool pressed = false) {
    if (pressed && plate) {
        constexpr float side = 7, width = kPlateWidth + 12, height = kPlateHeight + 12;
        for (const float to : {-1.0f, 1.0f}) {
            Box(x, y + to * (height - side) / 2, width, side, 129);
            Box(x + to * (width - side) / 2, y, side, height - 2 * side, 129);
        }
    }
    char texture[32];
    snprintf(texture, sizeof(texture), "%sbutton_%d_img", playStation ? "ps4_" : "", button);
    Sprite(texture, x, y, kSize, !pressed ? 255 : plate ? 228 : 160);
}
}  // namespace icons
