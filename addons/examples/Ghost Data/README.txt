Example: Ghost Data
===================
Leo-P999.t7p        a Ghost profile. The mod reads the character and the profile's name (Leo-P999) from INSIDE
                    the file - the file name does not matter. Your own profiles need a name nobody else uses: a
                    profile whose name already exists is left out (F1 says so).
routes_sample.txt   combo routes, same format as the mod's own t7ghost\combos files. Any file named
                    routes_<anything>.txt counts; also punishes_, walls_ and taunts_<anything>.txt.
pack.txt            the add-on's name, author, version, type and description.

Profiles are made from recorded matches with the tools in the mod's source (docs/MAINTAINING.md, docs/DATASET.md).

In F1 > Add-Ons > Ghost Data you should see "Ghost Data (example)" with 1 profile and 1 route file. With it ticked,
Leo has one more Ghost in Ghost Battle.

To try it: copy this whole folder up one level, into t7ghost\!ADD-ONs\ (next to !!EXAMPLE_ADD-ONS), then open F1 >
Add-Ons. Delete the copy again when you are done. The full guide is ADDONS.md, next to the mod's README.
