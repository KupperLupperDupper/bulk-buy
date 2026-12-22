// What the line shows for a key the player chose in the ini, so that no key is blank or wrong.
// The same file is in Campfire Queue and Bulk Buy. The numbers are Windows' virtual-key codes.
#pragma once
#include <windows.h>
#include <string>

namespace keynames {

// The number the mod can use: Windows tells the mod about Shift, Ctrl and Alt without saying which side. The left and right mouse
// buttons belong to the game, and a number that is no key cannot be pressed, so then the usual key is used.
inline int Usable(int key, int fallback) {
    if (key == VK_LSHIFT || key == VK_RSHIFT) return VK_SHIFT;
    if (key == VK_LCONTROL || key == VK_RCONTROL) return VK_CONTROL;
    if (key == VK_LMENU || key == VK_RMENU) return VK_MENU;
    return key < VK_CANCEL + 1 || key > 254 ? fallback : key;
}

// UTF-8, and safe inside the game's text, where < & and ~ mean something.
inline std::string Name(int key) {
    struct Named { int key; const char* name; };
    constexpr Named named[] = {
        {VK_MBUTTON, "M3"}, {VK_XBUTTON1, "M4"}, {VK_XBUTTON2, "M5"},       // a mouse: only shown when the game's icons cannot be loaded
        {VK_BACK, "Back"}, {VK_TAB, "Tab"}, {VK_RETURN, "Enter"}, {VK_SHIFT, "Shift"}, {VK_CONTROL, "Ctrl"}, {VK_MENU, "Alt"},
        {VK_PAUSE, "Pause"}, {VK_CAPITAL, "Caps"}, {VK_ESCAPE, "Esc"}, {VK_SPACE, "Space"}, {VK_PRIOR, "PgUp"}, {VK_NEXT, "PgDn"},
        {VK_END, "End"}, {VK_HOME, "Home"}, {VK_LEFT, "Left"}, {VK_UP, "Up"}, {VK_RIGHT, "Right"}, {VK_DOWN, "Down"},
        {VK_SNAPSHOT, "Print"}, {VK_INSERT, "Ins"}, {VK_DELETE, "Del"}, {VK_LWIN, "Win"}, {VK_RWIN, "Win"}, {VK_APPS, "Menu"},
        {VK_MULTIPLY, "Num *"}, {VK_ADD, "Num +"}, {VK_SUBTRACT, "Num -"}, {VK_DECIMAL, "Num ."}, {VK_DIVIDE, "Num /"},
        {VK_NUMLOCK, "NumLk"}, {VK_SCROLL, "ScrLk"},
    };
    for (const Named& n : named) if (n.key == key) return n.name;
    if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z')) return std::string(1, static_cast<char>(key));
    if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) return "Num " + std::to_string(key - VK_NUMPAD0);
    if (key >= VK_F1 && key <= VK_F24) return "F" + std::to_string(key - VK_F1 + 1);
    // The other signs depend on the player's keyboard: the same key is ; on an American one and Æ on a Danish one.
    const wchar_t sign = static_cast<wchar_t>(MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_CHAR) & 0xFFFF);
    if (sign == L'<') return "&lt;";
    if (sign == L'>') return "&gt;";
    if (sign == L'&') return "&amp;";
    // The game's font has the signs of Latin and Cyrillic keyboards but not U+00A8, the two dots of a dead key (seen in the game 2026-12-22).
    const bool known = (sign > L' ' && sign < 0x7F && sign != L'~') || (sign > 0xA0 && sign < 0x180 && sign != 0xA8) || (sign >= 0x400 && sign < 0x460);
    if (!known) return "#" + std::to_string(key);     // its number, as in the ini
    char text[8] = {};
    WideCharToMultiByte(CP_UTF8, 0, &sign, 1, text, sizeof(text) - 1, nullptr, nullptr);
    return text;
}

// How wide the key is drawn, in 1920x1080 pixels: square for one or two signs, wider for a word.
inline float Width(int key, float square) {
    const std::string name = Name(key);
    size_t signs = 0;
    if (name[0] == '&') signs = 1;
    else for (const char c : name) if ((c & 0xC0) != 0x80) ++signs;         // a letter such as Æ is two bytes
    return signs <= 2 ? square : 14 + 9.5f * static_cast<float>(signs);
}

}  // namespace keynames
