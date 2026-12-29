Bulk Buy: how to change the buttons
===================================

1. Open BulkBuy.ini in the game folder, next to RDR2.exe, with Notepad.
2. Change the number or name after = and save.
3. The mod reads the file again while its line is on the screen, so there is no need
   to restart the game. The line shows the new buttons.

KEYBOARD AND MOUSE: less_key and more_key
  A / D (as it comes)       less_key=65     more_key=68
  Numpad - / +              less_key=109    more_key=107    the game does not use them
  Comma / period            less_key=188    more_key=190    the game does not use them
  Side buttons of a mouse   less_key=5      more_key=6      some of the game's menus use them
                                                            for back and forward

  BIGGER STEPS: hold Shift and press the same key, and the amount changes by 10.
  Set shift_step to another number, such as 100, for bigger steps. It also works with
  the mouse, but not with a controller.

  Other keys: find the number here and write it as a decimal number (0x6B is 107):
  https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes
  The line shows the name of any key you choose; a key without a name shows its number.
  The left and right mouse buttons cannot be used.
  Avoid keys the shop already uses, such as W, S, Q, E, F, Space and Enter.
  Clicking the two buttons on the screen with the left mouse button always works.

NOTE: THE CATALOGUE'S ZOOM IS OFF BY DEFAULT ON A CONTROLLER
  RT is the game's own zoom button there, so while the amount is shown, the mod turns
  the zoom off and RT only changes the amount. To get the zoom back, choose other
  buttons below, or set catalogue_pad_zoom=1 to have both on RT. Zoom is not touched
  anywhere else, or with keyboard and mouse. The same goes for the game's View at the
  trapper, if it is still on the screen from the clothes.

CONTROLLER: pad_less and pad_more
  LT / RT (as it comes)     pad_less=LT     pad_more=RT
  Click the sticks          pad_less=LS     pad_more=RS
      RT is then free to zoom in the catalogue, as in the game without the mod.

  Names you can use: LT RT LB RB LS RS A B X Y
  or PlayStation's:  L2 R2 L1 R1 L3 R3 CROSS CIRCLE SQUARE TRIANGLE
  A, B, X, Y, LB, RB and the d-pad already do something in the shops,
  and they keep doing it, so they are best left alone.

AT THE TRAPPER: arrows and cartridges are sold in packs, and the amount is the number of
  packs. Amount: 3 at Arrows x5 gives 15 arrows.

INSTALL: close the game and put BulkBuy.asi and BulkBuy.ini next to RDR2.exe.
UPDATE:  the BulkBuy.ini from an older version still works. Add the lines above to it
         yourself, or use the new file and make your changes again.

The full guide and the source code: https://github.com/KupperLupperDupper/bulk-buy
