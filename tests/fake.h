#pragma once
struct FakeScenario {
    bool badTable = false;
    int item = 0;                // 0 an apple, 1 a saddle, 2 the care service, 3 meat of type PROVISION, 4 bait, 5 a holster of type PROVISION, 6 arrows (5 in a pack), 7 a locked tomahawk, 8 a throwing knife
    int shop = 9;                // 9 is the stable, 10 the butcher, 18 the trapper
    bool view = false;           // the game has left "View" from the clothes on the screen
    int more = 4;                // presses of D before the player buys one
    int cash = 5000, room = 50;
    int add = 1;                 // adding to the satchel: 1 works, 2 arrives some frames later, 0 is refused, -1 says yes but nothing comes
    int moneyLate = 0;           // the money goes this many frames after the goods come, or before when negative
    bool noMaximum = false;      // the game does not tell how much ammunition fits
    bool selling = false;        // the menu was opened with Sell
    bool staleBack = false;      // Back is still the last event, from the shop before
    int idleMs = 1200;           // the run ends when the cash has not changed for this long
    bool catalogue = false;      // the catalogue instead of the list menu
    bool shelf = false;          // an item from the shelf is held
    bool special = false;        // an item the game shows in yellow
    bool controller = false;     // a controller is in use, not the keyboard
    bool sticks = false;         // the ini says pad_less=LS and pad_more=RS
    bool noIcons = false;        // the game's icon dictionary does not load
    bool mouse = false;                     // the amount keys are the side buttons of a mouse
    bool stubborn = false;       // the game shows its own notice even after it was cleared once
    bool shift = false;          // Shift is held while D is pressed
    const char* shiftStep = "10";
    int pricing = 0;             // the catalogue's price: 0 is 30, 1 to 4 are 40 less a quarter by the shop (all, the item, the type, a range of prices), 5 by the item's own discount, 6 cannot be read
    bool noPages = false;        // a Buy like the catalogue's, but in a shop without pages to turn
};
struct FakeResult { int bought, buys, cash, stray; char line[96], text[128], notice[128]; int cleared, posted, noZoom, icons, letters, discs, wrongDiscs; float lineY, iconGap, discArea, discMoment; };
