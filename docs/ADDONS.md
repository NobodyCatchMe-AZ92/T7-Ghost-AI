# T7 Single Player Expansion - Add-Ons

Add-ons are extras for T7 Single Player Expansion that you install by dropping them into one folder: more Ghosts, Ghost
Tournament players, costume / HUD / sound mods, and plugins (small programs made for the mod).

- Part 1 is for **players**: installing and using add-ons.
- Part 2 is for **makers**: how to build each kind of add-on.

---

## Part 1 - Using add-ons

### Where they go

```
TEKKEN 7\TekkenGame\Binaries\Win64\t7ghost\!ADD-ONs\
```

The mod creates this folder by itself. F1 > Add-Ons > **Open the !ADD-ONs folder** takes you there.

One add-on is ONE entry of that folder:

| Entry | Example |
|---|---|
| a folder | `!ADD-ONs\My Costume Pack\` (everything inside it, sub-folders too) |
| a `.zip` file | `!ADD-ONs\My Costume Pack.zip` |
| a single `.pak`, `.dll` or `.asi` file | `!ADD-ONs\CoolLifebars_P.pak` |

`.rar` and `.7z` archives are not read: unpack them first. Other loose files (a readme) are ignored.

The folder `!ADD-ONs\!!EXAMPLE_ADD-ONS\` that comes with the mod is never read: it holds example add-ons for
people who make their own (Part 2). Nothing in it shows in F1 or changes the game.

After adding something, press **Rescan** in F1 > Add-Ons, or restart the game.

### The F1 section

F1 > **Add-Ons** lists every add-on under its type, each with a checkbox. Everything is switched on when it is
first found. Below each name you see who made it, what it contains, and coloured lines when something needs
your attention (orange = a remark, red = a problem). Anything the mod cannot use is listed under **Not Loaded**
with the reason.

| Type | What it does | A change applies |
|---|---|---|
| **Ghost Data** | more Ghosts and combo data. They JOIN the Ghosts the mod ships with, they never replace them | from the next fight |
| **Ghost Tournament** | Ghost Players (username, chat lines), their pictures, WINNER! artwork | from the next tournament |
| **Ghost AI Presets** | more entries for F1 > Ghost AI Settings > Ghost AI Preset, after the built-in ones | at once |
| **Warmups** | more warmup animations for the round starts. They JOIN the mod's own; each has two checkboxes (see below) | from the next round |
| **Text** | other names for characters and stages, display names for the Ghosts you fight, and other wording or a translation for the Ghost Tournament's own texts | a name: the next time its screen opens, at the latest after a restart; a Ghost name: from the next fight; a tournament text: the next time it is shown |
| **Costumes**, **HUD**, **Sound**, **Other Game Files** | `.pak` mods: their files are used in place of the game's own | the next time the game loads those files (a costume: the next fight); some need a game restart |
| **Lifebars** | lifebar / HUD `.pak` mods. Each becomes a lifebar of its own in Customization > Player Customization > Lifebar; it is used only while equipped there | from the next fight |
| **Plugins** | small programs that add to the mod | from the next game start |

An add-on with several types is listed once, under its main type, with "also contains: ...".

### Things to know

- **Stage mods do not go here.** They belong in the `Custom Stage Framework` folder next to the game's exe. A
  stage mod dropped into `!ADD-ONs` is listed under Not Loaded with that pointer.
- **Music does not go here** either: it belongs in the `Jukebox Songs` folder.
- **Two add-ons that change the same game file:** the one that comes LATER in alphabetical order is used (the
  same convention as the `~Mods` folder). Both show an orange line that names the winner. Rename an add-on to
  change who wins.
- **Add-ons win over `~Mods`.** A file in a switched-on add-on is used instead of the same file in `~Mods`.
- **Files the game loads while it starts cannot be replaced from here.** The mod itself only wakes up a few
  seconds into the game's start-up. Mods that change such early files (some menu and intro files) keep working
  from `~Mods`, where they always worked.
- **Ghosts with the same name:** if an add-on's Ghost has the name of a Ghost that already exists, it is left
  out and a red line says so.
- **Ghost Players:** there is one Ghost Player per character. An add-on's Ghost Player for a character that
  already has one REPLACES it while the add-on is ticked.
- **Ghost AI Presets:** when the add-on of the preset you chose is unticked or removed, the Ghost AI goes back to
  Challenging and F1 says so. To make a preset of your own, choose "Custom Settings", set the sliders, type a
  name under them and press **Save as a preset add-on**.
- **Warmups:** a Warmups add-on lists its animations (for example "Leo - Round 1"), each with two checkboxes.
  - **Enable Animation** puts the animation in the pool for its character and situation, next to the mod's
    standard animation. One of the pool plays each time, picked at random - for each fighter separately.
  - **Enable this Animation Only** switches the standard animation off for that situation, so this one always
    plays. The other add-on animations for the same situation are unticked when you tick it; ticking "Enable
    Animation" on one of them later ends the "Only" and brings the pool back.
  - Unticking the add-on itself takes all its animations out; the standard animation plays again.
  - The situations: Round 1; Up = one round away from winning without having lost one; Down = the other way
    round; Final Round.
  - Warmups play offline only, with F1 > Game Modifiers > Warmup Animations switched on.
- **Text:** a Text add-on lists under its checkbox what it renames ("Characters: Julia -> Jillian").
  - Character and stage names change wherever the game shows them: as text, and as the name PICTURES on
    Character Select, the lifebars and Stage Select - the mod draws those in the game's own metal letters. F1
    says under the add-on for how many characters and stages pictures were made. The mod's own Ghost Battle
    menus (Rematch, Next Opponent, the Stage row) show the new names too. The announcer's voice is not changed.
  - A name the game is showing at that moment changes when its screen is opened again - at the latest after a
    restart of the game.
  - A Text add-on may bring its own name pictures in place of the drawn ones; F1 lists them ("Own name
    pictures: ...").
  - Ghost names are for the Ghosts you fight in Ghost Battle, Survival and Team Battle - one name per fight,
    picked at random when the add-on has several for that character. A Rematch keeps the name. The Ghost
    Tournament is not affected: its Ghost Players have usernames of their own.
  - When two add-ons rename the same thing, the later one in A-Z order is used; the other gets an orange line.
  - A Text add-on's name for a stage also wins over the name a stage mod brings.
  - The Ghost Tournament's own texts - its options window, the System lines in its chat, its button hints, its
    pause menu entry - can be reworded or translated. F1 says how many the add-on changes ("Ghost Tournament
    texts: 12 of 53"). A text changes the next time it is shown; a chat line that is already in the chat stays.
  - Nothing else can be changed - not the game's menus or messages, and not the F1 menu.
- **To delete or replace an add-on, close the game first.** Pak files and plugins stay open until the game
  closes, even when they are unticked.
- A `.zip` is unpacked once into `t7ghost\addons_cache\`. That folder is the mod's own: it is cleaned up
  automatically when you delete the zip.

### Online play

- **Costume / HUD / sound / game-file add-ons** work online exactly like `~Mods` paks do: only you see them.
- **Ghost Data and Ghost Tournament** add-ons only matter offline (Ghosts replace the offline CPU).
- **Text** add-ons: renamed characters and stages show online too - on your screen only, your opponent sees
  the game's own names. Ghost names and Ghost Tournament texts only matter offline.
- **Plugins** are NOT called while you are online, and their settings are hidden - unless the plugin is marked
  *screen-only* (it only shows things and never changes the game). Plugins can read the fight (characters,
  health, positions, timer) offline and online. The fighters' hurt areas and attack lines (what Hitspheres
  draws) are given to plugins OFFLINE only.

### Plugins and safety

A plugin is a program made by someone else, running inside your game. **Only install plugins from people you
trust.** T7 Single Player Expansion can stop calling a plugin, but it cannot control what a plugin does by itself.

What the mod does for you:

- A plugin that **crashes while it starts** is caught, switched off, and marked with a red line.
- A plugin that **closes the game while it starts** is switched off at the next game start, with a red line -
  so a bad plugin cannot lock you out of the game.
- A plugin that crashes later, in one of its callbacks, is no longer called until the next game start.
- Tick a switched-off plugin again to give it another try at the next start.

What the mod cannot do: catch a plugin that crashes the game later from a thread of its own. For that case there
is a reminder: when the game did not close normally (a crash, or closed by force) while plugins were running,
the next start shows an orange line on each of them - "The game did not close normally last time while this
plugin was running." Nothing is switched off, because the mod cannot know who was at fault; the line is gone
after the next normal quit. If the game starts crashing after you installed a plugin, untick it (or delete it
with the game closed).

### "Hitspheres (Sample Plugin)"

The second add-on that comes installed: it draws, on the fight itself, where the fighters can be hit - their 14
**hurt areas**, as see-through balls at their real size (blue = player 1, red = player 2; Tekken players call them
"hurtballs" or "hitspheres") - and the **attack lines** of their moves. A Tekken 7 attack is not a ball but a line
between two body points (for example elbow to fist) that only exists on the move's active frames; a hit happens
when that line passes through one of the opponent's hurt areas. Each line is drawn in bright yellow on its active
frames and then fades out, so you can see it at full speed; it turns near-white where it passes through the
opponent's hurt areas.

F1 > Add-Ons > Plugins > Hitspheres: **Show P1** / **Show P2** (each shows that player's hurt areas and attacks;
both are off until you tick them), **Opacity** (of the balls) and **Outlines**. It draws during the rounds of
offline fights - Practice, VS, Arcade, replays, the Ghost modes - behind the lifebars and the pause menu (they
vanish while the game is paused). Never online. Its source is in its `source` folder: it is the example for
plugins that draw on the screen.

### "Fight Info (Sample Plugin)"

The mod comes with two add-ons already installed: Hitspheres (above) and **Fight Info (Sample Plugin)**, a live readout of the fight
(characters, health, positions, round, timer) in F1 > Add-Ons > Plugins. It only shows things. It is there as a
working example for plugin makers, with its source in its `source` folder. Untick it or delete its folder if
you do not want it; nothing depends on it. (Installing an update of the mod can bring the folder back.)

---

## Part 2 - Making add-ons

### Examples to start from

The mod comes with one example of every kind of add-on in `t7ghost\!ADD-ONs\!!EXAMPLE_ADD-ONS\`. The mod never
reads that folder. To try an example, copy it up one level into `!ADD-ONs` and open F1 > Add-Ons. To make your
own, copy an example, rename it and change its files. Each example has a `README.txt` that says what it shows
and what F1 should list for it.

| Example | Shows |
|---|---|
| `Ghost Data` | a Ghost profile and a combo route file |
| `Ghost Tournament.zip` | a Ghost Player with a picture and chat lines - and a zip add-on |
| `Ghost AI Presets` | two presets |
| `Warmups` | warmup animations, two versions of one (sub-folders), `sounds.txt`, `tuning.txt` |
| `Lifebar - Tekken 6 BR Reborn HUD` | a lifebar / HUD pak (1080p + 1440p), equipped as a Player Customization item |
| `Text - Character and Stage Names` | character, stage and stage mod names, a German language file |
| `Text - Ghost Display Names` | names for the Ghosts you fight |
| `Text - Your Own Name Pictures` | your own pictures for Character Select, the lifebars and Stage Select |
| `Text - Ghost Tournament Texts` | the Ghost Tournament's texts reworded, a language file |
| `Text - Mistakes (red lines in F1)` | common mistakes on purpose, to show what F1's red lines mean |
| `Plugin - Hello` | the smallest plugin, with its C source |
| `Plugin - Every F1 Widget` | every F1 control a plugin can show and kept settings, with its C source |

The pre-installed plugins "Fight Info (Sample Plugin)" and "Hitspheres (Sample Plugin)" are two more plugin
examples (Hitspheres = drawing on the screen, interface 2); their source is in their `source` folders. A costume, HUD or sound add-on is an ordinary `.pak` mod; the lifebar example is one.

### pack.txt (optional)

An add-on works without any description file: its name is the folder / file name and its type is worked out
from what it contains. Add a `pack.txt` to the add-on's top folder to give it a proper name and credits:

```
name = Example Pack
author = Somebody
version = 1.0
type = Costumes, Sound
description = One or more lines. Several description lines are joined.
```

- Every line is optional, in any order; upper / lower case does not matter; `=` or `:` both work.
- Lines starting with `#`, `;` or `//` are comments. Lines the mod does not know are ignored.
- Also understood: `title` for name; `by`, `authors`, `creator` for author; `ver` for version; `desc`, `about`
  for description; `types`, `kind`, `kinds` for type.
