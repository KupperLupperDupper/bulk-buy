// Bulk Buy: buys a chosen number of an item in one go, under Horse Provisions in the stable, at the butcher, under Items at
// the trapper and in the catalogue (ADR-006).
// The player buys the first one; the mod adds the rest to the satchel and takes the same price for each. It never writes a global
// and never presses anything for the player.
// It also writes what the shops do to BulkBuy.log.
#include "buy.h"
#include "keynames.h"
#include "lang.h"
#include "pad.h"
#include "screen.h"
#include "scripthook.h"
#include "watch.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <share.h>
#include <string>
#include <vector>

#pragma comment(lib, "version.lib")
#pragma comment(lib, "user32.lib")

namespace {

// Global_1945188 in the 1.0.1491.50 scripts: an array (count first) of 48 prompts with 18 slots each.
constexpr int kTable = 1945188, kSlots = 48, kStride = 18;
constexpr int kPriority = 0, kFlags = 1, kHandle = 3, kControl = 4, kThread = 16, kInUse = 2, kDisabled = 4;
// Global_1914319: f_3 is an array of shops with 446 slots each, f_16855 the shop in use (-1 for none), and
// f_16855.f_3 what the shop menu has selected.
constexpr int kShopData = 1914319, kShopArray = kShopData + 3, kShopStride = 446, kShelfItem = 415;
constexpr int kDiscounts = 35 + 141, kDiscountStride = 7, kMostDiscounts = 20;      // a shop's own list of discounts
constexpr int kShopInUse = kShopData + 16855, kMenu = kShopInUse + 3;
// f_19461.f_180: the prompt "View" on clothes. The game leaves it on the screen when the trapper's Items are opened after the clothes.
constexpr int kViewPrompt = kShopData + 19461 + 180;
constexpr int kStable = 9, kButcher = 10, kTrapper = 18;       // their numbers in f_16855 (seen in the game 2026-12-21 and 2026-12-23)
// What may be bought in number at the trapper, by name: holsters and gun belts there are named PROVISION too, so the type does not tell.
constexpr UINT32 kTrapperGoods[] = {bb::Joaat("CONSUMABLE_HERBIVORE_BAIT"), bb::Joaat("CONSUMABLE_PREDATOR_BAIT"), bb::Joaat("KIT_GUN_OIL"), bb::Joaat("CONSUMABLE_COVER_SCENT"),
                                     bb::Joaat("AMMO_THROWING_KNIVES"), bb::Joaat("AMMO_TOMAHAWK"), bb::Joaat("AMMO_ARROW"), bb::Joaat("AMMO_22")};
constexpr UINT32 kBack = 0x4C999AAD;                           // menu f_1 after Back, until something is chosen again
constexpr UINT32 kAccept = bb::Joaat("INPUT_GAME_MENU_ACCEPT");
constexpr int kMostLines = 20000;

std::string g_base;                  // path without extension, next to the .asi
std::atomic<int> g_steps{0};         // how far the amount keys went since the last frame: up minus down
int g_keyLess = 'A', g_keyMore = 'D';

struct Config {
    bool messages = true, playStation = false;
    float lineRight = 1863, lineY = 922;     // right edge and middle of the line now, in 1920x1080 pixels
    float listY = 922, catalogueY = 728;     // its height in the list menu (above Buy and Back) and in the catalogue, which has more hints
    bool catalogueZoom = false;              // whether a controller's trigger may still zoom in the catalogue
    int messageSize = 29;
    float messageY = 1010;
    int keySize = 17, textSize = 27;
    float keyDrop = 1, textDrop = 2;
    char keyFont[32] = "gamername";
    bb::PadChoice pad;                       // the controller buttons that change the amount
    int language = -1;                       // -1 follows the game
    int shiftStep = 10;                      // how far an amount key goes with Shift held
} g_cfg;
bb::Screen g_screen;
HWND g_window;                       // the game's window, for the mouse
int g_lang = 0;

FILE* g_log;
int g_lines;

void Log(const char* format, ...) {
    if (!g_log || g_lines >= kMostLines) return;
    ++g_lines;
    static const ULONGLONG start = GetTickCount64();
    fprintf(g_log, "[%8llu] ", GetTickCount64() - start);        // real time: the game's timer runs slow in some menus
    va_list args;
    va_start(args, format);
    vfprintf(g_log, format, args);
    va_end(args);
    fputc('\n', g_log);
    fflush(g_log);
}

// How far one press of an amount key goes: one, or shift_step with Shift held, unless Shift is an amount key itself.
// Asked from Windows, so letting go of Shift is never missed.
int Step() {
    const bool shift = g_keyLess != VK_SHIFT && g_keyMore != VK_SHIFT && (GetAsyncKeyState(VK_SHIFT) & 0x8000);
    return shift ? g_cfg.shiftStep : 1;
}

int Int(const char* key, int fallback) {
    return static_cast<int>(GetPrivateProfileIntA("General", key, fallback, (g_base + ".ini").c_str()));
}

// Read again twice a second while the line is shown, so the looks can be changed without a restart.
void LoadConfig() {
    g_keyLess = keynames::Usable(Int("less_key", 'A'), 'A');
    g_keyMore = keynames::Usable(Int("more_key", 'D'), 'D');
    g_cfg.shiftStep = std::clamp(Int("shift_step", 10), 1, 10000);
    char less[16], more[16];
    const std::string ini = g_base + ".ini";
    GetPrivateProfileStringA("General", "pad_less", "LT", less, sizeof(less), ini.c_str());
    GetPrivateProfileStringA("General", "pad_more", "RT", more, sizeof(more), ini.c_str());
    g_cfg.pad = bb::ChoosePad(less, more, "B");
    g_cfg.listY = static_cast<float>(Int("line_y", 922));
    g_cfg.catalogueY = static_cast<float>(Int("catalogue_line_y", 728));
    g_cfg.catalogueZoom = Int("catalogue_pad_zoom", 0) != 0;
    g_cfg.messages = Int("messages", 1) != 0;
    g_cfg.playStation = Int("pad_buttons", 0) == 1;
    g_cfg.lineRight = static_cast<float>(Int("line_right", 1863));
    g_screen.edges = Int("hints_at_edge", 1) != 0;
    char code[16];
    GetPrivateProfileStringA("General", "language", "auto", code, sizeof(code), (g_base + ".ini").c_str());
    g_cfg.language = bb::LanguageFromCode(code);
}

std::string GameVersion() {
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    DWORD ignored, size = GetFileVersionInfoSizeA(path, &ignored);
    std::vector<char> data(size);
    VS_FIXEDFILEINFO* info = nullptr;
    UINT length = 0;
    if (!size || !GetFileVersionInfoA(path, 0, size, data.data()) ||
        !VerQueryValueA(data.data(), "\\", reinterpret_cast<void**>(&info), &length) || !info) return "unknown";
    char out[64];
    snprintf(out, sizeof(out), "%u.%u.%u.%u", HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
             HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS));
    return out;
}

