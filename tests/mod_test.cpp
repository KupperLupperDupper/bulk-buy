// Runs the built BulkBuy.asi against the fake ScriptHook and reads the log it wrote.
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include "fake.h"

#pragma comment(lib, "user32.lib")

extern "C" __declspec(dllimport) void FakeRun(const FakeScenario*, FakeResult*);
static int failures;

// The mod asks Windows whether Shift is held. The test answers in its place, through the mod's import table.
static bool g_shift;
static SHORT WINAPI FakeKeyState(int key) { return key == VK_SHIFT ? static_cast<SHORT>(g_shift ? 0x8000 : 0) : GetAsyncKeyState(key); }
static bool FakeShift(HMODULE mod, bool held) {
    g_shift = held;
    auto* base = reinterpret_cast<BYTE*>(mod);
    const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* import = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    const auto real = reinterpret_cast<ULONGLONG>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetAsyncKeyState"));
    for (; import->Name; ++import)
        for (auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + import->FirstThunk); thunk->u1.Function; ++thunk) {
            DWORD old;
            if (thunk->u1.Function != real || !VirtualProtect(thunk, sizeof(*thunk), PAGE_READWRITE, &old)) continue;
            thunk->u1.Function = reinterpret_cast<ULONGLONG>(&FakeKeyState);
            VirtualProtect(thunk, sizeof(*thunk), old, &old);
            return true;
        }
    printf("FAIL the mod does not ask for Shift\n");
    ++failures;
    return false;
}
static std::string g_text;
static int g_part, g_parts = 1, g_runs;      // the runs can be shared between processes, each in its own folder
static bool g_mine;

static void Run(const char* name, const FakeScenario& s, int bought, int buys, const char* line, const char* text, bool checkVersion = false) {
    g_mine = g_runs++ % g_parts == g_part;
    if (!g_mine) return;
    char ini[MAX_PATH], asi[MAX_PATH];
    GetFullPathNameA("BulkBuy.ini", MAX_PATH, ini, nullptr);
    GetFullPathNameA("BulkBuy.asi", MAX_PATH, asi, nullptr);
    WritePrivateProfileStringA("General", "check_version", checkVersion ? "1" : "0", ini);
    WritePrivateProfileStringA("General", "less_key", s.mouse ? "5" : "65", ini);
    WritePrivateProfileStringA("General", "more_key", s.mouse ? "6" : "68", ini);
    WritePrivateProfileStringA("General", "shift_step", s.shiftStep, ini);
    WritePrivateProfileStringA("General", "pad_less", s.sticks ? "LS" : "LT", ini);
    WritePrivateProfileStringA("General", "pad_more", s.sticks ? "RS" : "RT", ini);
    HMODULE mod = LoadLibraryA(asi);
    FakeResult r{};
    if (mod && FakeShift(mod, s.shift)) { FakeRun(&s, &r); }
    if (mod) FreeLibrary(mod);
    const bool ok = mod && r.bought == bought && r.buys == buys && r.cash == s.cash - 30 * bought && !r.stray && !strcmp(r.line, line) && !strcmp(r.text, text);
    printf("%s %-32s bought %d/%d in %d/%d, cash %d, stray %d, line \"%s\", \"%s\"\n", ok ? "ok  " : "FAIL", name, r.bought, bought, r.buys, buys, r.cash, r.stray, r.line, r.text);
    if (!ok) ++failures;
    // A purchase in one go replaces the game's notice; anything else leaves it alone.
    char notice[64] = "";
    if (r.bought > r.buys) sprintf_s(notice, "%dx Item", r.bought * (s.item == 6 ? 5 : 1));
    if (strcmp(r.notice, notice) || r.cleared != (*notice ? (s.stubborn ? 2 : 1) : 0) || r.posted != r.cleared) {
        printf("FAIL   notice \"%s\", wanted \"%s\", cleared %d, posted %d\n", r.notice, notice, r.cleared, r.posted);
        ++failures;
    }
    if ((r.noZoom > 0) != (s.controller && (s.catalogue || s.view) && !s.sticks)) {
        printf("FAIL   zoom turned off %d times\n", r.noZoom);
        ++failures;
    }
    // On a controller and for a mouse the game's own icons, or drawn ones when they cannot be loaded.
    if ((r.icons > 0) != ((s.controller || s.mouse) && !s.noIcons) || (r.letters > 0) != s.noIcons) {
        printf("FAIL   %d icons, %d letters\n", r.icons, r.letters);
        ++failures;
    }
    // A pressed button has a disc over it, and the two stand as close as the game's own.
    const bool discs = s.controller && !s.noIcons && *r.line;
    if ((r.discs > 0) != discs || r.wrongDiscs || (discs && (std::abs(r.iconGap - 36) > 0.1f || std::abs(r.discMoment / r.discArea) > 0.6f))) {
        printf("FAIL   %d rows of a disc, %d wrong, %.1f apart, %.2f off the middle\n", r.discs, r.wrongDiscs, r.iconGap, r.discMoment / r.discArea);
        ++failures;
    }
    // Above Buy in the list menu, one row higher when View stands there, above Zoom in the catalogue, and in Zoom's place on a controller where RT changes the amount.
    const float row = !s.catalogue ? (s.view && (!s.controller || s.sticks) ? 873.4f : 922.0f) : s.controller && !s.sticks ? 777.0f : 728.0f;
    if (*r.line && std::abs(r.lineY * 1080 + 10 - row) > 12) {
        printf("FAIL   the line's text starts at %.0f, wanted around %.0f\n", r.lineY * 1080, row - 10);
        ++failures;
    }
    std::stringstream log;
    log << std::ifstream("BulkBuy.log").rdbuf();
    g_text = log.str();
}
static void Has(const char* text, bool wanted = true) {
    if (!g_mine) return;
    const bool ok = (g_text.find(text) != std::string::npos) == wanted;
    printf("%s %s \"%s\"\n", ok ? "ok  " : "FAIL", wanted ? "log has" : "log lacks", text);
    if (!ok) ++failures;
}

