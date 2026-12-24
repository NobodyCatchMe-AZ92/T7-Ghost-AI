Example: Lifebar - a lifebar / HUD pak as an add-on
===================================================
T6BRRebornHUD1080p_P.pak    the lifebars and HUD for screens below 1440 pixels high
T6BRRebornHUD_1440p_P.pak   the same, larger, for 1440 pixels high and up ("1440" in the file name)
pack.txt                    the add-on's name, author, version, type and description

"T6BR Reborn HUD" is by The13arracuda, who allows it to be shared and repackaged with credit. It is an ordinary
Tekken 7 lifebar mod - the same paks you would put in ~Mods - only compressed to save space.

What makes a pak a Lifebars add-on: it holds files under
  TekkenGame/Content/UI_common/Texture2D/ReplaceImages/HUD_GAU_LIFE...   (the bar pictures) or
  TekkenGame/Content/UI_common/Flash/SW_UI_HUD_Gauge/                    (the lifebar movie)
Its other HUD files (timer, round dots, win digits, round messages) belong to the lifebar and come with it.

How it shows in the game:
  - In F1 > Add-Ons > Lifebars: "Lifebar - Tekken 6 BR Reborn HUD (example)".
  - In Customization > Player Customization > Lifebar: an item of its own, listed right after the game's
    Default. Its picture is made by the mod from the pak's own frame and fill pictures - no picture file needed.
  - Equip it there; it shows from the next fight. While another lifebar is equipped, its paks do nothing.
  - Two paks, one with "1440" in its name: the mod uses the 1440 one at 1440 pixels high and up, the other below.
    One pak alone works at every size.

To try it: copy this whole folder up one level, into t7ghost\!ADD-ONs\ (next to !!EXAMPLE_ADD-ONS), start the
game, then equip it in Player Customization. Delete the copy again when you are done. The full guide is
ADDONS.md, next to the mod's README.