// Natives that only read
int CashNow() { return Invoke<int>(0x0C02DABFA3B98176); }
bool ScriptRuns(UINT32 hash) { return Invoke<int>(0x8E34C953364A76DD, hash) > 0; }
UINT32 ThreadScript(int thread) { return Invoke<UINT32>(0x724CB89D35B283D0, thread); }
bool PromptValid(int prompt) { return Invoke<int>(0x347469FBDD1589A9, prompt) != 0; }
bool PromptActive(int prompt) { return Invoke<int>(0x546E342E01DE71CF, prompt) != 0; }
bool AppRuns(UINT32 app) { return Invoke<int>(0x4E511D093A86AD49, app) != 0; }
bool JustPressed(UINT32 control) {      // also when the script has turned the control off for the player
    return Invoke<int>(0x580417101DDB492F, 2, control) != 0 || Invoke<int>(0x91AEF906BCA88877, 2, control) != 0;
}

int Global(int id) {
    const UINT64* p = getGlobalPtr(id);
    return p ? static_cast<int>(*p) : 0;
}

const char* Tr(bb::Msg msg) { return bb::Tr(g_lang, msg); }
int Language() {
    if (g_cfg.language >= 0) return g_cfg.language;
    const int game = Invoke<int>(0xDB917DA5C6835FCC);                         // GET_CURRENT_LANGUAGE
    return game >= 0 && game < bb::kLanguages ? game : 0;
}

#include "ui.h"