- Save it as UTF-8 (UTF-16 from Notepad works too).
- `type` decides the F1 section when the add-on contains several things: the first type listed that is really
  in the add-on wins. Separate several with `,`. Known types: `Ghost Data`, `Ghost Tournament`,
  `Ghost AI Presets` (or `Presets`), `Warmups`, `Text`, `Costumes`, `HUD`, `Sound`, `Other Game Files`, `Plugin`. A type that is not in the add-on gives a red line.
- For plugins there is one more line, `screen_only = yes` (see Plugins below).

Without `type`, the mod decides: an add-on with a plugin is a Plugin; otherwise whatever most of its files are.

### Game-file paks: Costumes, HUD, Sound, Other Game Files

Any normal Tekken 7 `.pak` mod works as it is - the same file you would put in `~Mods`.

- The type is read from the pak's contents: `Content/Character/...` = Costumes, `Content/WwiseAudio/...`,
  `.wem`, `.bnk` = Sound, `Content/UI_...` = HUD, anything else = Other Game Files. (A costume pak's thumbnail
  pictures do not make it a HUD mod.)
- A pak with the lifebar pictures (`Content/UI_common/Texture2D/ReplaceImages/HUD_GAU_LIFE...`) or the lifebar
  movie (`Content/UI_common/Flash/SW_UI_HUD_Gauge/`) is a **Lifebars** add-on; its other HUD files come with it.
  It is listed in Player Customization > Lifebar right after the game's Default, with a picture the mod makes
  from the pak's own frame and fill pictures. An add-on with two paks, one with `1440` in its file name, uses
  that one at 1440 pixels high and up and the other below. `type = HUD` in `pack.txt` is accepted for it.
