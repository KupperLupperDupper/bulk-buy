// Pure logic: how many to buy. Knows nothing about the game.
// The player makes the first purchase, and the rest follow in one go.
#pragma once
#include <algorithm>

namespace bb {

// What the shop shows now. item is 0 when no item that can be bought in number is selected.
struct View {
    int item = 0, price = 0, cash = 0;
    int room = -1;                      // how many more the satchel holds, -1 when not known
    int have = -1;                      // how many the player has
    int pack = 1;                       // how many items one purchase gives, such as 5 arrows
    bool shown = true;                  // false while the shop is busy with the purchase, and the line should not be drawn
    int expected = 0;                   // the catalogue's price as worked out beforehand; only for the highest amount, never for paying
};

constexpr int kMostUnknown = 99;        // the highest amount when the room cannot be read

// The highest amount to offer, in purchases: what the satchel holds and the money pays for, and at least 1.
// Without a price it is 1, since the money cannot be checked.
inline int Most(const View& v) {
    const int price = v.price > 0 ? v.price : v.expected;
    if (price <= 0) return 1;
    const int most = v.room >= 0 ? v.room / (std::max)(v.pack, 1) : kMostUnknown;
    return (std::max)((std::min)(most, v.cash / price), 1);
}

// How many purchases are left to make in one go after the player's own: what was asked for, and never more than the cash
// pays for or the satchel holds. gain is how many items the player's own purchase gave. 0 when it cannot be done in one go.
inline int Rest(int wanted, int gain, int price, const View& after) {
    if (gain <= 0 || price <= 0) return 0;
    int rest = (std::min)(wanted - 1, after.cash / price);
    if (after.room >= 0) rest = (std::min)(rest, after.room / gain);
    return (std::max)(rest, 0);
}

// Whether the player has just bought one of the selected item: gives the price, or 0. The catalogue does not tell the price
// (0) beforehand; there the item must have arrived too.
inline int JustBought(const View& last, const View& now) {
    const int paid = last.cash - now.cash;
    if (!now.item || now.item != last.item || paid <= 0) return 0;
    if (last.price > 0) return paid == last.price ? paid : 0;
    return last.have >= 0 && now.have > last.have ? paid : 0;
}

}  // namespace bb