// The player's inventory: how many of an item, how many fit, and adding more the way the shop scripts do.
namespace satchel {
int Id() { return Invoke<int>(0x7C7E4AB748EA3B07) ? 5 : 1; }                                     // _INVENTORY_IS_USING_BACKUP_INVENTORY
int Count(int item) { return Invoke<int>(0xE787F05DFC977BDE, Id(), item, false); }
// The number behind "Carrying 27 of 99": it follows the player's satchel, except for items without such a limit.
int Most(int item) {
    if (Invoke<int>(0xF4452CE83118C738, item, bb::Joaat("DEFAULT"))) return Invoke<int>(0xADDD1E7C0ECF7D95, Id(), item);   // _GET_ITEM_ROLE_MAX_LEVEL_COUNT
    return Invoke<int>(0xE80E50BEE276A54A, item, bb::Joaat("SLOTID_SATCHEL"));                   // _GET_ITEM_SLOT_MAX_COUNT
}
// Ammunition, thrown weapons too, is on the player and not in the satchel. The same natives as in shop_trapper.
bool IsAmmo(int item) { return Invoke<int>(0x1F7977C9101F807F, item) != 0; }                     // _IS_AMMO_VALID
int Player() { return Invoke<int>(0x096275889B8E0EE0); }                                         // PLAYER_PED_ID
int AmmoCount(int item) { return Invoke<int>(0x39D22031557946C1, Player(), item); }              // GET_PED_AMMO_BY_TYPE
int MostFor(UINT32 weapon) {
    UINT64 most[2] = {};
    if (weapon) Invoke<int>(0xDC16122C7A20C933, Player(), &most[0], weapon);                     // GET_MAX_AMMO
    return static_cast<int>(most[0]);
}
// The number behind "Carrying 6 of 8" for ammunition, as shop_trapper finds it, and what the weapon takes. The game knows no weapon
// for a throwing knife (seen 2026-12-23), so the script's own list is used for thrown ones. The lowest that can be true counts.
int AmmoMost(int item, int have) {
    int shown;
    if (Invoke<int>(0xF4452CE83118C738, item, bb::Joaat("DEFAULT"))) {
        shown = Invoke<int>(0xADDD1E7C0ECF7D95, Id(), item);
    } else {
        const UINT32 satchel = bb::Joaat("SLOTID_SATCHEL");
        const UINT32 slot = Invoke<int>(0x780C5B9AE2819807, item, satchel) ? satchel             // _INVENTORY_FITS_SLOT_ID
                                                                           : Invoke<UINT32>(0x6452B1D357D81742, item, bb::Joaat("CHARACTER"));  // _GET_DEFAULT_ITEM_SLOT_INFO
        shown = Invoke<int>(0xE80E50BEE276A54A, item, slot);
    }
    const UINT32 ammo = static_cast<UINT32>(item);
    const UINT32 thrown = ammo == bb::Joaat("AMMO_THROWING_KNIVES") ? bb::Joaat("WEAPON_THROWN_THROWING_KNIVES")
                        : ammo == bb::Joaat("AMMO_TOMAHAWK") ? bb::Joaat("WEAPON_THROWN_TOMAHAWK") : 0;
    const int byGame = MostFor(Invoke<UINT32>(0x7AA043F6C41D151E, item)), byName = MostFor(thrown);                        // _GET_WEAPON_TYPE_FROM_AMMO_TYPE
    int most = 0;
    for (const int value : {shown, byGame, byName})
        if (value > 0 && value >= have && (!most || value < most)) most = value;
    static bb::Changed<std::array<int, 5>> changed;
    if (changed({item, have, shown, byGame, byName})) Log("ammunition %08X: have %d, shown most %d, weapon most %d, thrown most %d", item, have, shown, byGame, byName);
    return most;
}
// How many one purchase gives: 5 arrows, 60 cartridges. 0 when it cannot be read.
int Pack(int item) {
    UINT64 cost[64] = {};
    cost[4] = 15;
    cost[36] = 10;
    if (!Invoke<int>(0x74F7928816E4E181, item, bb::Joaat("COST_SHOP_DEFAULT"), &cost[0])) return 0;                        // _ITEMDATABASE_FILLOUT_ACQUIRE_COST
    return static_cast<int>(cost[1]);
}
int Have(int item, bool ammo) { return ammo ? AmmoCount(item) : Count(item); }
bool Add(int item, int count) {
    UINT64 none[8] = {}, owner[8] = {}, added[8] = {};
    Invoke<int>(0x886DFD3E185C8A89, Id(), &none[0], bb::Joaat("CHARACTER"), bb::Joaat("SLOTID_NONE"), &owner[0]);          // INVENTORY_GET_GUID_FROM_ITEMID
    if (!Invoke<int>(0xB881CA836CC4B6D4, &owner[0])) return false;                               // _INVENTORY_IS_GUID_VALID
    return Invoke<int>(0xCB5D11F9508A928D, Id(), &added[0], &owner[0], item, bb::Joaat("SLOTID_SATCHEL"), count,
                       bb::Joaat("ADD_REASON_PURCHASED")) != 0;                                  // _INVENTORY_ADD_ITEM_WITH_GUID
}
}  // namespace satchel

