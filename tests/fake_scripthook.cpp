// A stand-in for ScriptHookRDR2.dll: Horse Provisions in a stable, where the player sets an amount and buys one.
// It is a model of the scripts, not proof that the real game reacts. Any native that is not known counts as stray,
// and so do a changed global and any press by the mod.
#include <windows.h>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../src/watch.h"
#include "fake.h"

#define API __declspec(dllexport)
typedef void (*KeyboardHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);

namespace {
constexpr int kShopThread = 5, kCampThread = 7, kEntry = 5035, kPrice = 30, kMenu = 1914319 + 16855 + 3;
std::map<int, UINT64> globals, before;       // only what the scenario sets; everything else is 0
void (*scriptMain)();
KeyboardHandler keyboard;
std::vector<UINT64> args;
UINT64 hash, result;
FakeScenario sc;
FakeResult res;
int frame, have, late, lateAt, boughtAt, zoomOffAt;
float iconX;                    // where the last button was drawn
bool playerBuys;
bool asked;                              // for the icon dictionary

void Prompt(int i, int priority, int flags, const char* control, int thread) {
    const int entry = 1945188 + 1 + i * 18;
    globals[entry] = priority; globals[entry + 1] = flags; globals[entry + 3] = 100 + i;
    globals[entry + 4] = bb::Joaat(control); globals[entry + 16] = thread;
}
UINT32 Item() { return bb::Joaat(sc.item == 0 ? "CONSUMABLE_APPLE" : sc.item == 1 ? "HORSE_EQUIPMENT_SADDLE" : sc.item == 3 ? "PROVISION_MATURE_VENISON" : sc.item == 4 ? "CONSUMABLE_HERBIVORE_BAIT" : sc.item == 5 ? "PROVISION_REINFORCED_HOLSTER_BEAR" : sc.item == 6 ? "AMMO_ARROW" : sc.item == 7 ? "AMMO_TOMAHAWK" : sc.item == 8 ? "AMMO_THROWING_KNIVES" : "CONSUMABLE_HORSE_CARE_PACKAGE"); }
bool Ammo() { return sc.item >= 6; }
int Pack() { return sc.item == 6 ? 5 : 1; }
UINT64 Float(float value) { UINT32 bits; memcpy(&bits, &value, sizeof(bits)); return bits; }
UINT32 Colour() { return bb::Joaat(sc.special ? "COLOR_RPG_SPECIAL_1" : "COLOR_PURE_WHITE"); }
bool MenuOpen() { return frame > 10 && !sc.catalogue; }
void Buy() { if (frame > 10 && res.cash >= kPrice && have < 7 + sc.room) { have += Pack(); ++res.bought; ++res.buys; } }
void PlayerPays() { res.cash -= kPrice; boughtAt = frame; }
void Key(int vk) { keyboard(vk, 1, 0, FALSE, FALSE, FALSE, FALSE); keyboard(vk, 1, 0, FALSE, FALSE, TRUE, TRUE); }

void Step() {
    ++frame;
    if (late && frame >= lateAt) { have += late; res.bought += late; late = 0; }
    playerBuys = false;
    if (frame == 2) {
        Prompt(1, 3, 2, sc.catalogue ? "INPUT_GAME_MENU_ACCEPT" : "INPUT_SHOP_BUY", kShopThread);
        Prompt(4, 3, 2, "INPUT_SHOP_SELL", kShopThread);
        if (sc.catalogue && !sc.noPages) Prompt(5, 2, 2, "INPUT_GAME_MENU_TAB_RIGHT", kShopThread);
        Prompt(2, 3, 2 | 4, "INPUT_GAME_MENU_OPTION", kShopThread);
        Prompt(3, 1, 2, "INPUT_CONTEXT_X", kCampThread);        // another script's prompt
        if (sc.view) globals[1914319 + 19461 + 180] = 300;
        globals[1914319 + 3] = 40;
        globals[1914319 + 16855] = sc.shop;
        globals[1914319 + 3 + 1 + sc.shop * 446 + 415] = sc.catalogue && !sc.shelf ? 0 : 0xABCD1234;
        if (sc.catalogue) globals[kMenu + 6] = Item();
        if (sc.pricing >= 1 && sc.pricing <= 4) {
            const int first = 1914319 + 3 + 1 + sc.shop * 446 + 35 + 141 + 1;
            const auto discount = [&](int at, int kind, float factor) {
                const int entry = first + at * 7;
                globals[entry + 1] = kind; globals[entry + 6] = Float(factor);
                if (kind == 1) globals[entry + 2] = Item();
                if (kind == 2) globals[entry + 3] = bb::Joaat("CONSUMABLE");
                if (kind == 3) { globals[entry + 4] = Float(10); globals[entry + 5] = Float(at ? 40.0f : 39.0f); }
            };
            discount(0, 3, 0.5f);                                               // a range the price is not in
            discount(19, sc.pricing == 1 ? 4 : sc.pricing == 2 ? 1 : sc.pricing == 3 ? 2 : 3, 0.75f);
            if (sc.pricing == 2) discount(3, 4, 0.5f);                          // the item's own price wins over this one
        }
        globals[kMenu + 1] = sc.staleBack ? 0x4C999AAD : 0x8BD516E0;
        if (!sc.catalogue) { globals[kMenu + 9] = Item(); globals[kMenu + 10] = kEntry; }
    }
    if (frame == 20) for (int i = 0; i < sc.more; ++i) Key(sc.mouse ? VK_XBUTTON2 : 'D');
    if (frame == 30) playerBuys = true;
    if (frame == 30 + (std::max)(0, -sc.moneyLate)) Buy();
    if (frame == 30 + (std::max)(0, sc.moneyLate)) PlayerPays();
}
DWORD WINAPI Thread(void*) { scriptMain(); return 0; }
}  // namespace

