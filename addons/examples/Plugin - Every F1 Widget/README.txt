Example: Plugin - every F1 widget
=================================
sample_plugin.dll                  the plugin
source\sample_plugin.c             its C source: a checkbox, a slider, a list, a button, text lines, kept settings
source\t7ghost_addon.h             the mod's plugin interface
pack.txt                           the add-on's name, author, version, type and description

Build in Visual Studio's x64 Native Tools Command Prompt, in the source folder:
    cl /nologo /O2 /MT /LD sample_plugin.c /Fe:sample_plugin.dll

In F1 > Add-Ons > Plugins you should see "Plugin - Every F1 Widget (example)" with its controls. The values you set
are kept in t7ghost\addons_settings.ini.

To try it: copy this whole folder up one level, into t7ghost\!ADD-ONs\ (next to !!EXAMPLE_ADD-ONS), then open F1 >
Add-Ons. Delete the copy again when you are done. The full guide is ADDONS.md, next to the mod's README.