// What the catalogue asks for an item, worked out as shop_general does it, since the catalogue does not give a number.
namespace price {
float Decimal(UINT64 slot) { return std::bit_cast<float>(static_cast<UINT32>(slot)); }

// The part of the price that is left after the item's own discounts (func_1896).
float ItemFactor(int item, UINT32 currency) {
    float left = 1;
    UINT64 found[32] = {};
    found[1] = 10;
    if (!Invoke<int>(0x4EB37AAB79AB0C48, item, &found[0])) return left;                          // _ITEMDATABASE_GET_ITEM_PRICE_MODIFIERS
    for (int i = 0; i < (std::min)(static_cast<int>(found[0]), 10); ++i) {
        const int id = static_cast<int>(found[2 + i]);
        const int prices = Invoke<int>(0x5AAAF40E9B224F5E, id), parts = Invoke<int>(0x1289D8315235856D, id);      // _GET_NUMBER_OF_MODIFIED_PRICES, _GET_NUMBER_OF_MODIFIERS
        for (int p = 0; p < prices && p < 32; ++p) {
            if (Invoke<UINT32>(0xCB92EC9C004732B4, id, p) != bb::Joaat("COST_SHOP_DEFAULT")) continue;            // _ITEMDATABASE_GET_MODIFIED_PRICE
            for (int m = 0; m < parts && m < 32; ++m) {
                UINT64 part[8] = {};
                if (Invoke<int>(0x60614A0AB580A2B5, id, m, &part[0]) && static_cast<UINT32>(part[0]) == currency) left -= Decimal(part[1]);   // _ITEMDATABASE_FILLOUT_MODIFIER
            }
        }
    }
    return left;
}

// The part that is left after the shop's discounts (func_1255): for one item, a type, a range of prices or everything.
float ShopFactor(int shop, int item, UINT32 type, int cents) {
    const int shops = Global(kShopArray);
    if (shop < 0 || shop >= shops || shops >= 100) return 1;
    const int list = kShopArray + 1 + shop * kShopStride + kDiscounts;
    const auto decimal = [](int id) { return Decimal(static_cast<UINT32>(Global(id))); };
    float left = 1;
    for (int i = 0; i < kMostDiscounts; ++i) {
        const int entry = list + 1 + i * kDiscountStride;
        const float most = decimal(entry + 5);
        switch (Global(entry + 1)) {
        case 1: if (Global(entry + 2) == item) return decimal(entry + 6); break;
        case 2: if (static_cast<UINT32>(Global(entry + 3)) == type) left *= decimal(entry + 6); break;
        case 3: if (cents >= decimal(entry + 4) && (most <= 0 || cents <= most)) left *= decimal(entry + 6); break;
        case 4: left *= decimal(entry + 6); break;
        }
    }
    return left;
}

// In cents, or 0 when it cannot be read.
int Catalogue(int item, UINT32 type) {
    UINT64 cost[64] = {};
    cost[4] = 15;
    cost[36] = 10;
    if (!Invoke<int>(0x74F7928816E4E181, item, bb::Joaat("COST_SHOP_DEFAULT"), &cost[0])) return 0;                        // _ITEMDATABASE_FILLOUT_ACQUIRE_COST
    const UINT32 cash = bb::Joaat("CURRENCY_CASH");
    for (int i = 0; i < (std::min)(static_cast<int>(cost[3]), 15); ++i) {
        if (static_cast<UINT32>(cost[5 + i * 2]) != cash) continue;
        int cents = static_cast<int>(cost[6 + i * 2]);
        const float own = ItemFactor(item, cash);
        if (own != 1) cents = static_cast<int>(std::floor(cents * own));
        return (std::max)(0, static_cast<int>(std::lround(cents * ShopFactor(Global(kShopInUse), item, type, cents))));
    }
    return 0;
}
}  // namespace price

// Takes the money, and keeps the game's two totals the shop scripts keep.
void Pay(int cents) {
    Invoke<void>(0x466BC8769CF26A7A, cents);                                                     // _MONEY_DECREMENT_CASH_BALANCE
    UINT64 career[2] = {bb::Joaat("CAREER_CASH")}, spent[2] = {bb::Joaat("LIFETIME_MONEY_SPENT_IN_SHOPS")};
    Invoke<int>(0xBD861AE8A5181ED7, &career[0], cents);                                          // _STAT_ID_DECREMENT_INT
    Invoke<int>(0x6A0184E904CDF25E, &spent[0], cents);                                           // _STAT_ID_INCREMENT_INT
}

// Buys the rest after the player's own purchase, in one go. Pays only for what arrived. Returns how many purchases it made,
// or 0 when the game refused and nothing has changed.
int BuyRest(int rest, int gain, int price, int item) {
    const bool ammo = satchel::IsAmmo(item);
    const int before = satchel::Have(item, ammo);
    if (ammo) {
        Invoke<void>(0x106A811C6D3035F3, satchel::Player(), item, rest * gain, bb::Joaat("ADD_REASON_PURCHASED"));         // _ADD_AMMO_TO_PED_BY_TYPE
    } else if (!satchel::Add(item, rest * gain)) {
        Log("the game refused %d more", rest);
        return 0;
    }
    int arrived = satchel::Have(item, ammo) - before;
    for (int i = 0; i < 60 && arrived <= 0; ++i) {
        scriptWait(0);
        arrived = satchel::Have(item, ammo) - before;
    }
    const int made = (std::max)(0, (std::min)(rest, arrived / gain));
    if (made) Pay(made * price);
    Log("one purchase of %d more: %d arrived, paid %d", rest, arrived, made * price);
    return made;
}

// The game's own notice at the right, "Apple", has just been posted for the player's purchase of one. This puts the notice the
// game shows for several, "5x Apple", in its place, built the way the shop scripts build it.
class Notice {
public:
    // At once, before the game has drawn its own.
    void Bought(int item, int count) {
        item_ = item;
        count_ = count;
        frames_ = 0;
        again_ = false;
        Replace();
    }