API void keyboardHandlerRegister(KeyboardHandler h) { keyboard = h; }
API void keyboardHandlerUnregister(KeyboardHandler) {}
API void scriptRegister(HMODULE, void (*main)()) { scriptMain = main; }
API void scriptUnregister(HMODULE) {}
API UINT64* getGlobalPtr(int id) { return &globals[id]; }
API void nativeInit(UINT64 h) { hash = h; args.clear(); }
API void nativePush64(UINT64 v) { args.push_back(v); }
API PUINT64 nativeCall() {
    result = 0;
    auto text = [](size_t i) { return std::string(reinterpret_cast<const char*>(args[i])); };
    switch (hash) {
    case 0x0C02DABFA3B98176: result = res.cash; break;
    case 0x8E34C953364A76DD: result = static_cast<UINT32>(args[0]) == bb::Joaat("shop_horse_shop_sp"); break;
    case 0x724CB89D35B283D0: result = args[0] == kShopThread ? bb::Joaat("shop_horse_shop_sp") : bb::Joaat("player_camp"); break;
    case 0x347469FBDD1589A9: result = args[0] != 0; break;
    case 0x546E342E01DE71CF:
        if (args[0] == 300) { result = sc.view && (!zoomOffAt || frame > zoomOffAt + 1); break; }       // hidden while its control is off
        result = args[0] == 101 && !(sc.catalogue && frame >= 28 && frame < 34); break;     // gone during a purchase
    case 0x4E511D093A86AD49: result = static_cast<UINT32>(args[0]) == bb::Joaat("SHOP_MENU") && MenuOpen(); break;
    case 0x580417101DDB492F: result = (static_cast<UINT32>(args[1]) == bb::Joaat("INPUT_GAME_MENU_ACCEPT") && playerBuys) ||
        (frame == 5 && static_cast<UINT32>(args[1]) == bb::Joaat(sc.selling ? "INPUT_SHOP_SELL" : "INPUT_SHOP_BUY")); break;
    case 0x91AEF906BCA88877: break;
    case 0x1E7130793AAAAB8D: result = args[0] == kEntry; break;
    case 0xFFC566A4801F6B40:
        if (text(1) == "price") result = kPrice;
        else if (text(1) == "uiItemType") result = bb::Joaat(sc.item == 2 ? "GSUI_ACTION_CARE_HORSE" : "GSUI_INVENTORY");
        else ++res.stray;
        break;
    case 0xFE90ABBCBFDC13B2: reinterpret_cast<UINT64*>(args[1])[2] = bb::Joaat(sc.item == 1 ? "HORSE_EQUIPMENT" : sc.item == 3 || sc.item == 5 ? "PROVISION" : sc.item == 4 ? "UPGRADE" : Ammo() ? "AMMO" : "CONSUMABLE"); result = 1; break;
    case 0xA8EDE09FE07BD77F: if (args[0] != kEntry || text(1) != "locked") ++res.stray; result = sc.item == 7; break;
    case 0x1F7977C9101F807F: result = Ammo() && static_cast<UINT32>(args[0]) == Item(); break;
    case 0x096275889B8E0EE0: result = 55; break;                                // the player
    case 0x39D22031557946C1: if (!Ammo() || args[0] != 55 || static_cast<UINT32>(args[1]) != Item()) ++res.stray; result = have; break;
    case 0x7AA043F6C41D151E: result = sc.item == 8 ? 0 : 66; break;                                // the weapon of an ammunition
    case 0xDC16122C7A20C933: if (args[0] != 55 || (args[2] != 66 && static_cast<UINT32>(args[2]) != bb::Joaat(sc.item == 8 ? "WEAPON_THROWN_THROWING_KNIVES" : "WEAPON_THROWN_TOMAHAWK"))) ++res.stray; *reinterpret_cast<int*>(args[1]) = sc.noMaximum || sc.item == 8 ? 0 : 7 + sc.room; result = 1; break;
    case 0x74F7928816E4E181: {
        UINT64* cost = reinterpret_cast<UINT64*>(args[2]);
        if ((!Ammo() && !sc.catalogue) || static_cast<UINT32>(args[0]) != Item() || static_cast<UINT32>(args[1]) != bb::Joaat("COST_SHOP_DEFAULT") || cost[4] != 15 || cost[36] != 10) ++res.stray;
        cost[1] = Pack();
        cost[3] = 2;
        cost[5] = bb::Joaat("SOMETHING_ELSE"); cost[6] = 1;
        cost[7] = bb::Joaat("CURRENCY_CASH"); cost[8] = sc.pricing ? 40 : kPrice;
        result = sc.pricing != 6;
        break;
    }
    case 0x4EB37AAB79AB0C48: {                                                  // the item's own discounts
        UINT64* found = reinterpret_cast<UINT64*>(args[1]);
        if (static_cast<UINT32>(args[0]) != Item() || found[1] != 10) ++res.stray;
        if (sc.pricing == 5) { found[0] = 1; found[2] = 88; result = 1; }
        break;
    }
    case 0x5AAAF40E9B224F5E: case 0x1289D8315235856D: if (args[0] != 88) ++res.stray; result = 2; break;
    case 0xCB92EC9C004732B4: if (args[0] != 88) ++res.stray; result = bb::Joaat(args[1] == 1 ? "COST_SHOP_DEFAULT" : "COST_GOLD"); break;
    case 0x60614A0AB580A2B5: {
        UINT64* part = reinterpret_cast<UINT64*>(args[2]);
        if (args[0] != 88) ++res.stray;
        part[0] = bb::Joaat(args[1] == 1 ? "CURRENCY_CASH" : "CURRENCY_GOLD_BAR"); part[1] = Float(args[1] == 1 ? 0.25f : 0.5f);
        result = 1;
        break;
    }
    case 0x106A811C6D3035F3: {                                                  // add ammunition
        const int count = static_cast<int>(args[2]);
        if (!Ammo() || args[0] != 55 || static_cast<UINT32>(args[1]) != Item() || static_cast<UINT32>(args[3]) != bb::Joaat("ADD_REASON_PURCHASED") ||
            count < 1 || count % Pack() || have + count > 7 + sc.room) ++res.stray;
        have += count;
        res.bought += count / Pack();
        break;
    }
    case 0x780C5B9AE2819807: result = 0; break;                                 // ammunition is not in the satchel
    case 0x6452B1D357D81742: if (!Ammo() || static_cast<UINT32>(args[1]) != bb::Joaat("CHARACTER")) ++res.stray; result = 77; break;
    case 0xE80E50BEE276A54A: result = Ammo() && args[1] == 77 ? (sc.noMaximum ? 0 : 7 + sc.room) : 3; break;                                 // as in the game: not the real limit
    case 0xF4452CE83118C738: result = !Ammo(); break;
    case 0xADDD1E7C0ECF7D95: if (args[0] != 1) ++res.stray; result = 7 + sc.room; break;
    case 0x7C7E4AB748EA3B07: break;                                             // no backup inventory
    case 0x886DFD3E185C8A89:                                                    // the player's guid
        if (static_cast<UINT32>(args[2]) != bb::Joaat("CHARACTER") || static_cast<UINT32>(args[3]) != bb::Joaat("SLOTID_NONE")) ++res.stray;
        reinterpret_cast<UINT64*>(args[4])[0] = 77;
        result = 1;
        break;
    case 0xB881CA836CC4B6D4: result = *reinterpret_cast<UINT64*>(args[0]) == 77; break;
    case 0xCB5D11F9508A928D: {                                                  // add to the satchel
        const int count = static_cast<int>(args[5]);
        if (Ammo() || args[0] != 1 || *reinterpret_cast<UINT64*>(args[2]) != 77 || static_cast<UINT32>(args[3]) != Item() ||
            static_cast<UINT32>(args[4]) != bb::Joaat("SLOTID_SATCHEL") || static_cast<UINT32>(args[6]) != bb::Joaat("ADD_REASON_PURCHASED") ||
            count < 1 || have + count > 7 + sc.room) ++res.stray;
        if (sc.add == 1) { have += count; res.bought += count; }
        if (sc.add == 2) { late = count; lateAt = frame + 5; }
        result = sc.add != 0;
        break;
    }
    case 0x466BC8769CF26A7A: if (static_cast<int>(args[0]) <= 0 || static_cast<int>(args[0]) > res.cash) ++res.stray; res.cash -= static_cast<int>(args[0]); break;
    case 0xBD861AE8A5181ED7: if (static_cast<UINT32>(*reinterpret_cast<UINT64*>(args[0])) != bb::Joaat("CAREER_CASH")) ++res.stray; break;
    case 0x6A0184E904CDF25E: if (static_cast<UINT32>(*reinterpret_cast<UINT64*>(args[0])) != bb::Joaat("LIFETIME_MONEY_SPENT_IN_SHOPS")) ++res.stray; break;
    case 0xE787F05DFC977BDE: if (Ammo()) ++res.stray; result = have; break;
    case 0xDB917DA5C6835FCC: break;                                             // English
    case 0xA571D46727E2B718: result = !sc.controller; break;                    // keyboard and mouse
    case 0xFE99B66D079CF6BC: if (static_cast<UINT32>(args[1]) != bb::Joaat("INPUT_INSPECT_ZOOM")) ++res.stray; ++res.noZoom; zoomOffAt = frame; break;
    case 0x337F88E3A063995F: if (static_cast<UINT32>(args[0]) != Item()) ++res.stray; result = sc.special; break;
    case 0x430386FE9BF80B45: result = 1; break;                                 // sounds
    case 0xCE5D0FFE83939AF1: if (text(2) != "HUD_SHOP_SOUNDSET") ++res.stray; break;
    case 0x84848E1C0FC67DBB: result = 1; break;
    case 0x353FC880830B88FA: case 0x3210BCB36AF7621B: case 0x7F5858AAB5A58CCE: case 0x11E65974A982637C: break;
    case 0x7332461FC59EB7EC: result = 1; break;                                 // DOES_STREAMED_TEXTURE_DICT_EXIST
    case 0xC1BA29DF5631B0F8: asked = true; break;                               // REQUEST_STREAMED_TEXTURE_DICT
    case 0x54D6900929CCF162: result = asked && !sc.noIcons; break;              // HAS_STREAMED_TEXTURE_DICT_LOADED
    case 0xC9884ECADE94CB34: {                                                  // DRAW_SPRITE
        const std::string dict = reinterpret_cast<const char*>(args[0]), icon = reinterpret_cast<const char*>(args[1]);
        if (sc.mouse && !sc.noIcons && dict == "gamepad_icons_pc" && args.size() == 12 && (icon == "button_103_img" || icon == "button_104_img")) { ++res.icons; break; }
        if (!sc.controller || sc.noIcons || dict != "gamepad_icons_pc" || args.size() != 12 || (icon != (sc.sticks ? "button_16_img" : "button_35_img") && icon != (sc.sticks ? "button_25_img" : "button_37_img"))) ++res.stray;
        ++res.icons;
        const float last = iconX;
        std::memcpy(&iconX, &args[2], sizeof(iconX));
        iconX *= 1920;
        if (icon == (sc.sticks ? "button_25_img" : "button_37_img")) res.iconGap = iconX - last;
        break;
    }
    case 0x405224591DF02025:
        if (args[7] < 255) {                                                    // the disc: whole pixels over the button drawn last, and only once D is pressed
            float x, width;
            std::memcpy(&x, &args[0], sizeof(x));
            std::memcpy(&width, &args[2], sizeof(width));
            x = x * 1920 - iconX;
            width *= 1920;
            ++res.discs;
            res.discArea += width;
            res.discMoment += width * x;
            if (std::abs(x) + width / 2 > 18.8f || std::abs(width - std::round(width)) > 0.01f || frame < 20) ++res.wrongDiscs;
        }
        break;
    case 0x16FA5CE47F184F1E: break;                    // boxes and the text colour
    case 0xC17F69E1418CD11F:                                                   // the notice on the screen
        if (args[0] != 7) ++res.stray;
        result = sc.stubborn && res.cleared == 1 && frame > boughtAt + 2 ? 0x70005 : res.posted ? 0x70005 + res.posted : 0;
        break;
    case 0xDD1232B332CBB9E7: if (args[0] != 7) ++res.stray; ++res.cleared; break;
    case 0xB86F7CC2DC67AC60: {                                                  // the item's pictures
        UINT64* ui = reinterpret_cast<UINT64*>(args[1]);
        if (ui[2] != 5 || ui[18] != 8) ++res.stray;
        ui[3] = reinterpret_cast<UINT64>("viewer"); ui[4] = reinterpret_cast<UINT64>("ui_itemviewer"); ui[5] = bb::Joaat("INVENTORY");
        ui[6] = reinterpret_cast<UINT64>("apple"); ui[7] = reinterpret_cast<UINT64>("inventory_items"); ui[8] = bb::Joaat(Ammo() ? "AMMO_TYPES" : "INVENTORY");
        result = 1;
        break;
    }
    case 0xBCC2CFADEA1AEA6C: if (static_cast<UINT32>(args[0]) != Colour()) ++res.stray; result = reinterpret_cast<UINT64>("0x1"); break;
    case 0xB249EBCB30DD88E0: {                                                  // the notice at the right
        const UINT64* data = reinterpret_cast<UINT64*>(args[1]);
        if (data[3] != bb::Joaat("apple") || data[5] != Colour() || std::string(reinterpret_cast<const char*>(data[2])) != "inventory_items") ++res.stray;
        strncpy_s(res.notice, reinterpret_cast<const char*>(data[1]), _TRUNCATE);
        result = 0x70005 + ++res.posted;
        break;
    }
    case 0xFA925AC00EB830B9: {
        if (args[0] == 0) { if (static_cast<UINT32>(args[1]) != Item()) ++res.stray; result = reinterpret_cast<UINT64>("Item"); break; }
        if (text(1) == "COLOR_STRING") { result = args[3]; break; }
        if (text(1) == "ITEM_GET_PUMP_MULT") {
            static char several[64];
            sprintf_s(several, "%dx %s", static_cast<int>(args[3]), text(2).c_str());
            result = reinterpret_cast<UINT64>(several);
            break;
        }
        if (text(1) != "LITERAL_STRING") ++res.stray;
        static char copies[16][1024];
        static int at;
        at = (at + 1) % 16;
        strncpy_s(copies[at], reinterpret_cast<const char*>(args[2]), _TRUNCATE);
        result = reinterpret_cast<UINT64>(copies[at]);
        break;
    }
    case 0x16794E044C9EFB58: {
        const std::string styled = text(0);
        const size_t from = styled.find("~s~") + 3;
        const std::string shown = styled.substr(from, styled.find("</FONT>") - from);
        if (styled.find("$body") != std::string::npos) { if (frame > 30) strncpy_s(res.text, shown.c_str(), _TRUNCATE); }
        else if (shown.find("Amount") == 0 && frame < 30) {
            strncpy_s(res.line, shown.c_str(), _TRUNCATE);
            std::memcpy(&res.lineY, &args[2], 4);
        }
        else if (shown == "LT" || shown == "RT" || (sc.noIcons && (shown == "M4" || shown == "M5"))) ++res.letters;
        break;
    }
    default: ++res.stray;
    }
    return &result;
}
API void scriptWait(DWORD) {
    // The mod must leave every global as the scenario set it.
    if (frame) for (const auto& [id, value] : globals) if (value != (before.count(id) ? before[id] : 0)) ++res.stray;
    static ULONGLONG lastChange;
    static int lastCash;
    if (frame < 40 || res.cash != lastCash) { lastCash = res.cash; lastChange = GetTickCount64(); }
    if (GetTickCount64() - lastChange > static_cast<ULONGLONG>(sc.idleMs)) ExitThread(0);
    Step();
    before = globals;
    Sleep(5);
}
extern "C" API void FakeRun(const FakeScenario* scenario, FakeResult* out) {
    sc = *scenario;
    res = {};
    res.cash = sc.cash;
    frame = zoomOffAt = 0;
    have = 7;
    late = lateAt = boughtAt = 0;
    playerBuys = false;
    asked = false;
    globals.clear();
    before.clear();
    globals[1945188] = sc.badTable ? 3 : 49;
    HANDLE thread = CreateThread(nullptr, 0, Thread, nullptr, 0, nullptr);
    if (WaitForSingleObject(thread, 60000) != WAIT_OBJECT_0) ++res.stray;
    CloseHandle(thread);
    *out = res;
}