- A pak with a stage level (`Content/Maps/stgNN_...umap`) is a stage mod and is never loaded from an add-on.
- Encrypted paks and paks of another engine version cannot be read: red line.
- An add-on can hold several paks. Within `!ADD-ONs`, add-ons are ordered A-Z and the later one wins a clash.
- Remember the start-up limit above: a pak that replaces files the game reads during its first seconds has no
  effect from `!ADD-ONs`. Sound banks and costumes, which load per fight, work.

### Ghost Data

Files, anywhere inside the add-on:

| File | What |
|---|---|
| `<Name>.t7p` | a Ghost profile. Its character and name are read from the file itself, not from the file name |
| `routes_<anything>.txt` | combo routes |
| `punishes_<anything>.txt` | punishes |
| `walls_<anything>.txt` | wall combo enders |
| `taunts_<anything>.txt` | taunts |

- The files have the same format as the mod's own in `t7ghost\profiles` and `t7ghost\combos` - look at those
  for examples. They are made from recorded matches with the tools in the mod's source repository
  (`docs/MAINTAINING.md`, `docs/DATASET.md`).
- Give your profiles names nobody else uses (the name inside the file, e.g. `Leo-MyName01`): a profile whose
  name already exists is left out.
- A character gets a Ghost as soon as one profile for it is installed - also a character the mod ships no
  Ghost for.
- Stage wall maps are not an add-on type.

### Ghost Tournament

