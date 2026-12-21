<p align="center">
  <img src="docs/images/header.jpg" alt="Bulk Buy: set the amount and buy once" width="100%">
</p>

<h1 align="center">Bulk Buy</h1>

<p align="center"><i>Ask for ten, pay for ten, carry ten.</i></p>

<p align="center">
  <img src="https://img.shields.io/badge/RDR2-1.0.1491.50-8b1e1e" alt="Game version 1.0.1491.50">
  <img src="https://img.shields.io/badge/mode-story%20only-c9a46a" alt="Story mode only">
  <img src="https://img.shields.io/badge/languages-13-c9a46a" alt="13 languages">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-555555" alt="MIT license"></a>
  <a href="https://github.com/KupperLupperDupper/bulk-buy/releases/latest"><img src="https://img.shields.io/github/v/release/KupperLupperDupper/bulk-buy?color=8b1e1e" alt="Latest release"></a>
</p>

Buys several of an item at a time in **Red Dead Redemption 2 story mode**. Set the amount, buy once, and you get and pay for all of them in one go.

<table>
  <tr>
    <td width="50%"><img src="docs/images/amount.jpg" alt="The catalogue with Amount: 5"></td>
    <td width="50%"><img src="docs/images/bought.jpg" alt="The notice 5x Canned Apricots after one purchase"></td>
  </tr>
  <tr>
    <td align="center"><b>1.</b> Set the amount</td>
    <td align="center"><b>2.</b> Buy once and get them all</td>
  </tr>
</table>

## ✦ Where it works

| Place | What |
|---|---|
| **Stable** | Horse Provisions: hay, apples, tonics for the horse and so on |
| **Butcher** | Everything you can buy, not the list for selling |
| **Catalogue** | Food, tonics and other goods you use up |

It leaves everything else alone: horses, tack, clothing, weapons, ammunition, bait, and items you pick from a shelf.

## ✦ Use

1. Select an item. **Amount** stands above the game's own hints at the lower right.
2. Set the amount. It goes no higher than your satchel has room for.
3. Buy as usual, once.

You never pay for more than you get. If the money does not reach, you get as many as you can pay for. After the purchase the amount is 1 again, which is normal buying.

| | ⌨️ Keyboard | 🎮 Xbox controller | 🎮 PlayStation controller |
|---|:---:|:---:|:---:|
| **Fewer / more** | A / D, or click A / D with the mouse | LT / RT | L2 / R2 |

In the catalogue RT normally zooms. While the amount is shown, RT only changes the amount; set `catalogue_pad_zoom=1` to have both. A PlayStation controller needs Steam Input, so that Windows sees it as an Xbox controller.

## ✦ What it changes in your game

The first item is the game's own purchase. The mod then adds the rest to your satchel with the same function the shops use, counts what arrived, and takes the same price for each one. This means:

- The money, the satchel limit and the total you have spent in shops are right.
- The game counts the whole purchase as **one** in its count of how often you bought that item.
- The game's notice at the right is replaced with one that shows the full number.

It does not hook the game's code, write to its script memory, press keys for you or use the network. Save the game before you try it the first time, as with any mod that changes what you carry.

## ✦ Requirements

- Game version **1.0.1491.50**. On any other version the mod turns itself off. Set `check_version=0` in `BulkBuy.ini` to try another version **at your own risk**: the places it reads may have moved.
- ScriptHookRDR2 and an ASI loader: either Alexander Blade's [ScriptHookRDR2](http://www.dev-c.com/rdr2/scripthookrdr2/) or [ScriptHookRDR2 V2](https://www.nexusmods.com/reddeadredemption2/mods/1472). V2 2.0 exports every function the mod uses; the mod has been played with Alexander Blade's.
- Story mode only. Remove script mods before you play Red Dead Online.

## ✦ Install

1. Install ScriptHookRDR2 first.
2. Download the zip from [Nexus Mods](https://www.nexusmods.com/reddeadredemption2/mods/12414) or the [latest release](https://github.com/KupperLupperDupper/bulk-buy/releases/latest).
3. Close the game and put `BulkBuy.asi` and `BulkBuy.ini` in the game folder, next to `RDR2.exe`.

To remove the mod, delete `BulkBuy.asi`, `BulkBuy.ini` and `BulkBuy.log` from the game folder.

## ✦ Settings

Everything is set in `BulkBuy.ini`.

| Setting | What it does |
|---|---|
| `less_key`, `more_key` | The keys, as [Windows key codes](https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes) in decimal: A = 65, D = 68 |
| `catalogue_pad_zoom=0` | `1` lets RT zoom in the catalogue too |
| `pad_buttons=0` | `1` shows PlayStation buttons |
| `language=auto` | The language of the mod's texts: the game's own, or one of `en`, `fr`, `de`, `it`, `es`, `es-mx`, `pt`, `pl`, `ru`, `ko`, `ja`, `zh-tw`, `zh-cn` |
| `line_right`, `line_y`, `catalogue_line_y` | Where the line stands, in 1920x1080 pixels |
| `hints_at_edge=1` | `0` if the line stands too far out on a wide screen |
| `messages=1` | `0` hides the messages at the bottom |
| `check_version=1` | `0` to try another game version at your own risk |

What the mod saw and did is written to `BulkBuy.log` next to the ini. It is made new each time the game starts and is never sent anywhere.

## ✦ Tested, and not tested

- ✅ Played at 1920x1080 with Alexander Blade's ScriptHookRDR2: the stable, the butcher and the general store's catalogue, with keyboard and controller. The price was exact, and the items were still there after a restart.
- 🧪 Not tried in the game: the catalogues of other shops and the one in your satchel, other resolutions and wide screens, ScriptHookRDR2 V2, and the texts in other languages than English.

Reports are welcome as [issues](https://github.com/KupperLupperDupper/bulk-buy/issues), and so are corrections to the translations from native speakers. Please attach `BulkBuy.log`.

## ✦ Build it yourself

You need Windows and the Visual Studio 2022 Build Tools with C++.

```powershell
./build.ps1            # builds the mod and runs the tests; the game is not needed
./build.ps1 -Install   # also copies it to the game, which must be closed
```

The game is found through Steam; otherwise add `-Game "<folder>"`.

Every push is built and tested by [GitHub Actions](.github/workflows/build.yml). A release is made by pushing a tag like `v0.4.0`: the workflow checks that it matches the version in `src/main.cpp` and attaches the zip and its SHA-256.

## ✦ How it works

- `src/buy.h` decides how many to buy and knows nothing about the game. `src/main.cpp` reads what the shop has selected, adds the items and pays. `src/ui.h` draws the line and reads keys, mouse and controller. `src/watch.h` is for the log, and `src/lang.h` has the texts.
- The tests run the built `.asi` against `tests/fake_scripthook.cpp`, a model of the shops. Any call or change the model does not expect fails the test, and the build fails if the mod could press keys or use the network.

## ✦ AI disclosure

This mod was made together with an AI assistant (Claude by Anthropic). The AI wrote most of the code, the tests and this text, and found how the shops work in the decompiled game scripts. The author decided what the mod should do, tested it in the game, reported what went wrong, and decides what is released. No AI-generated images, voices or game assets are included: the pictures are screenshots from the game.

## ✦ Credits

- MisterMansion on Nexus Mods for the idea
- Alexander Blade for ScriptHookRDR2
- Halen84 for the [decompiled scripts](https://github.com/Halen84/RDR3-Decompiled-Scripts)

See also [Campfire Queue](https://github.com/KupperLupperDupper/campfire-queue), which does the same for crafting and cooking.

## ✦ License

[MIT](LICENSE). This is an unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
