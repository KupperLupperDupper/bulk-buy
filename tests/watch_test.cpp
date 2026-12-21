// Tests of src/watch.h.
#include "../src/watch.h"

static int failures;
static void Check(const char* name, bool ok) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok) ++failures;
}

int main() {
    // Hashes known from Campfire Queue, which has run in the game.
    Check("hash of a script", bb::Joaat("player_camp") == 954940763u);
    Check("hash of a control", bb::Joaat("INPUT_GAME_MENU_ACCEPT") == 0x43DBF61Fu);
    Check("a shop is known", bb::IsShop(bb::Joaat("shop_general")) && !bb::IsShop(bb::Joaat("player_camp")));
    Check("unknown names show the hash", bb::ControlName(0x12345678) == "12345678");
    Check("prompts as text", bb::Describe({{bb::Joaat("shop_general"), bb::Joaat("INPUT_SHOP_BUY"), 3, false, true}}) ==
                                 "shop_general:INPUT_SHOP_BUY/p3/off/shown");
    bb::Changed<int> changed;
    Check("changed", changed(0) && !changed(0) && changed(1));
    bb::Cash cash;
    Check("the first cash is not a change", !cash.Update(1000, 5));
    const auto loose = cash.Update(900, 10);
    Check("a change without a press", loose && loose->sincePress == -1);
    cash.Pressed(100);
    Check("no change", !cash.Update(900, 150));
    const auto bought = cash.Update(850, 300);
    Check("a purchase", bought && bought->before == 900 && bought->after == 850 && bought->sincePress == 200);
    return failures != 0;
}
