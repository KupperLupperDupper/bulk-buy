// What the mod draws and reads from the player: the amount line, messages, sounds, clicks and the controller.
// Taken from Campfire Queue 0.6.2, where it has been seen in the game. Included by main.cpp only, after its settings and Log.
#pragma once

const char* Literal(const char* text) { return Invoke<const char*>(0xFA925AC00EB830B9, 10, "LITERAL_STRING", text); }

// Short messages at the bottom, drawn the way the game's objective message looks.
class Messages {
public:
    void Show(const std::string& text, int now, int ms) { text_ = text; until_ = now + ms; }
    void Update(int now) const {
        if (!g_cfg.messages || now >= until_) return;
        const int alpha = (std::min)(255, (until_ - now) * 255 / 400);          // fades out at the end
        char styled[640];
        snprintf(styled, sizeof(styled), "<TEXTFORMAT RIGHTMARGIN='0'><P ALIGN='Center'><FONT FACE='$body' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
                 g_screen.Font(g_cfg.messageSize), text_.c_str());
        for (int shadow = 2; shadow >= 0; shadow -= 2) {
            const int shade = shadow ? 0 : 255;
            Invoke<void>(0x16FA5CE47F184F1E, shade, shade, shade, alpha);       // _BG_SET_TEXT_COLOR
            Invoke<void>(0x16794E044C9EFB58, Literal(styled), g_screen.Px(static_cast<float>(shadow)) * 2 / g_screen.width,   // _BG_DISPLAY_TEXT
                         (g_screen.Y(g_cfg.messageY + static_cast<float>(shadow)) - g_screen.Px(static_cast<float>(g_cfg.messageSize) * 0.73f)) / g_screen.height);
        }
    }

private:
    std::string text_;
    int until_ = 0;
};

// The size of the game's picture, from its window. Kept as it was while the game is minimized.
void ReadScreen() {
    struct Found { RECT rect; HWND window; } found{};
    EnumWindows([](HWND window, LPARAM result) -> BOOL {
        DWORD process = 0;
        GetWindowThreadProcessId(window, &process);
        RECT r{};
        Found& most = *reinterpret_cast<Found*>(result);
        if (process == GetCurrentProcessId() && IsWindowVisible(window) && GetClientRect(window, &r) && r.right * r.bottom > most.rect.right * most.rect.bottom) most = {r, window};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&found));
    const RECT best = found.rect;
    if (best.right < 320 || best.bottom < 200) return;
    g_window = found.window;
    const float width = static_cast<float>(best.right), height = static_cast<float>(best.bottom);
    if (width == g_screen.width && height == g_screen.height) return;
    g_screen.width = width;
    g_screen.height = height;
    Log("resolution %ld x %ld", best.right, best.bottom);
}

bool GameInFront() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// The controller, read through Windows' XInput, since the game has no control for LT in the shop menu.
class Pad {
public:
    // The game decides whether the keyboard or a controller is in use.
    static bool InUse() { return Invoke<int>(0xA571D46727E2B718, 0) == 0; }     // IS_USING_KEYBOARD_AND_MOUSE

    bb::PadInput Read(bool inUse, int now) {
        if (!inUse || !GameInFront() || !Load()) { reader_.Reset(); return {}; }
        State s{};
        if (index_ < 0 || get_(index_, &s) != ERROR_SUCCESS) {
            index_ = -1;
            reader_.Reset();
            if (now < nextSearch_) return {};       // asking for a controller that is not there is slow
            nextSearch_ = now + 2000;
            for (DWORD i = 0; i < 4 && index_ < 0; ++i) if (get_(i, &s) == ERROR_SUCCESS) index_ = static_cast<int>(i);
            Log(index_ < 0 ? "a controller is in use, but Windows' XInput does not see it" : "controller %d found", index_);
            if (index_ < 0) return {};
        }
        return reader_.Update({s.buttons, s.leftTrigger, s.rightTrigger, s.leftY}, now, g_cfg.pad);
    }

private:
    struct State { DWORD packet; WORD buttons; BYTE leftTrigger, rightTrigger; SHORT leftX, leftY, rightX, rightY; };     // XINPUT_STATE
    using Get = DWORD(WINAPI*)(DWORD, State*);
    bool Load() {
        if (!tried_) {
            tried_ = true;
            if (HMODULE dll = LoadLibraryExA("xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
                get_ = reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(dll, "XInputGetState")));
        }
        return get_ != nullptr;
    }
    bb::PadReader reader_;
    Get get_ = nullptr;
    bool tried_ = false;
    int index_ = -1, nextSearch_ = 0;
};