    // If the game's notice shows all the same, it is replaced once more.
    void Update() {
        if (!count_) return;
        const int now = Current();
        if (now && now != posted_ && !again_) {
            again_ = true;
            Log("another notice %08X is shown, replaced once more", now);
            Replace();
        } else if (++frames_ >= 15) {
            Log("notice %08X for %d, shown now: %08X", posted_, count_, now);
            count_ = 0;
        }
    }

private:
    static constexpr int kChannel = 7;                               // the notices at the right; the id of one is 7 << 16 and a number

    static int Current() { return Invoke<int>(0xC17F69E1418CD11F, kChannel); }                   // UI_FEED_GET_CURRENT_MESSAGE
    void Replace() {
        Invoke<void>(0xDD1232B332CBB9E7, kChannel, true, false);                                 // UI_FEED_CLEAR_CHANNEL
        posted_ = Post();
    }
    static constexpr UINT64 kVarString = 0xFA925AC00EB830B9;

    int Post() const {
        // The item's picture for the inventory: entries of name, dictionary and kind.
        UINT64 ui[128] = {};
        ui[2] = 5;
        ui[18] = 8;
        const char *picture = "_PLACEHOLDER", *dictionary = "inventory_items";
        const UINT32 kind = satchel::IsAmmo(item_) ? bb::Joaat("AMMO_TYPES") : bb::Joaat("INVENTORY");
        if (Invoke<int>(0xB86F7CC2DC67AC60, item_, &ui[0])) {                                    // _ITEMDATABASE_FILLOUT_UI_DATA
            for (int i = 0; i < 5; ++i) {
                const char* name = reinterpret_cast<const char*>(ui[3 + i * 3]);
                const char* from = reinterpret_cast<const char*>(ui[4 + i * 3]);
                if (!name || !*name || !from || !*from || static_cast<UINT32>(ui[5 + i * 3]) != kind) continue;
                if (bb::Joaat(from) == bb::Joaat("UI_ITEMVIEWER")) continue;
                picture = name;
                dictionary = from;
                break;
            }
        }
        // Yellow for the items the game calls overpowered, white for the rest, as the shop scripts do.
        const UINT32 colour = Invoke<int>(0x337F88E3A063995F, item_) ? bb::Joaat("COLOR_RPG_SPECIAL_1") : bb::Joaat("COLOR_PURE_WHITE");   // _ITEMDATABASE_IS_OVERPOWERED_ITEM
        const char* name = Invoke<const char*>(kVarString, 0, item_);
        const char* text = Invoke<const char*>(kVarString, 10, "ITEM_GET_PUMP_MULT", name, count_);
        text = Invoke<const char*>(kVarString, 42, "COLOR_STRING", Invoke<const char*>(0xBCC2CFADEA1AEA6C, colour), text);
        UINT64 setup[16] = {450}, data[16] = {};
        const char *sounds = "Transaction_Feed_Sounds", *sound = "Transaction_Positive";
        std::memcpy(&setup[1], &sounds, 8);
        std::memcpy(&setup[2], &sound, 8);
        std::memcpy(&data[1], &text, 8);
        std::memcpy(&data[2], &dictionary, 8);
        data[3] = bb::Joaat(picture);
        data[5] = colour;
        return Invoke<int>(0xB249EBCB30DD88E0, &setup[0], &data[0], true);                       // _UI_FEED_POST_SAMPLE_TOAST_RIGHT
    }

    int item_ = 0, count_ = 0, frames_ = 0, posted_ = 0;
    bool again_ = false;
};

// What is selected under Horse Provisions, at the butcher, at the trapper or in the catalogue, or item 0 when it is something else.
class Provisions {
public:
    // opened is the prompt that opened the menu: the lists for selling must be left alone.
    void Opened(UINT32 opened) { opened_ = opened; event_ = static_cast<UINT32>(Global(kMenu + 1)); left_ = false; }

    bb::View Read(int cash) {
        bb::View v;
        v.cash = cash;
        const int shop = Global(kShopInUse);
        const bool buying = opened_ == bb::Joaat("INPUT_SHOP_BUY"), butcher = shop == kButcher && buying, trapper = shop == kTrapper && buying;
        // Back is the last event long after it was pressed, also in the next shop, so only a new one counts.
        const UINT32 event = static_cast<UINT32>(Global(kMenu + 1));
        if (event != event_) { event_ = event; left_ = event == kBack; }
        if ((shop != kStable && !butcher && !trapper) || left_) return v;
        const int item = Global(kMenu + 9), entry = Global(kMenu + 10);
        if (!item || !entry || !Invoke<int>(0x1E7130793AAAAB8D, entry)) return v;                // DATABINDING_IS_ENTRY_VALID
        if (!(trapper ? TrapperGoods(item) : Wanted(item, butcher))) return v;
        const UINT32 kind = Invoke<UINT32>(0xFFC566A4801F6B40, entry, "uiItemType");             // _READ_DATA_INT_FROM_PARENT
        if (kind == bb::Joaat("GSUI_ACTION_CARE_HORSE")) return v;                               // a service, not goods
        if (trapper && Invoke<int>(0xA8EDE09FE07BD77F, entry, "locked")) return v;               // the tomahawk, until the game offers it
        v.price = Invoke<int>(0xFFC566A4801F6B40, entry, "price");
        if (v.price <= 0) return v;
        Fill(v, item, kind);
        return v;
    }

