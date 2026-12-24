Example: Plugin - Hello
=======================
hello.dll                   the plugin (built from the source below)
source\hello.c              its C source - about 20 lines
source\t7ghost_addon.h      the mod's plugin interface (the same file for every plugin)
pack.txt                    the add-on's name, author, version, type and description; screen_only = yes because
                            it only shows things (its F1 section then also shows while online)

A plugin is a 64-bit .dll (or .asi) that exports t7ghost_addon_init. Build: see the top of hello.c. ADDONS.md,
"Plugins", explains everything the mod offers a plugin.

In F1 > Add-Ons > Plugins you should see "Plugin - Hello (example)" with "Hello from a plugin." and a Count button,
and t7ghost\t7ghost.log has a line "plugin Plugin - Hello (example): hello".

To try it: copy this whole folder up one level, into t7ghost\!ADD-ONs\ (next to !!EXAMPLE_ADD-ONS), then open F1 >
Add-Ons. Delete the copy again when you are done. The full guide is ADDONS.md, next to the mod's README.