// Lines in the style of the game's key hints: "Amount: 5 [A][D]". They are drawn by
// hand: the game hides a real prompt on A and D in the shop menu. The keys are read from the keyboard.
namespace keys {
constexpr float kKey = bb::kKeySize, kDistance = bb::kKeyDistance, kGap = 10, kRow = 48.6f;     // measured in a 1920x1080 screenshot
enum class Shape { Key, Trigger };                                      // square, a flat plate

// All places are in 1920x1080 pixels; g_screen turns them into the current resolution. Text sizes are real pixels.
void Label(const char* styled, float x, float centerY, int size, int shade) {
    Invoke<void>(0x16FA5CE47F184F1E, shade, shade, shade, 255);             // _BG_SET_TEXT_COLOR
    Invoke<void>(0x16794E044C9EFB58, Literal(styled), x,                    // _BG_DISPLAY_TEXT
                 (g_screen.Y(centerY) - g_screen.Px(static_cast<float>(size) * 0.73f)) / g_screen.height);
}

void Box(float x, float y, float width, float height, int shade = 255) {
    Invoke<void>(0x405224591DF02025, g_screen.X(x) / g_screen.width, g_screen.Y(y) / g_screen.height,           // DRAW_RECT
                 g_screen.Px(width) / g_screen.width, g_screen.Px(height) / g_screen.height, shade, shade, shade, 255, 0, 0);
}

#include "icons.h"

void Plate(float x, float y, float width, float height, int shade) { Box(x, y, width, height + 0.05f, shade); }

// Used only when the game's own icons cannot be loaded.
// The game's controller icons, measured in 1920x1080 screenshots (2026-12-21): LT and RT (in the item wheel) are
// square-cornered plates of 26 x 24, the letters are the hints' own font, and a soft shadow falls down to the right.
constexpr float kPlateWidth = 26, kPlateHeight = 24, kPlateDistance = 31, kShadow = 1.5f;
constexpr int kShadowShade = 12;

// pressed: the game's own press look, measured in screenshots: a grey frame round the key and a dimmer key.
void Key(const char* text, Shape shape, float x, float y, bool pressed = false, float keyWidth = kKey) {
    const bool key = shape == Shape::Key;
    const float width = key ? keyWidth : kPlateWidth, height = key ? kKey : kPlateHeight;
    if (pressed) Plate(x, y, width + 12, height + 12, 129);
    else if (!key) Plate(x + kShadow, y + kShadow, width, height, kShadowShade);
    Plate(x, y, width, height, pressed ? 228 : 255);
    const int size = key ? g_cfg.keySize : 17;
    char letter[200];
    snprintf(letter, sizeof(letter), "<TEXTFORMAT RIGHTMARGIN='0'><P ALIGN='Center'><FONT FACE='$%s' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
             key ? g_cfg.keyFont : "title", g_screen.Font(size), text);
    Label(letter, g_screen.X(x) / g_screen.width * 2 - 1, y + (key ? g_cfg.keyDrop : 1.4f), size, 0);
}
void Key(int key, float x, float y, bool pressed = false) {
    if (!icons::DrawMouse(key, x, y, pressed)) Key(keynames::Name(key).c_str(), Shape::Key, x, y, pressed, keynames::Width(key, kKey));
}
// A controller button: the game's own icon, or drawn when the icons cannot be loaded.
void PadKey(int button, float x, float y, bool pressed = false) {
    const bb::PadButton& b = bb::kPadButtons[button];
    const char* name = g_cfg.playStation ? b.playStation : b.name;
    if (icons::Loaded()) icons::Draw(b.icon, g_cfg.playStation, x, y, pressed);
    else Key(name, Shape::Trigger, x, y, pressed);
}

// ScriptHook only tells the mod about the keyboard, so the wheel and side buttons of a mouse are read from Windows.
class MouseButton {
public:
    // How many presses this frame: one when it goes down, and more while it is held, as with the keys.
    int Presses(int key) {
        const bool down = key >= VK_MBUTTON && key <= VK_XBUTTON2 && GameInFront() && (GetAsyncKeyState(key) & 0x8000);
        const ULONGLONG now = GetTickCount64();
        const bool press = down && (!down_ || now >= repeatAt_);
        if (press) repeatAt_ = now + (down_ ? 50 : 400);
        down_ = down;
        return press;
    }

private:
    bool down_ = false;
    ULONGLONG repeatAt_ = 0;
};

// The text ends at the given place, with the shadow the game's own hints have.
void Text(const char* text, float right, float y) {
    char styled[512];
    for (int shadow = 2; shadow >= 0; shadow -= 2) {
        const float margin = g_screen.width - g_screen.X(right + static_cast<float>(shadow));
        snprintf(styled, sizeof(styled), "<TEXTFORMAT RIGHTMARGIN='%d'><P ALIGN='Right'><FONT FACE='$title' SIZE='%d'>~s~%s</FONT></P><TEXTFORMAT>",
                 static_cast<int>(margin + 0.5f), g_screen.Font(g_cfg.textSize), text);
        Label(styled, 0, y + g_cfg.textDrop + static_cast<float>(shadow), g_cfg.textSize, shadow ? 0 : 255);
    }
}

// Which key of the amount line is at a place in pixels.
int KeyAt(float x, float y) {
    return bb::AmountKeyAt(g_screen, x, y, g_cfg.lineRight, g_cfg.lineY, keynames::Width(g_keyLess, kKey), keynames::Width(g_keyMore, kKey));
}

// A left click on the A or D key of the amount line: -1, +1, or 0. The game shows its own cursor in the shop menu, but its
// click control does not reach the mod (seen 2026-12-21), so the button and the place are read from Windows, in the game's window.
// The game's own cursor controls are a second way in.
int Clicked() {
    constexpr UINT32 kCursorX = 0xD6C4ECDC, kCursorY = 0xE4130778, kCursorAccept = 0x9D2AEA88;
    static bool wasDown = false;
    static ULONGLONG lastPress = 0;
    const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;      // the primary button
    const SHORT state = GameInFront() ? GetAsyncKeyState(button) : 0;
    const ULONGLONG real = GetTickCount64();
    // Bit 0 catches a click that went down and up between two frames. One click was seen counted twice, a frame apart, so a
    // new press within 80 ms of the last one is left out; no hand clicks that fast.
    const bool windows = (state & 0x8001) && !wasDown && real - lastPress > 80;
    if (windows) lastPress = real;
    wasDown = (state & 0x8000) != 0;
    float x = 0, y = 0;
    POINT p{};
    if (windows && g_window && GetCursorPos(&p) && ScreenToClient(g_window, &p)) {
        x = static_cast<float>(p.x);
        y = static_cast<float>(p.y);
    } else if (Invoke<int>(0x580417101DDB492F, 0, kCursorAccept) || Invoke<int>(0x91AEF906BCA88877, 0, kCursorAccept)) {   // IS_(DISABLED_)CONTROL_JUST_PRESSED
        x = Invoke<float>(0x11E65974A982637C, 0, kCursorX) * g_screen.width;            // GET_DISABLED_CONTROL_NORMAL
        y = Invoke<float>(0x11E65974A982637C, 0, kCursorY) * g_screen.height;
    } else {
        return 0;
    }
    const int key = KeyAt(x, y);
    Log("click at %.0f, %.0f (%s, %llu ms): %d", x, y, windows ? "windows" : "game", real % 100000, key);
    return key;
}

// Plays menu sounds the way Campfire Queue does: each with its own sound id, so quick clicks overlap instead of
// cutting each other off. Ids are given back when their sound has ended; the oldest is stopped if all are in use.
class Sounds {
public:
    void Play(const char* name) {
        Update();
        if (count_ == kMost) { Invoke<void>(0x3210BCB36AF7621B, ids_[0]); Free(0); }                  // _STOP_SOUND_WITH_ID
        const int id = Invoke<int>(0x430386FE9BF80B45);                                                  // GET_SOUND_ID
        if (id == -1) return;
        Invoke<void>(0xCE5D0FFE83939AF1, id, name, "HUD_SHOP_SOUNDSET", true);                              // _PLAY_SOUND_FRONTEND_WITH_SOUND_ID
        ids_[count_++] = id;
    }
    void Update() {
        for (int i = count_ - 1; i >= 0; --i)
            if (Invoke<int>(0x84848E1C0FC67DBB, ids_[i])) Free(i);                                     // _HAS_SOUND_ID_FINISHED
    }
private:
    static constexpr int kMost = 8;
    void Free(int i) {
        Invoke<void>(0x353FC880830B88FA, ids_[i]);                                                     // RELEASE_SOUND_ID
        for (int j = i + 1; j < count_; ++j) ids_[j - 1] = ids_[j];
        --count_;
    }
    int ids_[kMost] = {}, count_ = 0;
};

// The key of the amount line under the game's cursor (-1, 1 or 0), read from Windows like the clicks.
int Hovered() {
    POINT p{};
    if (!g_window || !GameInFront() || !GetCursorPos(&p) || !ScreenToClient(g_window, &p)) return 0;
    return KeyAt(static_cast<float>(p.x), static_cast<float>(p.y));
}

// The amount key held down now: the mouse button on A or D, or the key itself. The game shows its own hints pressed for as
// long as they are held (measured in a 60 FPS recording, 2026-12-21).
int Holding() {
    if (!GameInFront()) return 0;
    const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
    if (GetAsyncKeyState(button) & 0x8000) { if (const int key = Hovered()) return key; }
    if (GetAsyncKeyState(g_keyMore) & 0x8000) return 1;
    if (GetAsyncKeyState(g_keyLess) & 0x8000) return -1;
    return 0;
}

// pressed: -1 or 1 shows that key pressed for a moment, as the game does with its own hints.
void DrawAmount(int amount, bool pad, int pressed) {
    const bool own = pad && icons::Loaded();
    static int logged = -1;
    if (pad && logged != static_cast<int>(own)) { logged = own; Log("controller icons: %s", own ? "the game's own" : "drawn by the mod"); }
    float width = own ? icons::kRingWidth : pad ? kPlateWidth : keynames::Width(g_keyLess, kKey);          // of the left one
    float more = g_cfg.lineRight - (own ? kKey : width) / 2, less = more - (own ? icons::kRingDistance : pad ? kPlateDistance : kDistance);
    if (!pad) {                                                             // the keys can be wider than a square, each on its own
        const float moreWidth = keynames::Width(g_keyMore, kKey);
        more = g_cfg.lineRight - moreWidth / 2;
        less = g_cfg.lineRight - moreWidth - (kDistance - kKey) - width / 2;
    }
    if (pad) {
        const auto button = [own](int which, float x, bool down) {
            if (own && !down) icons::Ring(x, g_cfg.lineY, false);
            PadKey(which, x, g_cfg.lineY, down);
            if (own && down) icons::Ring(x, g_cfg.lineY, true);
        };
        button(g_cfg.pad.less, less, pressed < 0);
        button(g_cfg.pad.more, more, pressed > 0);
    } else {
        Key(g_keyLess, less, g_cfg.lineY, pressed < 0);
        Key(g_keyMore, more, g_cfg.lineY, pressed > 0);
    }
    const std::string text = bb::Format(Tr(bb::Msg::Amount), amount);
    Text(text.c_str(), less - width / 2 - (own ? 3 : kGap), g_cfg.lineY);          // the game puts its text this close to a ring
}

}  // namespace keys