Lay the add-on out like the mod's own `t7ghost\tournament` folder:

```
My Tournament Pack\
    ghost_players.txt
    pictures\<Ghost Player's username>.png      (.png, .jpg or .jpeg)
    winner\<Ghost profile name>.png             (.png, .jpg or .jpeg; e.g. winner\Leo.png, winner\DevilJin.png)
```

- `ghost_players.txt` has one block per character; the block name is the character's Ghost profile name (the
  part before `-P` in `t7ghost\profiles`: `Leo`, `DevilJin`, `LuckyChloe`, `Jack-7`):

  ```
  [Leo]
  name  = SomeUsername
  enter = hello everyone
  enter = good luck
  win   = ggs
  lose  = nice one
  ```

  `name` is the username on the bracket; `enter`, `win` and `lose` are chat lines (write a key several times
  for several lines - one is picked at random). The header of the mod's own `ghost_players.txt` explains it in
  full.
- A block for a character that already has a Ghost Player replaces that one while your add-on is ticked.
- `pictures\`: the file name is the Ghost Player's username exactly as in `ghost_players.txt`; characters
  Windows does not allow in file names are left out. Any size: the middle square is used.
- `winner\`: 1920 x 1080 artwork shown when the player wins a tournament with that character.
- An add-on with only pictures or artwork (no `ghost_players.txt`) must keep them in a folder named
  `tournament`: `My Art Pack\tournament\winner\Leo.png`.
- An add-on's pictures and artwork are looked up before the mod's own.

### Ghost AI Presets

A file named `presets.txt` (or `presets_<anything>.txt`), anywhere inside the add-on. One block per preset; the
block name is the name shown in F1's Ghost AI Preset list:

```
[Tournament Level]
description = Human reactions, no input reading, but sharp guarding and punishing.
reaction_frames = 13
input_read_chance = 10
guard_skill = 90
decision_skill = 80
adapt = 70
throw_break_chance = 50
punish_proficiency = 100
combo_style = 1
wall_awareness = 1
timer_awareness = 1
```

- The lines are the Ghost AI Settings sliders, under the names `t7ghost.ini` uses in its `[ai]` section (the
  comments there explain each one). `reaction_frames` is 0 to 60, `combo_style` 0 to 2, the awareness lines 1 or
  0, everything else 0 to 100.
- A line you leave out takes the built-in Challenging preset's value. A value out of range is brought into
  range and reported with a red line; so is a line the mod does not know.
- `description` is optional; it is shown under the list when the preset is chosen.
- Names: at most 48 characters; not the name of a built-in preset (Basic, Medium Challenge, Challenging, Very
  Challenging, Unfair, Custom Settings). When two add-ons have a preset of the same name, the first add-on in
  A-Z order keeps it and the other shows a red line.
- The quickest way to make the file: F1 > Ghost AI Settings > Custom Settings, set the sliders, type a name, press
  **Save as a preset add-on**. The add-on is a folder with that name in `!ADD-ONs`; add a `pack.txt` and a
  `description` line if you share it.

### Warmups

Animation files named exactly like the mod's own in `t7ghost\warmup`, anywhere inside the add-on:

```
Leo_Round1.bin            the body
Leo_Round1_HandL.bin      the fingers of the left hand   (optional, but both hands or none)
Leo_Round1_HandR.bin      the fingers of the right hand
```

- The name is `<Character>_<Situation>`. Situations: `Round1`, `Up`, `Down`, `Final`. Characters, as the mod
  writes them: Paul, Law, King, Yoshimitsu, Hwoarang, Xiaoyu, Jin, Bryan, Heihachi, Kazuya, Steve, Jack7, Asuka,
  DevilJin, Feng, Lili, Dragunov, Leo, Lars, Alisa, Claudio, Katarina, LuckyChloe, Shaheen, Josie, Gigas, Kazumi,
  Nina, MasterRaven, Lee, Bob, Akuma, Kuma, Panda, Eddy, Eliza, Miguel, Geese, Noctis, Anna, Lei, Marduk,
  ArmorKing, Julia, Negan, Zafina, Ganryu, Leroy, Fahkumram, Kunimitsu, Lidia. Upper / lower case does not matter.
- The files are the mod's own animation format: a body animation has 23 bones and is at least 60 frames (one
  second) long, a hand animation has 19 bones. The mod's Pose tools (F1 > Debug Settings > Pose tools, F9-F12)
  make such files from a character's intros and win poses; `tools/warmup/POSE_EXPORT.md` in the mod's source
  describes it. The export writes into `t7ghost\warmup` (the file that was there is kept as `.bak`): move the new
  files into your add-on and put the `.bak` back.
- Every file is checked when the add-on is read. One that is cut short, has the wrong bone count or is too
  short is not used, and a red line says why.
- **Several animations for one character and situation** in one add-on: one sub-folder each. F1 shows the
  folder's name next to the animation.
- **`tuning.txt`**, in the same folder as the animations it is for - the same lines as the mod's own
  `warmup\tuning.txt`: `<Character>` or `<Character>_<Situation>`, then `blend=`, `cut=`, `cutstart=`, `pin=`,
  `travel=`. For example `Leo_Round1 cut=0 blend=30`. Without a line an animation gets the mod's defaults (the
  last 20 frames are cut, 30 for Jin; the last 24 frames blend into the stance). The mod's own tuning lines never
  apply to an add-on's animation, and the `LifebarFade` lines are not read from an add-on.
- **`sounds.txt`**, in the same folder - the same lines as `warmup\sounds.txt`: `<Character>_<Situation> <frame>
  <sound event>`. An add-on animation plays only its own sounds. The quickest way to place them: F1 > Testing
  Hotkeys > Warmup sound timing keys. While an add-on animation plays, Insert / Delete write to the add-on's
  `sounds.txt` (a folder add-on; a zip is read-only). To make sure it is yours that plays, tick "Enable this
  Animation Only" first.
- New animations start enabled and in the pool. Whether an animation is enabled, or the only one, is the
  player's choice in F1 - an add-on cannot set it.

### Text

A file called `text.txt` anywhere in the add-on, written in Notepad:

```
; a line that starts with ; is a comment
[characters]
Julia = Jillian

