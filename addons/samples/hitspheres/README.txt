HITSPHERES (SAMPLE PLUGIN) - comes with T7 Single Player Expansion
====================================================

What it is
  A plugin that draws, on the fight itself:
    - each fighter's 14 hurt areas - the places where they can be hit - as see-through balls at their real size
      (blue = player 1, red = player 2). Tekken players call them "hurtballs" or "hitspheres".
    - the attack lines of their moves. A Tekken 7 attack is not a ball but a line between two body points (for
      example elbow to fist) that only exists on the move's active frames: a hit happens when that line passes
      through one of the opponent's hurt areas. Each line is drawn bright yellow on its active frames and then fades
      out, so you can see it at full speed; it turns near-white where it passes through the opponent's hurt areas.
  It only shows things - it never changes the game.

How to use it
  F1 > Add-Ons > Plugins > Hitspheres (Sample Plugin):
    Show P1 / Show P2   each shows that player's hurt areas and attacks (both off at first)
    Opacity             how see-through the balls are
    Outlines            a thin ring around each ball
  It draws during the rounds of offline fights (Practice, VS, Arcade, replays, the Ghost modes...), behind the
  lifebars and the pause menu. Never online: it is not started there.

If you do not want it
  Untick it in F1 > Add-Ons > Plugins (it is then no longer started), or close the game and delete this folder.
  Nothing else depends on it.

For plugin makers
  source\hitspheres.c      the whole plugin (about 170 lines of C): the overlay callback, get_bodies,
                           world_to_screen and the draw functions of plugin interface 2
  source\t7ghost_addon.h   the plugin interface of T7 Single Player Expansion - the only file a plugin needs

  Build it yourself (Visual Studio's "x64 Native Tools Command Prompt", inside the source folder):
      cl /nologo /O2 /MT /LD hitspheres.c /Fe:hitspheres.dll
  then close the game and replace hitspheres.dll in this folder with the new one.

  The full guide is ADDONS.md, in the T7 Single Player Expansion download.
