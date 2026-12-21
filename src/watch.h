// Pure logic for the log: names, and what changed since last time. Knows nothing about the game.
#pragma once
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace bb {

// The game's hash for script, control and app names.
constexpr uint32_t Joaat(const char* text) {
    uint32_t h = 0;
    for (; *text; ++text) {
        const char c = *text >= 'A' && *text <= 'Z' ? static_cast<char>(*text + 32) : *text;
        h += static_cast<uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// Every shop script of 1.0.1491.50 that can run in story mode.
inline constexpr const char* kShops[] = {
    "shop_bait", "shop_barber", "shop_butcher", "shop_doctor", "shop_dynamic", "shop_fence", "shop_general", "shop_gunsmith",
    "shop_horse_shop", "shop_horse_shop_sp", "shop_hotel", "shop_market", "shop_newspaper_boy", "shop_pearson", "shop_photo_studio",
    "shop_post_office", "shop_tailor", "shop_train_station", "shop_trapper"};

inline constexpr const char* kControls[] = {
    "INPUT_GAME_MENU_ACCEPT", "INPUT_GAME_MENU_CANCEL", "INPUT_GAME_MENU_OPTION", "INPUT_GAME_MENU_EXTRA_OPTION",
    "INPUT_GAME_MENU_TAB_LEFT", "INPUT_GAME_MENU_TAB_RIGHT", "INPUT_GAME_MENU_LEFT", "INPUT_GAME_MENU_RIGHT", "INPUT_GAME_MENU_UP",
    "INPUT_GAME_MENU_DOWN", "INPUT_INSPECT_ZOOM", "INPUT_SHOP_BUY", "INPUT_SHOP_SELL", "INPUT_SHOP_SPECIAL", "INPUT_SHOP_BOUNTY",
    "INPUT_CONTEXT_X", "INPUT_CONTEXT_Y", "INPUT_CONTEXT_A", "INPUT_CONTEXT_B", "INPUT_FRONTEND_RT", "INPUT_INTERACT_LOCKON_POS",
    "INPUT_INTERACT_LOCKON_NEG", "INPUT_LOOT", "INPUT_LOOT2", "INPUT_LOOT3"};

template <typename Names> std::string NameOf(uint32_t hash, const Names& names) {
    for (const char* name : names) if (Joaat(name) == hash) return name;
    char text[12];
    snprintf(text, sizeof(text), "%08X", hash);
    return text;
}
inline std::string ShopName(uint32_t hash) { return NameOf(hash, kShops); }
inline std::string ControlName(uint32_t hash) { return NameOf(hash, kControls); }
inline bool IsShop(uint32_t script) {
    for (const char* name : kShops) if (Joaat(name) == script) return true;
    return false;
}

struct Prompt {
    uint32_t script, control;
    int priority;
    bool enabled, active;
};
inline std::string Describe(const std::vector<Prompt>& prompts) {
    if (prompts.empty()) return "none";
    std::string text;
    for (const Prompt& p : prompts) {
        if (!text.empty()) text += ", ";
        text += ShopName(p.script) + ":" + ControlName(p.control) + "/p" + std::to_string(p.priority);
        if (!p.enabled) text += "/off";
        if (p.active) text += "/shown";
    }
    return text;
}

// True the first time, and whenever the value differs from the last one.
template <typename T> class Changed {
public:
    bool operator()(const T& value) {
        if (last_ && *last_ == value) return false;
        last_ = value;
        return true;
    }
private:
    std::optional<T> last_;
};

// Cash in cents. Ties a change to the last press, which shows how long a purchase takes.
class Cash {
public:
    struct Change { int before, after, sincePress; };      // sincePress is -1 when nothing was pressed
    void Pressed(uint64_t ms) { press_ = ms; }
    std::optional<Change> Update(int cash, uint64_t ms) {
        const std::optional<int> before = cash_;
        cash_ = cash;
        if (!before || *before == cash) return {};
        return Change{*before, cash, press_ ? static_cast<int>(ms - *press_) : -1};
    }
private:
    std::optional<int> cash_;
    std::optional<uint64_t> press_;
};

}  // namespace bb