[stages]
G Corp. Helipad (Night) = G Corp Helipad 2

[ghosts]
Leo = Lion Heart
Leo = Cave Explorer
Jin = Kazama
```

- **Left of the `=`** is the name the game uses, **right** is the name shown instead. Capitals, spaces and
  punctuation on the left do not matter: `g corp helipad night` finds the same stage. You may use the name in
  any of the game's languages. A name the mod does not recognise gives a red line in F1 and is skipped.
- **`[characters]`** and **`[stages]`** change the name wherever the game shows it. The game writes these
  names in capitals, so the new name is shown in capitals too. The announcer is not changed.
  - Most names on screen are PICTURES: the big name on Character Select, the names on the lifebars, the title
    on Stage Select. The mod draws new ones from your name in the game's own metal letters - you do not have to
    make any. Digits and letters the game's lettering does not have (accents, other alphabets) are drawn in a
    similar style. A name of up to about 11 letters keeps its normal width; a longer one is narrowed to fit
    (the lifebar has the least room) - check yours in the game.
  - A `[stages]` name that is not a stage of the game is taken as the name of a stage MOD (as F1 > Custom Stage
    Framework shows it) and renames that one - its Stage Select title too, whatever title the stage mod brings.
    F1 lists such names on a line "Stage mods, when one of that name is installed" - a typing mistake in a
    stage's name ends up there too.
- **`[ghosts]`** gives the Ghosts of a character a display name for Ghost Battle, Survival and Team Battle.
  Several lines for one character = one of them at random per fight. Here the name is shown as you write it.
  The character may also be written the way the mod's warmup files do (`DevilJin`, `Jack7`).
- **`[tournament]`** changes the Ghost Tournament's own texts - see "The Ghost Tournament's texts" below.
- A new name can be up to 64 characters; the game's screens show far fewer - check yours in the game.
- **Languages.** `text.txt` is used whatever language the game is set to. A file `text_<language>.txt` next to
  it is used only while the game is set to that language, and wins over `text.txt` for the names it has:
  `text_us.txt` English, `text_jp.txt` Japanese, `text_kr.txt` Korean, `text_tw.txt` Traditional Chinese,
  `text_ar.txt` Arabic, `text_fr.txt` French, `text_it.txt` Italian, `text_de.txt` German, `text_es.txt`
  Spanish, `text_ru.txt` Russian, `text_br.txt` Brazilian Portuguese, `text_ns.txt` Latin American Spanish.
  Save a file with other alphabets as UTF-8 (Notepad's default) or "Unicode".
- Only names and the Ghost Tournament's texts: the game's menus and messages, and the mod's F1 menu, cannot
  be changed by an add-on.

**Your own name pictures.** If you would rather make a name picture yourself than have it drawn, put PNG files
(with a transparent background) in the add-on - anywhere in it, usually next to `text.txt`:

```
select_<Character>.png     920 x 112   the big name on Character Select
lifebar_<Character>.png    380 x 52    the name on the lifebar
title_<Stage>.png          872 x 104   the title on Stage Select
```

- `<Character>` / `<Stage>` is the game's name, as on the left of the `=` in `text.txt`: `select_Julia.png`,
  `title_G Corp Helipad Night.png` (leave out characters a file name cannot have). A `title_` name that is not
  a stage of the game is taken as a stage mod's name.
- Your picture is used in place of the drawn one. You do not need all of them, and you do not need a line in
  `text.txt`: with only `lifebar_King.png`, the lifebar shows your picture and Character Select keeps the
  game's (or shows the drawn name, if `text.txt` renames King).
- One lifebar picture is enough: the mod moves the name to the left edge for player 1 and to the right edge
  for player 2. For the game's own look, keep the letters between rows 16 and 35 on the lifebar picture, 30
  and 79 on the Character Select picture, 33 and 62 on a title.
- A picture of another size is scaled to fit. F1 lists the pictures in use ("Own name pictures: ...") and
  says so when one cannot be read or its name is not known.
- An add-on with only such pictures is a Text add-on too.

#### The Ghost Tournament's texts

The Ghost Tournament's own texts have NAMES. In `text.txt`, under `[tournament]`, write the name, `=`, and
your text:

```
[tournament]
start = Begin the Tournament
chat_champion = {1} takes the crown!
chat_result = {1}: {2} beats {3}, {4} to {5}.
```

- Put a translation in the language's own file - `text_de.txt` for German, and so on (the list is above) - so
  it is used only while the game is set to that language. An add-on may hold several languages.
- **`{1}`, `{2}` ...** stand for what the mod fills in (a player's name, the round, the score - the table says
  which). Put them where they belong in your sentence, in any order. When your text leaves one out, F1 says
  so in orange and shows the text as you wrote it.
- **`<#decide>`** and **`<#cancel>`** in the three `guide_` texts are the game's button pictures (confirm /
  cancel, as your controller shows them). Keep them in.