    // The catalogue: open says whether its Buy is on the screen. It goes away for a moment during a purchase, so the item is
    // kept a little longer. The price is worked out, so it only limits the amount; what is paid follows the player's own purchase.
    bb::View ReadCatalogue(int cash, bool open, ULONGLONG now) {
        bb::View v;
        v.cash = cash;
        const int item = Global(kMenu + 6);
        if (open) { seen_ = item; until_ = now + 1000; }
        if (!item || item != seen_ || now >= until_ || !Wanted(item, true)) return v;
        v.shown = open;
        v.expected = price::Catalogue(item, Type(item));
        Fill(v, item, 0);
        return v;
    }

private:
    void Fill(bb::View& v, int item, UINT32 kind) {
        const bool ammo = satchel::IsAmmo(item);
        const int have = satchel::Have(item, ammo), most = ammo ? satchel::AmmoMost(item, have) : satchel::Most(item);
        if (ammo) {
            v.pack = satchel::Pack(item);
            if (most <= 0 || v.pack < 1 || v.pack > 1000) {                                      // never guess how much ammunition fits
                if (skipped_(item)) Log("ammunition %08X: most %d, pack %d, left alone", item, most, v.pack);
                return;
            }
        }
        v.item = item;
        v.have = have;
        if (most > 0 && have >= 0 && have <= most) v.room = most - have;
        const int price = v.price ? v.price : v.expected;
        if (changed_({item, price, have, most}))
            Log("item %08X, kind %08X: price %d for %d, have %d of %d", item, kind, price, v.pack, have, most);
    }
    bool TrapperGoods(int item) {
        if (std::find(std::begin(kTrapperGoods), std::end(kTrapperGoods), static_cast<UINT32>(item)) != std::end(kTrapperGoods)) return true;
        if (skipped_(item)) Log("item %08X is of type %08X, left alone at the trapper", item, Type(item));
        return false;
    }
    bool Wanted(int item, bool provisions) {
        const UINT32 type = Type(item);
        if (type == bb::Joaat("CONSUMABLE") || (provisions && type == bb::Joaat("PROVISION"))) return true;
        if (skipped_(item)) Log("item %08X is of type %08X, left alone", item, type);
        return false;
    }
    UINT32 Type(int item) {
        const auto known = types_.find(item);
        if (known != types_.end()) return known->second;
        UINT64 info[64] = {};
        const bool ok = Invoke<int>(0xFE90ABBCBFDC13B2, item, &info[0]) != 0;                    // ITEMDATABASE_FILLOUT_ITEM_INFO
        return types_[item] = ok ? static_cast<UINT32>(info[2]) : 0;
    }
    std::map<int, UINT32> types_;
    bb::Changed<std::array<int, 4>> changed_;
    bb::Changed<int> skipped_;
    UINT32 opened_ = 0, event_ = 0;
    bool left_ = false;
    int seen_ = 0;
    ULONGLONG until_ = 0;
};

std::vector<bb::Prompt> ReadPrompts() {
    std::vector<bb::Prompt> prompts;
    for (int i = 0; i < kSlots; ++i) {
        const int entry = kTable + 1 + i * kStride, flags = Global(entry + kFlags), handle = Global(entry + kHandle);
        if (!(flags & kInUse) || !PromptValid(handle)) continue;
        prompts.push_back({ThreadScript(Global(entry + kThread)), static_cast<UINT32>(Global(entry + kControl)),
                           Global(entry + kPriority), !(flags & kDisabled), PromptActive(handle)});
    }
    return prompts;
}

int ShelfItem(int shop) {
    const int shops = Global(kShopArray);
    return shop >= 0 && shop < shops && shops < 100 ? Global(kShopArray + 1 + shop * kShopStride + kShelfItem) : 0;
}

