Example: Warmups
================
Leo_Round1.bin, Leo_Round1_HandL.bin, Leo_Round1_HandR.bin   one animation: the body + both hands
Leo_Up*.bin, Jin_Round1*.bin                                 two more
Calm\Jin_Final*.bin, Wild\Jin_Final*.bin                     TWO animations for the same character and situation:
                                                             one sub-folder each; F1 shows the folder's name
sounds.txt                                                   sounds at a frame of an animation
tuning.txt                                                   blend / cut settings, as the mod's own warmup\tuning.txt
pack.txt                                                     the add-on's name, author, version, type and description

File names: <Character>_<Situation>.bin, situations Round1, Up, Down, Final; hands are optional but both or none.
The files are the mod's own animation format (23 bones for the body, 19 for a hand, at least 60 frames); the mod's
Pose tools make them (ADDONS.md, "Warmups").

In F1 > Add-Ons > Warmups you should see "Warmups (example)" with 5 animations, each with its checkboxes. Warmups
play offline with F1 > Game Modifiers > Warmup Animations switched on.

To try it: copy this whole folder up one level, into t7ghost\!ADD-ONs\ (next to !!EXAMPLE_ADD-ONS), then open F1 >
Add-Ons. Delete the copy again when you are done. The full guide is ADDONS.md, next to the mod's README.