int main(int argc, char** argv) {
    if (argc == 3) { g_part = atoi(argv[1]); g_parts = atoi(argv[2]); }
    FakeScenario s;
    Run("5 apples in one go", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    Has("shop scripts: shop_horse_shop_sp");
    Has("shop_horse_shop_sp:INPUT_GAME_MENU_OPTION/p3/off");
    Has("INPUT_CONTEXT_X", false);
    Has("list menu open");
    Has("pressed INPUT_GAME_MENU_ACCEPT");
    Has("cash 5000 -> 4970 cents (-30)");
    Has("price 30 for 1, have 7 of 57");
    Has("one purchase of 4 more: 4 arrived, paid 120");
    s = {}; s.add = 2; Run("they arrive a little later", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.add = -1; s.idleMs = 3600; Run("yes, but nothing arrives", s, 1, 1, "Amount: 5", "Stopped: the game did not react");
    s = {}; s.more = 0; Run("amount left at 1", s, 1, 1, "Amount: 1", "");
    s = {}; s.cash = 100; s.more = 9; Run("money for 3, asked for 10", s, 3, 1, "Amount: 3", "Bought 3 of 3");
    s = {}; s.room = 4; s.more = 9; Run("room for 4, asked for 10", s, 4, 1, "Amount: 4", "Bought 4 of 4");
    s = {}; s.shop = 10; s.item = 3; Run("meat at the butcher", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 10; s.staleBack = true; Run("salted meat after another shop", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 10; s.selling = true; Run("selling at the butcher is left alone", s, 1, 1, "", "");
    s = {}; s.shop = 18; s.item = 4; Run("bait at the trapper", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 18; s.item = 4; s.view = true; Run("View left on the screen", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    Has("View is on the screen");
    s.controller = true; Run("View, on a controller", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s.sticks = true; Run("View, a controller's sticks", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 18; s.item = 5; Run("a holster at the trapper", s, 1, 1, "", "");
    Has("left alone at the trapper");
    s = {}; s.shop = 18; s.item = 4; s.selling = true; Run("selling at the trapper is left alone", s, 1, 1, "", "");
    s = {}; s.shop = 18; s.item = 6; Run("arrows at the trapper, 5 in a pack", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    Has("price 30 for 5, have 7 of 57");
    Has("one purchase of 4 more: 20 arrived, paid 120");
    s = {}; s.shop = 18; s.item = 6; s.room = 17; s.more = 9; Run("room for 3 packs of arrows", s, 3, 1, "Amount: 3", "Bought 3 of 3");
    s = {}; s.shop = 18; s.item = 6; s.moneyLate = 3; Run("the arrows come before the money goes", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 18; s.item = 6; s.moneyLate = -3; Run("the arrows come after the money goes", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shop = 18; s.item = 6; s.noMaximum = true; Run("arrows, but no known maximum", s, 1, 1, "", "");
    s = {}; s.shop = 18; s.item = 8; s.room = 2; Run("throwing knives, room for 2", s, 2, 1, "Amount: 2", "Bought 2 of 2");
    Has("shown most 9, weapon most 0, thrown most 0");
    s = {}; s.shop = 18; s.item = 7; Run("a locked tomahawk", s, 1, 1, "", "");
    s = {}; s.item = 6; Run("arrows outside the trapper", s, 1, 1, "", "");
    s = {}; s.item = 3; Run("other goods in the stable", s, 1, 1, "", "");
    Has("left alone");
    s = {}; s.item = 1; Run("a saddle is left alone", s, 1, 1, "", "");
    s = {}; s.item = 2; Run("the care service is left alone", s, 1, 1, "", "");
    s = {}; s.shop = 3; Run("another shop is left alone", s, 1, 1, "", "");
    s = {}; s.special = true; Run("an item shown in yellow", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.controller = true; Run("a controller in the stable", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.controller = true; s.noIcons = true; Run("a controller, no game icons", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.controller = true; s.catalogue = true; s.shop = 3; Run("a controller in the catalogue: no zoom", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.controller = true; s.catalogue = true; s.shop = 3; s.sticks = true; Run("the sticks in the catalogue: RT zooms", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.mouse = true; Run("the side buttons of a mouse", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.mouse = true; s.catalogue = true; s.shop = 3; Run("a mouse in the catalogue", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.mouse = true; s.noIcons = true; Run("a mouse, no game icons", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.shift = true; s.more = 2; s.cash = 50000; Run("two presses with Shift", s, 21, 1, "Amount: 21", "Bought 21 of 21");
    s = {}; s.shift = true; s.more = 3; s.room = 25; Run("Shift stops at the room", s, 25, 1, "Amount: 25", "Bought 25 of 25");
    s = {}; s.shift = true; s.shiftStep = "100"; s.more = 5; s.cash = 100000; s.room = 900; Run("500 with shift_step=100", s, 501, 1, "Amount: 501", "Bought 501 of 501");
    s = {}; s.shift = true; s.more = 2; s.catalogue = true; s.shop = 3; Run("Shift in the catalogue", s, 21, 1, "Amount: 21", "Bought 21 of 21");
    s = {}; s.stubborn = true; Run("the game shows its notice anyway", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.catalogue = true; s.shop = 3; Run("the catalogue", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    s = {}; s.catalogue = true; s.shop = 3; s.cash = 100; s.more = 9; Run("the catalogue: money for 3 of 10", s, 3, 1, "Amount: 3", "Bought 3 of 3");
    Has("price 30 for 1, have 7 of 57");
    Has("not the expected", false);
    const char* discounts[] = {"the catalogue: discount on all", "the catalogue: discount on the item", "the catalogue: discount on the type", "the catalogue: discount by price", "the catalogue: the item's discount"};
    for (int i = 0; i < 5; ++i) {
        s = {}; s.catalogue = true; s.shop = 3; s.cash = 100; s.more = 9; s.pricing = i + 1; Run(discounts[i], s, 3, 1, "Amount: 3", "Bought 3 of 3");
        Has("price 30 for 1, have 7 of 57");
        Has("not the expected", false);
    }
    s = {}; s.catalogue = true; s.shop = 3; s.more = 9; s.pricing = 6; Run("the catalogue: no price to read", s, 1, 1, "Amount: 1", "No money or room for more");
    s = {}; s.catalogue = true; s.shop = 3; s.room = 4; s.more = 9; Run("the catalogue: room for 4", s, 4, 1, "Amount: 4", "Bought 4 of 4");
    s = {}; s.catalogue = true; s.shop = 3; s.item = 1; Run("the catalogue: not everything", s, 1, 1, "", "");
    s = {}; s.catalogue = true; s.shop = 3; s.shelf = true; Run("an item from the shelf", s, 1, 1, "", "");
    s = {}; s.catalogue = true; s.shop = 3; s.cash = 50; s.more = 9; Run("the catalogue: money for only one", s, 1, 1, "Amount: 1", "No money or room for more");
    s = {}; s.catalogue = true; s.shop = 3; s.noPages = true; Run("a shop without pages", s, 1, 1, "", "");
    s = {}; s.add = 0; Run("the game refuses the rest", s, 1, 1, "Amount: 5", "Stopped: the game did not react");
    Has("the game refused 4 more");
    s = {}; s.badTable = true; Run("unexpected prompt table", s, 5, 1, "Amount: 5", "Bought 5 of 5");
    Has("unexpected, prompts are not read");
    s = {}; Run("another game version", s, 1, 1, "", "", true);
    Has("OFF: built for");
    printf(failures ? "%d FAILED\n" : "mod test: all passed\n", failures);
    return failures != 0;
}
