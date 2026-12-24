// Tests of src/buy.h and src/lang.h.
#include <cstdint>
#include <cstdio>
#include "../src/keynames.h"
#include "../src/screen.h"
#include "../src/buy.h"
#include "../src/lang.h"

#pragma comment(lib, "user32.lib")
static int failures;
static void Check(const char* name, bool ok) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}

int main() {
    Check("most: room", bb::Most({1, 30, 100000, 7}) == 7);
    Check("most: money", bb::Most({1, 30, 100, 7}) == 3);
    Check("most: unknown room", bb::Most({1, 30, 100000, -1}) == 99);
    Check("most: at least 1", bb::Most({1, 30, 0, 0}) == 1);
    Check("most: whole packs", bb::Most({1, 30, 1000, 12, 0, 5}) == 2);
    Check("most: a price worked out beforehand", bb::Most({1, 0, 303, 97, 2, 1, true, 225}) == 1 && bb::Most({1, 0, 20921, 99, 0, 1, true, 338}) == 61);
    Check("most: no price", bb::Most({1, 0, 100000, 97}) == 1);
    Check("rest: what was asked for", bb::Rest(5, 1, 30, {1, 30, 1000, 50}) == 4);
    Check("rest: money", bb::Rest(5, 1, 30, {1, 30, 70, 50}) == 2);
    Check("rest: room", bb::Rest(5, 1, 30, {1, 30, 1000, 3}) == 3);
    Check("rest: room for items that come in packs", bb::Rest(5, 5, 30, {1, 30, 1000, 12}) == 2);
    Check("rest: unknown room", bb::Rest(5, 1, 30, {1, 30, 1000, -1}) == 4);
    Check("rest: money for no more", bb::Rest(5, 1, 30, {1, 30, 20, 50}) == 0);
    Check("rest: the first one gave nothing", bb::Rest(5, 0, 30, {1, 30, 1000, 50}) == 0);
    Check("bought: at the known price", bb::JustBought({1, 30, 100, 50, 3}, {1, 30, 70, 49, 4}) == 30);
    Check("bought: another price", bb::JustBought({1, 30, 100, 50, 3}, {1, 30, 60, 49, 4}) == 0);
    Check("bought: another item", bb::JustBought({1, 30, 100, 50, 3}, {2, 30, 70, 49, 4}) == 0);
    Check("bought: price not known", bb::JustBought({1, 0, 100, 50, 3}, {1, 0, 60, 49, 4}) == 40);
    Check("bought: price not known and nothing came", bb::JustBought({1, 0, 100, 50, 3}, {1, 0, 60, 50, 3}) == 0);
    // The name on the key: every key has one, nothing the game's text would read as a code, and the ones people know are right.
    for (int key = 1; key < 255; ++key) {
        const std::string name = keynames::Name(key);
        const bool escaped = name == "&lt;" || name == "&gt;" || name == "&amp;";
        bool ok = !name.empty() && name.size() <= 7 && name.find('~') == std::string::npos && (escaped || name.find_first_of("<>&") == std::string::npos);
        for (const char c : name) ok = ok && static_cast<unsigned char>(c) >= ' ' && c != 127;
        ok = ok && name != " " && keynames::Width(key, 31) >= 31 && keynames::Width(key, 31) < 90;
        if (!ok) { printf("FAIL the name of key %d: %s\n", key, name.c_str()); ++failures; }
    }
    Check("names of keys", keynames::Name('A') == "A" && keynames::Name('7') == "7" && keynames::Name(VK_F12) == "F12" && keynames::Name(VK_ADD) == "Num +");
    Check("names of keys without a sign", keynames::Name(VK_SPACE) == "Space" && keynames::Name(VK_RETURN) == "Enter" && keynames::Name(VK_LEFT) == "Left" && keynames::Name(5) == "M4");
    Check("numbers that cannot be used", keynames::Usable(VK_RSHIFT, 'A') == VK_SHIFT && keynames::Usable(0, 'A') == 'A' && keynames::Usable(1, 'A') == 'A' && keynames::Usable(999, 'D') == 'D' && keynames::Usable(5, 'A') == 5);
    Check("wide keys", keynames::Width('A', 31) == 31 && keynames::Width(5, 31) == 31 && keynames::Width(VK_SPACE, 31) > 55);
    const bb::Screen wide;
    Check("clicks on wide keys", bb::AmountKeyAt(wide, 1833, 777, 1863, 777, 80, 60) == 1 && bb::AmountKeyAt(wide, 1804, 777, 1863, 777, 80, 60) == 1 && bb::AmountKeyAt(wide, 1725, 777, 1863, 777, 80, 60) == -1 && bb::AmountKeyAt(wide, 1715, 777, 1863, 777, 80, 60) == 0);
    for (int l = 0; l < bb::kLanguages; ++l)
        for (int m = 0; m < bb::kMsgs; ++m) {
            const std::string text = bb::Tr(l, static_cast<bb::Msg>(m));
            const bool two = m == static_cast<int>(bb::Msg::Bought), one = two || m == static_cast<int>(bb::Msg::Amount);
            if (text.empty() || (text.find("{1}") != std::string::npos) != one || (text.find("{2}") != std::string::npos) != two) {
                printf("FAIL text %d in %s\n", m, bb::LanguageCode(l));
                ++failures;
            }
        }
    printf(failures ? "%d FAILED\n" : "buy test: all passed\n", failures);
    return failures != 0;
}