void ScriptMain() {
    g_log = _fsopen((g_base + ".log").c_str(), "w", _SH_DENYWR);     // readable while the game runs
    const std::string version = GameVersion();
    LoadConfig();
    Log("Bulk Buy 0.7.3, game %s, amount keys %d and %d, controller %s and %s", version.c_str(), g_keyLess, g_keyMore,
        bb::kPadButtons[g_cfg.pad.less].name, bb::kPadButtons[g_cfg.pad.more].name);
    if (GetPrivateProfileIntA("General", "check_version", 1, (g_base + ".ini").c_str()) && version != "1.0.1491.50") {
        Log("OFF: built for 1.0.1491.50. The places it reads may have moved.");
        while (true) scriptWait(1000);      // a script's main must never return to ScriptHook
    }
    const int header = Global(kTable);
    if (header < kSlots || header > kSlots + 2) {       // filled in when the save loads, so this only informs
        Log("prompt table header %d at the start", header);
    }

    bb::Changed<std::string> scriptsChanged, promptsChanged;
    bb::Changed<std::array<int, 8>> menuChanged;
    bb::Changed<bool> tableChanged, appChanged;
    bb::Cash cash;
    std::string scripts;
    ULONGLONG nextCheck = 0;
    bool tableOk = false;

    Provisions provisions;
    Messages messages;
    Notice notice;
    Pad pad;
    keys::Sounds sounds;
    keys::MouseButton mouseLess, mouseMore;
    bb::View last;                              // the frame before
    int amount = 1, pressKey = 0;               // the amount key last pressed, shown pressed until pressUntil
    ULONGLONG pressUntil = 0;
    ULONGLONG cameAt = 0, paidAt = 0;           // when goods last came before their money, and when money last went
    int cameFrom = 0;                           // how many the player had before those goods
    bb::Changed<bool> viewChanged;
    UINT32 opener = 0;                          // the Buy or Sell prompt last pressed

    while (true) {
        scriptWait(0);
        const ULONGLONG now = GetTickCount64();
        if (now >= nextCheck) {
            nextCheck = now + 500;
            scripts.clear();
            for (const char* shop : bb::kShops) if (ScriptRuns(bb::Joaat(shop))) scripts += std::string(scripts.empty() ? "" : ", ") + shop;
            if (scriptsChanged(scripts)) Log("shop scripts: %s", scripts.empty() ? "none" : scripts.c_str());
            if (last.item) LoadConfig();
            if (!scripts.empty()) { ReadScreen(); g_lang = Language(); }
            const int count = Global(kTable);
            tableOk = count >= kSlots && count <= kSlots + 2;
            if (tableChanged(tableOk)) Log("prompt table header %d: %s", count, tableOk ? "ok" : "unexpected, prompts are not read");
        }

        const bool menu = AppRuns(bb::Joaat("SHOP_MENU"));
        if (appChanged(menu)) {
            Log("list menu %s", menu ? "open" : "closed");
            if (menu) provisions.Opened(opener);
        }

        const std::vector<bb::Prompt> all = tableOk ? ReadPrompts() : std::vector<bb::Prompt>{};
        std::vector<bb::Prompt> prompts;
        std::copy_if(all.begin(), all.end(), std::back_inserter(prompts), [](const bb::Prompt& p) { return bb::IsShop(p.script); });
        const std::string shown = bb::Describe(prompts);
        if (promptsChanged(shown)) Log("prompts: %s", shown.c_str());

        // In a shop: the item on the shelf, and what the list menu has selected.
        if (!scripts.empty()) {
            const int shop = Global(kShopInUse);
            const std::array<int, 8> state{shop, ShelfItem(shop), Global(kMenu + 1), Global(kMenu + 7), Global(kMenu + 8), Global(kMenu + 9), Global(kMenu + 10), Global(kMenu + 6)};
            if (menuChanged(state))
                Log("shop %d, shelf item %08X, menu f1 %08X f7 %08X f8 %08X f9 %08X f10 %d f6 %08X", state[0], state[1], state[2], state[3], state[4], state[5], state[6], state[7]);
        }

        // Presses the player makes on Buy or another hint of the shop.
        std::vector<UINT32> controls;
        if (menu) controls.push_back(kAccept);
        for (const bb::Prompt& p : prompts)
            if (std::find(controls.begin(), controls.end(), p.control) == controls.end()) controls.push_back(p.control);
        for (const UINT32 control : controls) {
            if (!JustPressed(control)) continue;
            cash.Pressed(now);
            if (control == bb::Joaat("INPUT_SHOP_BUY") || control == bb::Joaat("INPUT_SHOP_SELL")) opener = control;
            Log("pressed %s", bb::ControlName(control).c_str());
        }

        const int money = CashNow();
        if (const auto change = cash.Update(money, now)) {
            Log("cash %d -> %d cents (%+d), %d ms after a press", change->before, change->after, change->after - change->before, change->sincePress);
            // Bought somewhere unknown, for example from the catalogue in camp: tell whose prompts are up.
            if (scripts.empty()) Log("no shop script; all prompts: %s", bb::Describe(all).c_str());
        }

        // Buying several.
        const int real = static_cast<int>(now & 0x3FFFFFFF);
        int steps = g_steps.exchange(0);
        // The catalogue shows its Buy as Accept in the prompt table. An item from the shelf does too, but is known by its global.
        // Only the catalogue has prompts for turning pages, so an item it had selected cannot show up in another shop.
        const auto any = [&](auto test) { return std::any_of(prompts.begin(), prompts.end(), test); };
        const bool catalogue = !menu && !scripts.empty() && !ShelfItem(Global(kShopInUse)) &&
            any([](const bb::Prompt& p) { return p.control == kAccept && p.enabled && p.active; }) &&
            any([](const bb::Prompt& p) { return p.control == bb::Joaat("INPUT_GAME_MENU_TAB_RIGHT"); });
        bb::View view = menu ? provisions.Read(money) : provisions.ReadCatalogue(money, catalogue, now);
        g_cfg.lineY = menu ? g_cfg.listY : g_cfg.catalogueY;
        const int viewPrompt = menu ? Global(kViewPrompt) : 0;
        const bool viewThere = viewPrompt && PromptValid(viewPrompt), viewShown = viewThere && PromptActive(viewPrompt);
        if (viewChanged(viewShown) && viewShown) Log("the game's View is on the screen, above Buy");
        if (!scripts.empty()) notice.Update();
        if (view.item) {
            if (view.item != last.item) cameAt = 0;
            else if (view.have > last.have && now - paidAt > 500) { cameFrom = last.have; cameAt = now; }        // goods right after a payment belong to it
            const bool usingPad = Pad::InUse();
            const bb::PadInput input = pad.Read(usingPad, real);
            // View is on RT too. When RT changes the amount, neither may react, and the line takes the place of the hint the game hides.
            if (usingPad && (!menu || viewThere) && view.shown && !g_cfg.catalogueZoom && g_cfg.pad.Uses(bb::kRT)) {
                for (const int group : {0, 2}) Invoke<void>(0xFE99B66D079CF6BC, group, bb::Joaat("INPUT_INSPECT_ZOOM"), false);     // DISABLE_CONTROL_ACTION
                if (!menu) g_cfg.lineY += keys::kRow;
            } else if (viewShown) {
                g_cfg.lineY -= keys::kRow;                              // View stands where the line would, so the line goes above it
            }
            steps += input.steps + (mouseMore.Presses(g_keyMore) - mouseLess.Presses(g_keyLess)) * Step();
            if (view.item != last.item) amount = 1;                     // an amount is only meant for the item it was set on
            if (!usingPad) {
                steps += keys::Clicked() * Step();                      // a click on A or D counts as the key
                if (keys::Hovered()) Invoke<void>(0x7F5858AAB5A58CCE, 11);       // SET_MOUSE_CURSOR_STYLE: the pointing hand
            }
            const int price = bb::JustBought(last, view), before = amount;
            const int from = cameAt && now - cameAt < 500 ? cameFrom : last.have;
            if (price) { cameAt = 0; paidAt = now; }                    // the next purchase starts afresh
            if (amount > 1 && price) {
                if (view.expected && price != view.expected) Log("the catalogue took %d, not the expected %d", price, view.expected);
                // The goods can come some frames before the money goes, or after.
                const bool ammo = satchel::IsAmmo(view.item);
                for (int i = 0; i < 60 && view.have <= from; ++i) {
                    scriptWait(0);
                    const int have = satchel::Have(view.item, ammo);
                    if (view.room >= 0) view.room -= have - view.have;
                    view.have = have;
                }
                const int gain = view.have - from, rest = bb::Rest(amount, gain, price, view);
                Log("the player bought one and got %d; %d wanted, %d more to buy", gain, amount, rest);
                const int made = rest ? BuyRest(rest, gain, price, view.item) : 0;
                if (made) {
                    messages.Show(bb::Format(Tr(bb::Msg::Bought), made + 1, amount), real, 3000);
                    notice.Bought(view.item, (made + 1) * gain);
                } else {
                    messages.Show(Tr(gain > 0 && !rest ? bb::Msg::NoMore : bb::Msg::NoReaction), real, 3000);
                }
                amount = 1;                                             // the next purchase is a single one again
            } else {
                const int most = bb::Most(view);
                if (steps > 0 && amount >= most) messages.Show(Tr(bb::Msg::NoMore), real, 3000);
                amount = std::clamp(amount + steps, 1, most);
                if (steps) { pressKey = steps > 0 ? 1 : -1; pressUntil = now + 50; }
                if (steps && amount != before) sounds.Play(amount > before ? "NAV_RIGHT" : "NAV_LEFT");
            }
            if (view.shown) {
                const int holding = usingPad ? input.holding : keys::Holding();
                keys::DrawAmount(amount, usingPad, holding ? holding : now < pressUntil ? pressKey : 0);
            }
        } else {
            amount = 1;
        }
        messages.Update(real);
        last = view;
    }
}

void OnKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUp) {
    if (isUp) return;       // repeats while the key is held count too, so a large number is quick to set
    if (static_cast<int>(key) == g_keyMore) g_steps += Step();
    else if (static_cast<int>(key) == g_keyLess) g_steps -= Step();
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        char path[MAX_PATH];
        GetModuleFileNameA(module, path, MAX_PATH);
        g_base = path;
        g_base.resize(g_base.find_last_of('.'));
        DisableThreadLibraryCalls(module);
        scriptRegister(module, ScriptMain);
        keyboardHandlerRegister(OnKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKey);
        scriptUnregister(module);
    }
    return TRUE;
}