- A text you do not list keeps the mod's English. A name that is not in the table gives a red line in F1.
- A text can be up to 240 characters; the screens have room for about as much as the English text - check
  yours in the game.
- Most of these texts are shown by the game's own screens, in the game's fonts: every language the game has
  works. The four `hint_` texts and the two `winner_` texts are drawn by the mod: Latin, Greek and Cyrillic
  letters only.
- Not in the list, on purpose: the round banners ("The Tournament Begins", "Round 1" ...) and the other
  wording of the game's own screens - that is the game's text and already follows the game's language; the
  Ghost Players' usernames and chat lines, which a Ghost Tournament add-on brings; the big WINNER! lettering,
  which is a picture.

| Name | The mod's English text | Where it shows |
|---|---|---|
| `menu_entry` | `Ghost Tournament` | the Offline menu, the tournament's entry |
| `menu_entry_help` | `Enter a tournament against Ghost Players - single or double elimination.` | the Offline menu, the entry's help line |
| `guide_my_match` | `<#decide> Start Your Match   <#cancel> Quit Tournament` | bracket screen, your match is next |
| `guide_spectate` | `<#decide> Spectate Ghost Match   <#cancel> Quit Tournament` | bracket screen, a Ghost match can be watched |
| `guide_quit` | `<#cancel> Quit Tournament` | bracket screen, nothing to start |
| `options_title` | `GHOST TOURNAMENT` | options window, its heading |
| `type` | `Tournament Type` | options window |
| `type_single` | `Single Elimination` | options window |
| `type_double` | `Double Elimination` | options window |
| `type_help` | `Single elimination: one loss and you are out. Double elimination: a second chance in the losers' bracket.` | options window, help line |
| `simultaneous` | `Simultaneous Battles` | options window |
| `off` | `Off` | options window |
| `on` | `On` | options window |
| `simultaneous_help` | `On: Ghost Player matches of the same round are played at the same time as yours.` | options window, help line |
| `ghosts` | `Ghost Opponents` | options window |
| `ghosts_help` | `How many Ghost Players enter the tournament with you.` | options window, help line |
| `start` | `Start Tournament` | options window |
| `start_help` | `Start the Ghost Tournament with these settings.` | options window, help line |
| `quit_title` | `LEAVE THE GHOST TOURNAMENT?` | quit window, its heading |
| `quit_continue` | `Continue Tournament` | quit window |
| `quit_continue_help` | `Back to the tournament.` | quit window, help line |
| `quit_leave` | `Leave Tournament` | quit window |
| `quit_leave_help` | `Leave the Ghost Tournament. Its progress is lost.` | quit window, help line |
| `banner_title` | `GHOST TOURNAMENT` | the start banner, its heading |
| `chat_start_single` | `Ghost Tournament - single elimination, {1} players.` | chat; {1} = number of players |
| `chat_start_double` | `Ghost Tournament - double elimination, {1} players.` | chat; {1} = number of players |
| `chat_result` | `{1}: {2} defeats {3} {4}-{5}.` | chat; {1} round, {2} winner, {3} loser, {4}-{5} the score |
| `chat_your_match` | `{1}: your match against {2}. Press A when you are ready.` | chat; {1} round, {2} opponent |
| `chat_spectate` | `Press A to start spectating the next match: {1} vs {2}` | chat; {1} and {2} = the two Ghost Players |
| `chat_out` | `You are out of the tournament. Press B to leave.` | chat |
| `chat_champion` | `{1} wins the Ghost Tournament!` | chat; {1} = the champion |
| `round_1` | `Round 1` | round name in the chat |
| `round_2` | `Round 2` | round name in the chat |
| `losers_round_1` | `Loser's Round 1` | round name in the chat |
| `losers_round_2` | `Loser's Round 2` | round name in the chat |
| `losers_round_3` | `Loser's Round 3` | round name in the chat |
| `semi_finals` | `Semi Finals` | round name in the chat |
| `losers_final` | `Loser's Final` | round name in the chat |
| `final` | `Final` | round name in the chat |
| `grand_final` | `Grand Final` | round name in the chat |
| `you` | `You` | your name on the bracket when Steam gives none |
| `congratulations_title` | `GHOST TOURNAMENT` | the Congratulations screen, the tournament's name |
| `results_title` | `GHOST TOURNAMENT` | the results screen, its heading |
| `winner_stats` | `WINS: {1}      LOSSES: {2}` | WINNER! screen; drawn by the mod (Latin, Greek, Cyrillic letters only) |
| `winner_tournaments` | `TOURNAMENTS WON: {1}` | WINNER! screen; drawn by the mod (Latin, Greek, Cyrillic letters only) |
| `hint_continue` | `Continue` | button hint on the WINNER! and results screens; drawn by the mod |
| `hint_main_menu` | `Return to Main Menu` | button hint on the results screen; drawn by the mod |
| `hint_bracket` | `Bracket` | button hint on the results screen; drawn by the mod |
| `hint_results` | `Results` | button hint on the results screen; drawn by the mod |
| `pause_quit` | `Quit Ghost Tournament` | pause menu, in place of Return to Main Menu |
| `pause_quit_help` | `Leave the Ghost Tournament and return to the Main Menu. The progress of the current tournament is lost.` | pause menu, help line |
| `pause_quit_ask` | `Quit the Ghost Tournament?` | pause menu, the question after choosing it |
| `pause_skip_ask` | `Skip this Ghost vs Ghost match?` | pause menu, the question while watching a Ghost match |

