FIGHT INFO (SAMPLE PLUGIN) - comes with T7 Single Player Expansion
====================================================

What it is
  A small plugin that shows a live readout of the fight in the F1 menu:
  F1 > Add-Ons > Plugins > Fight Info (Sample Plugin).
  It only shows things - it never changes the game. It is there as a working example for people who
  want to make their own plugins.

If you do not want it
  Untick it in F1 > Add-Ons > Plugins (it is then no longer started), or close the game and delete
  this folder. Nothing else depends on it.

For plugin makers
  source\fight_info.c      the whole plugin (about 100 lines of C)
  source\t7ghost_addon.h   the plugin interface of T7 Single Player Expansion - the only file a plugin needs

  Build it yourself (Visual Studio's "x64 Native Tools Command Prompt", inside the source folder):
      cl /nologo /O2 /MT /LD fight_info.c /Fe:fight_info.dll
  then close the game and replace fight_info.dll in this folder with the new one.

  The full guide is ADDONS.md, in the T7 Single Player Expansion download.