A zip is treated like a folder with the zip's name. Put `pack.txt` at the top of the zip (one enclosing folder
is fine too). Password-protected zips and very large ones (zip64) are not read. An archive inside the add-on is
not unpacked. A zip that is replaced while the game is using its files (a pak, a plugin) keeps its earlier
version until the next game start; F1 says so.

---

### Plugins

A plugin is a 64-bit `.dll` (or `.asi`) that exports one function, `t7ghost_addon_init`. The whole interface
is one header, **`t7ghost_addon.h`** - plain C, usable from C and C++. You find it, together with a complete
example, in `!ADD-ONs\Fight Info (Sample Plugin)\source\`.

T7 Single Player Expansion loads **only** files that export that function. Any other `.dll` in an add-on is left alone (so a
plugin can bring helper DLLs), and nothing is ever loaded from a script.

#### The smallest plugin

`hello.c`, next to `t7ghost_addon.h`:

```c
#include "t7ghost_addon.h"

static const T7GhostHost *H;
static int g_count;

static void draw(void *user)
{
	(void)user;
	H->ui_text(H, "Hello from a plugin.");
	if (H->ui_button(H, "Count"))
		H->set_int(H, "count", ++g_count); /* kept for the next game start */
}

int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	H = host;
	g_count = host->get_int(host, "count", 0);
	addon->api = T7GHOST_ADDON_API;
	addon->draw = draw;
	host->log(host, "hello");
	return 1;
}
```

Build it in Visual Studio's **x64 Native Tools Command Prompt**, in the folder with both files:

```
cl /nologo /O2 /MT /LD hello.c /Fe:hello.dll
```

Install it: make a folder `!ADD-ONs\Hello\`, copy `hello.dll` into it, start the game. F1 > Add-Ons > Plugins
shows "Hello" with its text and button, and `t7ghost\t7ghost.log` has the line `plugin Hello: hello`.

(`/MT` puts the C runtime inside your DLL, so players need nothing else installed. Any compiler that makes a
64-bit DLL with a C export works.)

#### How a plugin starts

1. At game start the mod loads every ticked plugin and calls `t7ghost_addon_init(host, addon)` once.
2. `host` is what the mod offers you. Keep the pointer - it stays valid until the game closes - and pass it as
   the first argument of every host function.
3. `addon` arrives zeroed. Set `addon->api = T7GHOST_ADDON_API`, set the callbacks you want, leave the rest
   `NULL`. `addon->user` is yours: it comes back as the argument of every callback.
4. Return `1` when you are ready, `0` for "do not use me".

A plugin built for a NEWER interface than the installed mod is not used (F1 says so). Before using a host
field that was added later than version 1, check `host->size`.

#### The callbacks

| Callback | Called | Thread | Use it for |
|---|---|---|---|
| `draw` | every frame your part of the F1 menu is open | the game's render thread | your F1 widgets |
| `game_frame` | once per fight frame (60 a second while a fight is loaded); never in the menus | the game's own thread | exact per-frame work. Keep it SHORT - the mod logs a warning above 2 ms |
| `tick` | about 30 times a second, fight or not | the mod's background thread | everything that is not frame-exact |
| `overlay` (interface 2) | every frame the game shows, F1 open or not | the game's render thread | drawing on the game screen (below) |

The three run on different threads: protect what they share. A callback that crashes is not called again until
the next game start (red line in F1).

#### What the host offers

**Log** - `log(host, text)`: a line in `t7ghost\t7ghost.log` with your plugin's name in front. A few thousand
lines per game start at most.

**Settings** - `get_int / set_int`, `get_float / set_float`, `get_text / set_text`, each with a key: your own
section of `t7ghost\addons_settings.ini`. `set_*` writes the file at once, so call it when a value changed, not
every frame.

**F1 widgets** - only inside `draw`; they do nothing anywhere else:

| Function | Returns |
|---|---|
| `ui_text(host, text)` | - |
| `ui_checkbox(host, label, &value)` | 1 in the frame the player changed it |
| `ui_slider_int(host, label, &value, min, max)` | 1 when changed |
| `ui_slider_float(host, label, &value, min, max)` | 1 when changed |
| `ui_combo(host, label, &index, items, count)` | 1 when changed |
| `ui_button(host, label)` | 1 when pressed |

Text is UTF-8. Keep labels unique inside one plugin.

**Fight information** - `get_fight(host, &fight)`: a read-only copy of the fight as of the last game frame.
Set `fight.size = sizeof fight` first. It returns 1 when a fight is loaded and 0 in the menus and while
loading. It may be called from any callback and any thread, offline and online.

```c
T7GhostFight f = { 0 };
f.size = sizeof f;
if (H->get_fight(H, &f) && f.fighting && f.p[0].health < 20)
	/* player 1 is nearly out */;
```

| `T7GhostFight` | |
|---|---|
| `in_fight` | 1 = a fight is loaded |
| `fighting` | 1 = a round is being fought right now, or Practice is running (not the intro, a round's end or the result) |
| `game_mode` | `T7GHOST_MODE_ONLINE`, `_PRACTICE`, `_REPLAY`; any other value = the other modes |
| `battle_type` | `T7GHOST_BATTLE_ARCADE`, `_TREASURE`, `_VS`, `_PRACTICE` |
| `stage`, `stage_name` | the game's stage id and its name |
| `frame` | the fight's frame counter |
| `round` | 1 = the first round |
| `time_left` | the round timer in frames (60 = one second) |
| `p[0]`, `p[1]` | player 1 and player 2 |

| `T7GhostPlayer` | |
|---|---|
| `character`, `name` | the game's character id and the character's name |
| `health` | percent, 0 to 100 |
| `x`, `y`, `z` | position in the stage (`x` and `z` on the floor, `y` = height), roughly millimetres |
| `distance` | to the opponent, as the game holds it |
| `facing`, `move_id` | as the game holds them |
| `is_cpu` | 1 = the CPU (or a Ghost) plays this side |
| `rounds_won` | rounds won in this match |

The interface gives a plugin no way to CHANGE the fight through the mod: it is read-only.

#### Drawing on the screen (interface 2)

Interface 2 (T7 Single Player Expansion 2.0) lets a plugin draw on the game screen. The example is the pre-installed
**Hitspheres (Sample Plugin)** (`source\hitspheres.c`). A plugin made for interface 1 keeps working; one that uses
these parts checks that the mod has them first, with the header's `T7GHOST_HAS` macro:

```c
int t7ghost_addon_init(const T7GhostHost *host, T7GhostAddon *addon)
{
	H = host;
	if (host->api < 2 || !T7GHOST_HAS(host, draw_text) || !T7GHOST_HAS(addon, overlay))
		return 0; /* an older T7 Single Player Expansion */
	addon->api = T7GHOST_ADDON_API;
	addon->overlay = overlay; /* every frame the game shows */
	return 1;
}
```

**Drawing** - only inside `overlay`; pixels from the top left of the screen; colours from
`T7GHOST_RGBA(red, green, blue, alpha)` (each 0-255):

| Function | |
|---|---|
| `screen_size(host, &w, &h)` | the screen in pixels |
| `draw_line(host, x1, y1, x2, y2, rgba, thickness)` | a line |
| `draw_circle(host, x, y, radius, rgba, thickness)` | a ring; `thickness` 0 or less = a filled circle |
| `draw_text(host, x, y, text, rgba, pixel_height)` | text (UTF-8) |

What you draw sits over the fighters but **under the game's HUD and menus** (the lifebars, the pause menu and the
result windows stay in front). Where that layer is not available it is drawn on top of everything.

**The stage on the screen** - `world_to_screen(host, xyz, out)`: a point of the stage (the same space as the
players' `x`, `y`, `z`) -> `out[0]`, `out[1]` = its pixel, `out[2]` = pixels per millimetre at that distance (a
ball of radius r looks r x `out[2]` pixels big). It returns 0 when the point is behind the camera. It follows the
fight camera, so it fits the rounds; intros and win poses are filmed by other cameras.

**Hurt areas and attacks** - `get_bodies(host, &b)` (set `b.size = sizeof b` first), OFFLINE only - online it
always returns 0, whatever `pack.txt` says. For each player:

| `T7GhostBody` | |
|---|---|
| `hurt[0..13]` | the 14 hurt areas (`T7GHOST_HURT_L_ANKLE` ... `T7GHOST_HURT_R_THIGH`): centre `x, y, z`, `radius`, `half_height`. Each is an upright cylinder that follows a bone; in T7 the half-height equals the radius |
| `attack[0..attack_count-1]` | the attack lines of the last 16 game frames, newest first: ends `a`, `b`, `age` (0 = the newest frame), `touching` (1 = the line passed through one of the opponent's hurt areas on that frame - the mod's own check, close to the game's) |

A T7 attack is a LINE between two body points, 1 or 2 per move, only on the move's active frames. Inside
`overlay`, `get_bodies` and `world_to_screen` give the frame that matches the picture on the screen.

#### Online, and `screen_only`

While the player is online, T7 Single Player Expansion does not call a plugin and hides its settings. If your plugin only
SHOWS things and never changes the game, say so in its `pack.txt`:

```
screen_only = yes
```

Then it is drawn and called online as well. This is a promise you make to the people who install your plugin:
do not set it for a plugin that writes to the game. Online play must stay fair.

#### Rules of the road

- A plugin is switched on or off from the next game start. One that is unticked while the game runs is no
  longer called, but stays in memory until the game closes.
- Do your start-up work quickly inside `t7ghost_addon_init`: a crash or a game exit there switches your plugin
  off for the player.
- Do not block in `draw` or `game_frame` - they run inside the game's frame.
- Ship your plugin as a folder or zip with a `pack.txt` (name, author, version, description) so players see
  what it is. Publishing the source is the best way to earn their trust.
