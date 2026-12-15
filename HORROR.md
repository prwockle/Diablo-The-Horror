# Diablo: The Horror

A fan mod built on the public source of *The Hell 4* (v0.774, by Mordor and team). The goal is to make
Diablo scary again: fewer monsters, hitting harder, less screen clutter and less Diablo 2.

*The Hell 4* belongs to its authors. Their terms for the source are in `__README.txt` (derivative works
are fine under a different name, and that readme must be kept). The game needs your own `DIABDAT.MPQ` and the
data file of *The Hell 4*, renamed to `DHdata.mor` (see "Names" below); neither is part of this project.
Installing and an overview are in [`README.md`](README.md); this file lists every setting. The notes were written
as the features were built, so dates and remarks about what had been tried belong to that moment.

## What is changed

### Fewer, deadlier monsters (config dials)

All dials are plain lines in `config.ini`, next to the exe. The release comes with one, which also turns the town and nature
effects of *The Hell 4* back on and `lovecraft` off (the dark levels replaced it). The defaults are the
horror values; a missing line means "use the default". No rebuild is needed to change them.

| Setting | Default | The Hell 4 | What it does |
|---|---|---|---|
| `HorrorSpawnDivisor` | 90 | 30 | Random monsters per level = free floor cells / this number. Bigger means emptier levels (minimum 4 per level) |
| `HorrorPackChance` | 50 | 50 | Percent of spawn rolls that make a group instead of a loner (the first cathedral level is always loners) |
| `HorrorPackMin` / `HorrorPackMax` | 2 / 3 | 3 / 5 (2 / 3 in church 2 and the crypts) | Size of a group |
| `HorrorBossPackMax` | 3 | 2 to 15 by difficulty | Cap for the escort of a unique monster (the "boss pack") |
| `HorrorChampionsMin` / `HorrorChampionsMax` | 1 / 2 | 2 / 4 | Champions per level. 0 / 0 turns them off |
| `HorrorMonsterDamage` | 140 | 100 | Monster damage in percent, applied after every difficulty and game mode formula, to normal monsters and to uniques. Summons of the player are not touched |
| `HorrorRoomMonsterPercent` | 35 | 100 | How many monsters the **themed rooms** hold, as a percent of the original density. 0 = empty rooms |

### Where monsters come from (they are NOT all one system)

| Source | Controlled by | Notes |
|---|---|---|
| **Random scatter**: single monsters and groups placed all over a level | `HorrorSpawnDivisor`, `HorrorPackChance`, `HorrorPackMin/Max` | One rule for every monster type. The first church level is always loners, like in Diablo |
| **Themed rooms**: barrels, shrine, torture, decapitated bodies and similar rooms | `HorrorRoomMonsterPercent` | A themed room puts a monster on about 1 floor tile in 5 or 6, **all of the same random kind**. This is how "a room full of 8 skeleton archers" happens, even on level 1. Each room type has its own base density; the one dial scales all of them |
| **Unique monsters and their escorts** | `HorrorBossPackMax` | Applies to the uniques of ordinary levels |
| **Champions** | `HorrorChampionsMin/Max` | They only promote monsters that already stand next to each other |
| **Quest levels and quest bosses** | not controlled yet | The monsters come from fixed maps and hard-coded numbers, e.g. the Skeleton King's escort is 30 |
| **Summons, traps and events** | not controlled | Separate code per object |

**Multiplayer:** the game is a lockstep simulation, so every player of one game must use the same values
(and the same exe). A different value on one machine will desync the game.

**To get The Hell 4 behaviour back** for a comparison: `HorrorSpawnDivisor 30`, `HorrorPackMin 3`,
`HorrorPackMax 5`, `HorrorBossPackMax 15`, `HorrorChampionsMin 2`, `HorrorChampionsMax 4`,
`HorrorMonsterDamage 100`.

### Main menu

`set HorrorMainMenu on` (the default) gives a three-button main menu: **Single Player**, **Multi Player**
and **Exit**. Coliseum, Outbreak, Dark Campaign and the separate "Classic Diablo" button are not offered.
Single Player and Multi Player run the normal *The Hell 4* game (game mode list, classes, traits, game
changers). `off` brings the stock menu back.

### Clutter and rules that are switched off

| Choice | Setting | Default now |
|---|---|---|
| Monster health bars, floating damage / XP / regeneration numbers, all floating text, monsters-left counter, stun bar, minimap object marks | `showMonsterHealthBar`, `showInflictedDamage`, `showReceivedDamage`, `showCombatExp`, `showPercentExpGain`, `showHPRegen`, `showMPRegen`, `showCombatText`, `DisplayMonstersLeft`, `ShowMonsterStunThreshold`, `ShowObjectsOnMiniMap` | all off (the numbers on the life and mana orbs, extra HP bars and highlighted summons are untouched) |
| See monsters only within 3 tiles | `lovecraft` | on |
| Original palettes | `original_palettes` | on |
| Town and nature effects | `HorrorNatureEffects` (fireflies, dust motes, embers, flames, town weather), `TreeSway`, `SunRays`, `CloudShadows`, `WetGround`, `ColdBreath`, `GrassBlades`, and the fixed ground mist | all off. Snowfall is left alone: it belongs to the Ice Age Game Changer |
| Nine difficulties | `HorrorThreeDifficulties` | three (the names are still Horror, Purgatory, Doom) |
| A difficulty to choose | `HorrorOneDifficulty` | no *Select Difficulty* screen (2026-12-02): every new game, alone or hosted, is on **Horror**. Before, single player listed only the difficulties the hero had unlocked (a new hero: Horror; beating Uber Diablo opened the next) and multiplayer listed all three, gated by level (Purgatory 20, Doom 35). Monsters gain 15 levels per difficulty, so with this on the monsters and item tiers of the later ones do not come up; `off` brings the screen back. Saved games keep their own difficulty |
| Battle mode and running | `HorrorWalkOnly` | no running in dungeons; **jogging in town still works**. The Monk's Battle Trance spell keeps its speed |
| Lockdown ("Vise") | `HorrorNoLockdown` | on = you can leave a level, open a town portal and save while monsters are awake, in quest areas too (same as the Easy mode) |
| Game modes | `HorrorTwoModes` | two questions in place of the list (2026-12-02): **Roguelike** or **Realtime**, then **Normal** or **Hardcore** (permanent death). See *Roguelike or Realtime, Normal or Hardcore* below. ("Horror" remains the name of the first difficulty) |

The rest is as in *The Hell 4*: perks, synergies, Game Changers, traits (turned down, see below),
class loot, Adria, Griswold, Cain, Wirt, stash tabs, sigils, the item pool, quests and the rest.

**Multiplayer:** `lovecraft` and the weather and effect switches change what the game simulates, so
every player of one game needs the same values.

### View, controls, palettes and music

| Setting | Default | The Hell 4 | What it does |
|---|---|---|---|
| `DynamicZoom` | on | off | The mouse wheel zooms the world in (wheel up) and back out (wheel down). The UI never scales. You cannot zoom out past the normal view |
| `HorrorZoomViewWidth` | 640 | no limit | The tightest zoom shows this many game pixels of width. 640 is the original 640x480 Diablo screen, which is about x1.65 in a 1056-wide window and x3 at 1920 wide. A bigger number zooms less (800 is about x1.3 at 1056) |
| `HorrorAltItemsOnly` | on | off | Holding Alt marks only items on the ground. No chest, barrel or sarcophagus outlines, and no hit chance readout next to monsters. Doors, shrines and levers still get their Alt outline |
| `HorrorDurabilityWarningMinMax` | 7 | 0 | The damaged-item icons on the right edge of the screen (shown when an item's durability is 6 or less) and the floating "breaking!" text are skipped for gear that is fragile by nature: its own maximum durability is below this number **and** its type can roll that low. That is the casters' books, orbs and tomes (a Booklet of Black Magic rolls 2 to 10). A normal armour (types roll 13 and up) that wore down through repairs still warns. 0 = always warn |
| `original_palettes` | on | off | The dungeon colours. *The Hell 4* picks one of about 295 random palettes for every church level, 300 for the catacombs, 93 caves, 900 hell levels, 311 crypts and 166 abysses, and some are **purple**. On = the handful of original Diablo palettes per level type. This is about the dungeon walls and floors, not the character and monster colours |
| `OriginalMusic` | on | off | The original Diablo score, one track per level type, in good quality |
| `HorrorMusicFloors` | 2 | 0 | Music only on the last floors of each area, this many: with the extra floors that is Cathedral 5-6, Catacombs 12-13, Caves 17-18, Hell 21-22, Nest 25-26 and Crypt 29-30, plus the lair of Archbishop Lazarus. All other floors and side areas have ambience alone. 0 = music on every floor. The main menu is not affected |
| `HorrorTownThemeOnce` | on | off | The town theme plays once, when a new or saved game begins in town. Later visits to town have ambience alone. Off = the town has its music on every visit |
| `HorrorMusicGapSeconds` | 0 | 0 | Seconds of silence between two plays of a track inside the game (not in the main menu), filled by your ambient track. Each play then eases in over 2 seconds and out over the last 4. 0 = loop at once |
| `mapitem` | off | on | Dots for the items lying on the floor, on the map and the minimap. The other markers (the last monsters, chests in the modes that show them) are not affected |
| `HorrorMonsterCount` | off | on | The "monsters left" counter at the top right (Ironman, Survival, Outbreak, quest levels, or with `DisplayMonstersLeft`). The "In battle..." and "objects left" lines are not affected |
| `HorrorWoundWords` | on | off | Monsters show how wounded they are instead of hit points, in the info box at the bottom and on the bar at the top of the screen (which keeps its red fill): **Healthy** above 70 % of their life, **Injured** from 70 %, **Badly Wounded** from 50 %, **Near Death** from 30 %, **Basically Dead** from 5 %. Your own summons still show numbers |

Music credits (from the readme of *The Hell 4*): **Additional Music** — Raphael Reed, Kirill Polyanskiy,
Ben Wallace, Christopher Purnell, Julian Culme-Seymour, Alex Trz. **Sound Design & Audio Engineering** —
Mordor. The readme does not say which person made which track. The original Diablo score is by Matt Uelmen.

### Accuracy, damage and Dexterity

The idea: a fair one-on-one should always give you a fighting chance, so you **never miss** and you hit harder. The danger comes from a monster of a higher level than you, or from
being crowded and surrounded. Dexterity does not decide whether you hit; it makes monsters miss you and your arrows hurt.

| Setting | Default | The Hell 4 | What it does |
|---|---|---|---|
| `HorrorMinHitChance` | 100 | 5 | The lowest chance, in percent, for you to hit a monster. 100 = you never miss a plain monster. **First difficulty only** unless `HorrorMinHitChanceAll` is on. Special monsters keep their hand-made hit caps (for example the Hidden and the Corrupt Paladin), and trait penalties (Frenzied, Zealot) keep theirs. Works for melee, arrows and spells |
| `HorrorMinHitChanceAll` | off | n/a | On = the minimum hit chance also on Purgatory and Doom |
| `HorrorPlayerDamage` | 150 | 100 | The damage you deal to monsters, in percent: melee, arrows and spells (not thorns or summons). Monsters deal 140% (`HorrorMonsterDamage`) |
| `HorrorDexDodge` | 3 | 0 | Percentage points off a monster's chance to hit you, per 10 Dexterity, for melee and arrows (not spells). On top of the armour class that Dexterity already gives (1 per 5). Dexterity 30 = 9 points, 100 = 30. A monster always keeps its minimum chance (melee 20%, arrows 14%). The monster hit chance in the tooltip counts it too |
| `HorrorDexRangedDamage` | 4 | 0 | Percent more damage for your arrows and bullets, per 10 Dexterity: Dexterity 30 = +12%, 100 = +40%. Spells are not changed |

How the hit chance is worked out (melee): `Dexterity + character level + class bonus (Warrior 40, Rogue 55, Monk 50,
Savage 45, Archer and Mage 30) + item to-hit - monster armour class`, then cut to between 5% and 95% (80% for
bosses). Monster armour class gets +85 on Purgatory and +170 on Doom, so misses come back on the later
difficulties unless `HorrorMinHitChanceAll` is on. Not done: Dexterity for walking speed (it is tied to the animation and to multiplayer timing).

### Barrels

| Setting | Default | The Hell 4 | What it does |
|---|---|---|---|
| `HorrorShootBarrels` | on | off | Click a barrel with a bow (or pistol) in hand and the hero shoots it from where she stands instead of walking up to it, and the arrow breaks it. Arrows and spells cast by a player break any barrel they fly into. (In the original game a barrel lets missiles fly straight over it, so nothing ever hit one: that is why a first version of this switch only fired at the barrel.) An exploding barrel still hurts everything within one tile of it, so shoot it from a distance. Every player of one game must use the same value |
| `HorrorTestBarrels` | off | n/a | Test helper: puts up to four barrels (exploding and with a drop) three tiles from the hero when a game starts, so shooting them can be tried at once. Tested 2026-11-22: a barrel shot from three tiles away exploded without hurting the hero |

### Local co-op on one PC (2-4 windows)

The game has no split-screen. Local co-op is **one window per player**, each a normal multiplayer player, tiled on the screen like split-screen and joined over the
PC's own network. Start it with `Horror Local Co-op.bat` (asks how many players) or `.\tools\local-coop.ps1 -Players 3`. The script header explains every option.

How to play: player 1 (top-left window) hosts (Multi Player, a hero, Local Area Network (UDP), Create Game). Every other window does the same up to the game list, selects
that game and presses OK. Click a window to give it the keyboard and mouse; the menus need the mouse or keyboard, a game controller plays once its window is in the game.
Quit the game in window 1 and every other window closes with it (`Horror Local Co-op.bat stop` closes them all at any time).

By default player 1 plays with keyboard and mouse and players 2, 3 and 4 with the first, second and third game controller (`-Pads -1,0,1,2`). **Every window has its own sound
effects; only window 1 plays music** (`-MusicAll` for music in all, `-Mute` for no sound at all in windows 2-4). Windows are borderless and fill the screen (`-Frame` keeps the
title bars, `-KeepTaskbar` leaves the taskbar free).

**The watchdog (the "container").** The launcher keeps running behind the windows and checks about five times a second:

- **Tiles:** a window that was moved or resized (Win+arrows, Alt+Space ...) is put back on its tile.
- **Focus lock, window by window:** as soon as a window of players 2-4 is *in the game* (the game writes `game loop: start` and `game loop: end` to its `horror.log`; the launcher reads
  them) it is switched off for the mouse and keyboard and the focus goes to window 1. A misclick on a controller player's window then cannot take the keyboard and mouse from player 1
  (the click does nothing and the focus stays or returns to window 1). A window that is still in its menus (hero choice, joining) stays clickable, so you can click through the menus of
  every window; window 1 is never switched off. Another program (Discord, a browser ...) can still have the focus: the watchdog leaves it alone, and window 1 gets it back when you click
  a game window. (The first version waited until *all* windows were in the game, so with four windows open and only two used it never locked.)
- **The lock lifts by itself** when a window leaves the game (death screen, menu) and comes back when it is in again.
- **Scroll Lock** is the escape hotkey: it switches the lock off or on (a low beep = free, a high beep = locked). `-NoLock` never locks.
- At the start window 1 gets the focus and it is checked and retried until it really has it. This happens after the launcher's own console window has hidden itself: hiding it hands the
  focus to the next window in line, which used to be the last game window (the first version made you click window 1 before you could use it). `coop\watchdog.txt` shows what the watchdog thinks (locked, which windows are in the game).
- Not built: hiding windows 2-4 from the taskbar.

Each window is its own copy of the game in `coop\p1` ... `coop\p4`: the program is refreshed from the game folder at every start, the two big data files are **hard links** (no
second copy on the disk), the `config.ini` is made from the one in the game folder at every start plus the lines below, and **heroes and saves are separate per window** (a hero
made in window 2 lives in `coop\p2`). Windows asks about the firewall the first time each copy opens its network, one question per window: "Allow access".

The settings the launcher writes into each copy's `config.ini` (you normally never touch them):

| Setting | Default | What it does |
|---|---|---|
| `HorrorMultiInstance` | off | Lets several copies of the game run at the same time (*The Hell 4* refuses a second window). It also switches on what several windows need: no mouse clipping to one window, no slowing down of a window in the background, and the keyboard (Shift, Alt+Enter) and menu pad keys only count in the window in front |
| `HorrorNetSlot` | 0 | 0 = the normal network ports (UDP 6111 and 6112). 1 to 9 = this copy listens on 6111+10x and 6112+10x instead, so it can live on a PC that already hosts. **Only slot 0 can host**: broadcasts go to 6111, where the host listens. The ports are changed in memory in the closed network file `Standard.sn2` (never on disk), and only if the code there is the expected one; `horror.log` says what happened |
| `HorrorControllerSlot` | 0 | Which game controller (XInput 0-3) this copy reads. -1 = none (keyboard and mouse). 0 = the first pad, as in *The Hell 4* |
| `HorrorNoMusic` | off | No music in this copy, sound effects stay. The music volume that the game keeps for all copies is not overwritten by such a copy |
| `HorrorWindowX`, `HorrorWindowY` | not set | Where this copy opens its window, in screen pixels. With them the window also has exactly the size of `screenwidth` x `screenheight` and does not remember or save a position |
| `HorrorBorderless` | off | No title bar or frame |

What was tested (2026-11-21, 2 and 4 windows, one PC): two windows joined one game over UDP and heroes walked in both directions in both windows; a virtual Xbox pad in slot 0
moved only the window set to pad 0 while the keyboard window ignored it, and the other window showed the walk live; four windows tile 2x2 and draw their menus; quitting window 1
closes the others; per-process audio meters showed music in window 1 only and a menu sound effect in window 2; the watchdog (lock on when both windows were in the game, a click on
the locked window did nothing, a foreign program kept the focus, Scroll Lock switched the lock off and on, a moved window came back to its tile); started through the .bat with 3
windows, window 1 had the focus without a click, and with windows 1 and 2 in the game and window 3 still at its menu, window 2 ignored a click (focus stayed on window 1) while window 3's
menu stayed clickable. Not tested: players 3 and 4 actually
joining (same code as player 2, ports 6131/6132 and 6141/6142), fighting, going down a level, a long session, and a real (not virtual) pad. With one mouse, the menus of windows 2-4
are done with that mouse. The menus draw their pointer away from the real mouse by half the difference between the window and the 640x480 menu, so aim at what you see.

### Experiment: Classic as the base game (off, probably a dead end)

`set HorrorClassicBase on` makes both play buttons start Classic. It works, but **Classic is a frozen
copy of vanilla Diablo**: none of the content *The Hell 4* added for its extra classes (items, skills,
perks, drops) exists there, so the extra classes would be hollow. The plan is therefore to start from the
normal game and switch things *off* instead. The experiment stays in the code, off.

What it does when on:

- Both **Single Player** and **Multi Player** start the **Classic** rule set (the original Diablo layout,
  quests, items and monsters that *The Hell 4* ships as "Classic Diablo").
- New hero: you pick from **all six classes of *The Hell 4*, their subclasses and specialisations, and the traits**.
  There is no game mode screen (the mode is fixed) and no Game Changers screen. Name comes last.
- Classic heroes are kept in their own save files: single player `dhcls_N.ksv`, multiplayer
  `dhclm_N.kmv` (folder `dh_save_cls`). Old *The Hell 4* heroes are not shown.
- Multiplayer uses the same lobby as before. It already separates games by game mode, so a Classic game
  is only joinable by Classic heroes on the same build.

**Not checked yet (nobody has played these):** Classic multiplayer start-to-finish with two machines,
and every class and subclass inside the Classic rules. *The Hell 4* never offered that combination, so
expect some classes to have rough edges (starting stats, skills, items). Report them one by one.

### Names, the title logo and file names

The game is called **Diablo: The Horror** everywhere the player can see it. What changed (2026-11-22):

- **Title graphic:** the menus show Diablo's own flaming logo again, from your `DIABDAT.MPQ`: `ui_art\logo.pcx` (550x216, 15 animation frames) on the main menu and `ui_art\smlogo.pcx` (390x154) on the hero screens. `HorrorOriginalLogo`
  (default on; off = the mod's own "THE HELL IV" picture, which still sits in the data file). The main menu's logo area is taller than before and its three buttons sit lower to make room for it.
- **Program and data files:** `TH4.exe` is `DH.exe`, `TH4data.mor` is `DHdata.mor` (and the language files `TH4loc_xx.mor` are `DHloc_xx.mor`). The data file is the one from *The Hell 4*: copy `TH4data.mor` from that
  install and give it the new name `DHdata.mor`. (Your real *The Hell 4* install is not touched by any of this.)
- **Saves:** `th4sp_N.ssv` is `dhsp_N.ssv`, multiplayer `dhmp_N.msv`, and so on; the save folders `th4_save_*` are `dh_save_*`. Heroes from a copy of
  *The Hell 4* are not found under the new names (rename their files the same way if you want them).
- **Window and strings:** window title and Windows program description "Diablo: The Horror", the window class (`THEHORROR`), the single-instance event, the chat version text ("Diablo: The Horror, v0.774"), the "The Hell ..." texts
  in the error dialogs, the join messages and the Help screen, in every language file. Debug log and dump names (`DH_*.log`, `DhCrashDump.dmp`) and their `DH_...` switches.
- **Source files:** `TheHell_4.sln` is `TheHorror.sln`, `thehell3.vcxproj` is `thehorror.vcxproj`, `thehell4.rc` is `thehorror.rc`, `thehell4.res` is `thehorror.res`. `thehell2.cpp`, `thehell1.rc` and `TH1dll.cpp` keep their names (they are
  the older *The Hell* 1-3 files, not "The Hell 4").
- **Deliberately left as it is:** the comments in the source (the `(th4)` tags mark what the original author added, and `(The Hell 4: n)` is the original's setting next to ours: history and credit), the unique item
  "The Hell Walker's Armsteel" and "Medammu the Hell Stone" (game content, not the game's name), `__README.txt` (the author's own file, kept as his terms ask), and the file name `ui_art\th4_logo_v1.pcx`, which is a name
  *inside* the data file.


### Classes: Specialists (2026-12-01)

Classes that were too strong or too alike for a slow, horror game are gone from the creation screens, and three of the old subclasses are now listed under another class. What the cut classes had (colors, voices, gear)
was not thrown away: see *What the cut classes left behind* below.

| Class screen (Specialists) | Subclasses now | Gone |
|---|---|---|
| **Fighters** (was *Warrior*) | Warrior, **Berserker** (was under Savage) | Inquisitor, Guardian, Templar |
| **Spellcasters** (was *Mage*) | Mage, Elementalist, Summoner (Demonologist, Necromancer, Beastmaster), Warlock, **Druid** (was under Savage) | none |
| **Martial Artists** (was *Monk*) | Monk, Kensei, Shugoki | Shinobi |
| **Rogues** | Thief (was *Rogue*), **Archer** (was under Archer) | Assassin, Iron Maiden, Gladiatrix, Trapper, Bombardier |
| ~~Archer~~ | no class of its own: Scout and Sharpshooter are gone | Scout, Sharpshooter |
| ~~Savage~~ | no class of its own | Savage, Executioner, all of Gladiator (Thraex, Murmillo, Dimachaerus, Secutor) |

- **Only the creation screens changed.** Nothing was deleted from the game's data: heroes already made as one of the removed classes still load and play as before, and the item and perk tables are untouched. The screens are in
  `thehorror.rc` (`SELCLASS_DIALOG3`, the `SELSUBCLASS_DIALOG_*` ones; the Archer, Savage and Gladiator dialogs are still there, unused). The same cuts are made in the Coliseum and Dark Campaign screens (Dark Campaign names: Warrior =
  Fallen Warrior / Bloodrager, Thief = Brigand / Poacher, Mage = Occultist / Diabolist / Shapeshifter, Monk = Apostate / Bloodblade / Oni).
- **Class names** (2026-12-01): the four buttons of the Specialists class screen are **Fighters, Spellcasters, Martial Artists, Rogues** (`SELCLASS_DIALOG3` in `thehorror.rc`, and their descriptions: `containerText` in
  `Hell.cpp`, string 1050); the subclass names keep their names (Warrior, Mage, Monk ...). The subclass of the *Rogues* that used to be called Rogue is **Thief** (`FullPlayerClasses`, `PlayerClasses`, the creation screens, the look
  and color lists); the item class group stays "Rogues". The Dark Campaign keeps its own names for the four (Warmonger, Heretic, Zealot, Renegade), and the Classic row keeps the original ones (Warrior, Rogue, Sorcerer, Monk).
  The *trait* called Thief (no light of your own, can put a lantern down, finds items in the dark) is a different thing and has kept its name, so a Thief can take the Thief trait.
- **A subclass under another class** (`Hell.cpp`, `HorrorScreenClass`, `HorrorSubclassClass`): picking the Archer on the Thief screen makes the hero a hero of the *Archer class* (the one the Classic *Rogue* has), and picking
  the Berserker on the Warrior screen or the Druid on the Mage screen makes a hero of the *Savage class*; the class follows the subclass, and stepping back from the traits lands on the Thief / Warrior / Mage screen again. Their
  stats, skills, items and sprites are those of the old class, only where you pick them changed. (The Druid is a Savage-class hero that casts spells, so his stats and sprites are not a mage's.)
- **Summoners** (`HorrorSummonBase`, default 1; The Hell 4: 3): a Demonologist, Necromancer or Beastmaster keeps 1 beast at spell level 1, and one more every second level (1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7), instead of 3, 4, 4, 5 ...
  up to 7. The "Max amount" line of the spell shows it. All players of a network game need the same value.
- **Classic vs Specialists:** the Classic row makes the *plain class of The Hell 4* (the Warrior, Archer = "Rogue", Mage = "Sorcerer", Monk) with no traits and the original colors. Their numbers are identical to the plain Warrior, Archer, Mage
  and Monk of Specialists; the Specialists route adds the choice of two traits and of the colors. The original Diablo numbers exist only in the separate Classic game mode.
- **Infravision** (the red glow of monsters seen through walls) stays as it is: you see them but cannot tell whether a wall is between you and them, which is part of the dread.

#### Traits, turned down (`HorrorTraitPercent`, default 40, 2026-12-01)

All traits are kept, but what they *give* is scaled to `HorrorTraitPercent` % of its number (0..100; The Hell 4: 100; every player of a network game needs the same value). Their penalties and the traits that are not a number
(a skill, a rule, a spell) are untouched. A hero keeps his two trait slots; only the benefit is smaller. The number lives in one place, `HorrorTrait( value )` in `Player.cpp`, which every site calls.

| Scaled (the number the trait gives) | at 40 % |
|---|---|
| **Gifted** +5 starting stats, +25 maximum stats; **Blue Blood** +10 starting | +2 / +10 / +4 |
| **Skilled** (clvl + clvl^2/150 to all stats), **Weird** (mana per level), **Vigorous** (+35 life), **Survivor** (2 x clvl life), **Domesticated** (+30), **Scrounger** (+50 gold find) | 40 % of each |
| **Heavy Handed**, **Iron Fisted**, **Rabid** (flat damage), **Nasty Disposition** (10 + clvl/3 and 25 + clvl/2) | 40 % of each |
| **Bouncer** +50 % (no bow), **Destroyer** +15 %, **Frenzied** +75 %, **Cautious** +30 % (shots from afar), **Point Blank** +30 % / +65 %, **Wild Sorcery** +30 % / +50 %, **Cleric** +50 % holy | +20 %, +6 %, +30 %, +12 %, +12 % / +26 %, +12 % / +20 %, +20 % |
| **Insensitive**, **Stoneform**, **Unshakable**, **Thick Skinned**, **Chromatic Skin**, **Resolute Guard** (resistances and armor by level) | 40 % of each |

The trait description in the hero screens says "(at 40% strength)" after the number it scales (`TraitIsScaled`, `Traits.cpp`; the other languages keep their old text, which is the full number). The character panel's damage line
for Bouncer, Destroyer and Frenzied shows the scaled number (`Main.cpp`).

#### What the cut classes left behind (2026-12-01)

- **Their colors:** the Look button used to skip the *Archer* and *Savage* looks, because they are the Thief's and the Warrior's sprites in other colors. They are offered again: **Archer** (the colors of the Archer, Scout,
  Sharpshooter and Trapper) and **Savage** (Savage, Berserker, Executioner, Thraex, Murmillo, Dimachaerus, Druid), each with its five extra colors. So every color a cut class wore can be picked on the
  appearance screen (on the sprites of its class). The Thief's list has the colors of the Assassin, Iron Maiden, Bombardier and Gladiatrix, the Warrior's those of the Inquisitor, Guardian and Templar, the Monk's those of the
  Shinobi. (The Secutor has no color list of its own in the game.)
- **Their voices:** two voice choices more, **Savage** and **Executioner** (the Voice button cycles 7 choices now, `HorrorVoiceKin`). Both speak with the Warrior's lines, plus the sounds the class had of its own:
  the **Executioner** has his own *hit sound (a heavy blow), death cry, fury shout and the lines said on first entering the Cathedral, Catacombs, Caves, Hell and the Nest* (`S_1123`, `S_1124`, `S_1125` ... `S_1129`), so he is a real voice of his own; the **Savage** differs only by his *war cry*
  (the fury shout, `S_1201` / `S_1202`; his hit and death sounds are the Warrior's). The Gladiators (Thraex, Murmillo, Dimachaerus, Secutor) and the Berserker have a fury shout of their own too and nothing else, so they
  are not offered (the Berserker, who is still playable, keeps his shout when the voice is *As your class*). The Assassin, Iron Maiden, Gladiatrix, Bombardier, Trapper, Scout, Sharpshooter, Inquisitor, Guardian, Templar and
  Shinobi had no sounds of their own at all (they used the Rogue's, Warrior's or Monk's), so there was nothing more to add. The class sound switches that use it: hit (`StartPlayerHit`), death, the level-entry lines
  (`Player.cpp`) and the fury shout (`Missile.cpp`).
- **Their gear:** every drop that was for one of the cut classes alone can now be worn by everyone *except the mages* (`IPCM_NON_MAGES`, `enums.h`; the tooltip reads "[for all but Mages]"): 866 base item rows, of which about
  half are the armor of the Inquisitor, Guardian, Templar and Gladiators (helms 149, shields 141, heavy armor 38, mid armor 31, light armor 18, gloves 23, boots 16), the rest weapons: swords 88, maces 66, bows 56, knives 50,
  claws 25, mallets 25, **bombs and flasks (the Bombardier's) 140**. So a Warrior can pick up and throw a Bombardier's flask, or wear an Inquisitor's helm.
  Left alone on purpose: **traps** (Trapper only, which nobody can pick any more: too strong), **pistols** (Guardian only: the *Pistoleer* trait still lets anyone use them), and rows that never drop (`ChanceToDrop` 0: unique items,
  set pieces, the "Griswold's ..." rows). Items shared with a class that is still there (e.g. the Thief's and Iron Maiden's, the Warrior's and Inquisitor's) are still that class's own.
  **Not seen in the game yet:** how a Warrior or a Monk looks swinging claws or throwing a flask (the animations are those of the item type, not of the class), and the item level / price balance of the opened gear.

### Appearance and Classic (2026-11-23)

How a hero is **drawn** is separate from what the hero **is**. A hero has a *look* (which sprites) and a *palette* (which coloring); both are saved in the hero file
and travel to the other players in multiplayer. Only the pictures change: attack timing, damage, skills and everything else still come from the hero's real class.

- **Where:** after the traits, a new screen *Choose Appearance* (`MSG_SELECT_APPEARANCE`, dialog `SELAPPEARANCE_DIALOG`). The hero is shown animated in true color over the left panel (the overlay code in
  `MenuPortrait.cpp`, `MenuPreview_*`). Buttons: **Look**, **Colors** (next palette of that look), **Armor** (light / medium / heavy: preview only, except that it picks the Dark Mage sprite), **Voice** (see below),
  **Continue**. In the menus a button is chosen with a click and then Return (or a double click). Classic-mode heroes of the old mode and Coliseum skip the screen, like the traits.
- **Looks:** your own, Warrior, Archer, Mage, Monk, Thief, Savage, and four humanoid monsters (the Archer and Savage looks are the colors of the classes that are gone, see Classes). A monster look follows the weapon the hero holds (the game's weapon set for it, `PAW_*`), so equipping something else changes the sprite:
  | look | one-handed things (mace, none, shield ...) | sword / sword and shield | bow | staff | axe |
  |---|---|---|---|---|---|
  | **Goatman** | mace Goatman (`GoatMace`) | mace | bow Goatman (`GoatBow`) | long mace Goatman (`Goat_Long_Mace`, 192 wide) | Goat Lord (`GoatLord`, 160 wide) |
  | **Skeleton** | axe Skeleton (`SkelAxe`) | sword and shield (`SkelSd`) | bow (`SkelBow`) | big axe Skeletal Knight (`skelbigax`, 160 wide) | big axe |
  | **Fallen One** | spear (`FalSpear`) | sword (`FalSword`) | spear (the `Falbow` creature is another animal and does not fit) | the big Fallen (`BigFall`) | the big Fallen |
  | **Dark Mage** | the Mage monster's sprites (`Mage`): the **armor** picks the colors: light = red robes, medium = the Cabalist's, heavy = the Magistrate as he is |||||
  (a shield, or a mace with a shield, counts as "sword and shield" for the Skeleton.) The monsters have no spell or block animation: spells use the Mage's cast (the others swing their weapon), a block uses the hit recovery. The Mage monster
  has no walk (its walk file is one empty frame), so the Dark Mage floats along in his stand animation. The Archer and Savage sprites are the Thief and Warrior in other colors; they were not offered for a while and are again since 2026-12-01
  (Archer = look 2, Savage = look 6), because their palette lists hold the colors of the classes that were cut. The palettes of a monster look are TRN files the monsters of that sprite set wear in the game (Goatman: Gray, Red, Beige, Night, Blood, Gloom, Hatred, Rage; Skeleton: Black, Bone,
  Blue, Crimson, Orange, Corpse; Fallen One: Pale, Red, Green, Carver, Evil, Dark, Blue, Yellow, Imp; Dark Mage: Crimson, Cabalist, Advocate, Magistrate, Adept); *Standard* is the Skeleton Warrior's coloring for the three small
  Skeletons, the sprite as it is for the rest. A look's sprites keep their own width (`HorrorLookMonsterPitch`).
- **Five more colors for every look:** after the palettes of its own, each look's Colors list ends with **Deep Blue, Poison, Black, White, Gold**. Each is a color table (`HorrorLookTintTable`) put over the plain sprite (the
  look's sprites without its standard palette). **Deep Blue, Poison, Black and White recolor only the clothing**: the colors that most of the palettes of The Hell 4 for that sprite set change (`ClothingOf` reads the TRN files of
  the set's palette list and takes the palette indices that half of them or more change), so skin, hair, metal and the rest stay. **Gold recolors everything.** A recolored color becomes the color of the chosen set that is as
  bright (the black outline stays). A color table can only point at colors the game's palette has, and the ramps the sprites use (indices 128..255, the same in every level) have no true green, so: Deep Blue = the pure blue ramp
  (with the pale end of the blue-grey one), Poison = the acid yellow-green ramp with dark olive, Black and White = the dark and light ends of the grey ramp, Gold = the tan / old gold ramp. They are saved as `lookPal` = the look's
  own palettes + 1..5, and `HorrorTestLookPal` takes them too.
- **How it works** (`HorrorLook.cpp`, the look hooks in `LoadPlayerGFX` / `SetPlrAnims` / `InitPlrGFXMem` in `Player.cpp`): the sprite files come from the look's class (or the monster); the coloring comes from the palette's subclass
  (the same TRN table as before) or the monster's TRN. The game takes every frame count from the real class and never from the files, and a file with fewer frames than that makes the hero drop back to standing, so **each look file is
  re-timed while it is loaded**: every direction is rebuilt with exactly the frame count of the real class (frames repeated or skipped evenly). The sprite widths (`AnimPitch*`) are the look's own: `SetPlrAnims` runs the class routine once
  more as the look's class (a monster's sprites are all 128 wide). The animation buffers are twice the size they were, so repeated frames fit; an animation that still does not fit, or that the look does not have (a Warrior has no claws),
  is the hero's own. The Druid and the Super Mutant / Enclave Soldier game changers always use their own sprites.
- **Voice:** the Voice button cycles *As your class*, **Warrior**, **Rogue**, **Sorcerer**, **Monk**, **Savage**, **Executioner** (the last two: the Warrior's lines with their own shout, death cry and entrance lines) and plays a grunt of the one chosen. The choice is saved with the hero (`Player::lookMisc[0]`: 0 = class, 1..4 the four sets, 5 Savage, 6 Executioner; `PlayerInfo.reserved[2]`) and sent to the
  other players. The game picks a voice line by the hero's class in some three hundred places; they all end in `PlayGlobalSound` / `PlayLocalSound` (`Engine.cpp`), which ask `HorrorVoiceRemap` (`HorrorLook.cpp`) for the same line of
  the chosen set. The four sets (`Sfx\Warrior\WariorNN.wav`, `Sfx\Rogue\RogueNN.wav`, `Sfx\Sorceror\MageNN.wav`, `Sfx\Monk\MonkNN.wav`) number their lines alike, so the line is found by its file name; a line the chosen set
  does not have stays the hero's own. In Single Player the chosen set is the one loaded (`LoadClassSoundEffect`). Quest and book speeches (the narrator) are not class voices and do not change.
- **Test keys** (config.ini, current hero only, not saved): `HorrorTestLook` 1..10 (Warrior, Archer, Mage, Monk, Rogue, Savage, Goatman, Skeleton, Dark Mage, Fallen One) and `HorrorTestPaw` (-1 off; 0..13 = pretend the hero holds that weapon set: 4 bow, 5 axe, 8 staff, 3 sword and shield) and `HorrorTestLookPal` (entry 1.. of that set's palette list).
- **Classic** (the row was called *Diablo: Hellfire* until 2026-12-01): the first class screen of the Normal modes has two rows, **Specialists >** (on top, called *The Hell 4 >* until 2026-12-01) and **Classic >**. *Specialists* opens the four classes (see Classes below). *Classic* opens **Warrior, Rogue,
  Sorcerer and the Hellfire Monk**, each with the banner picture of the original game (`ui_art\heros.pcx` from `DIABDAT.MPQ`, 180 x 304 = four pictures of 76 rows: Warrior, Rogue, Sorcerer; the Monk's is the fourth picture of Hellfire's `heros.pcx`, which is not part of
  the game folder, so that one picture is kept in `src\HorrorMonkBanner.h`). A hero made there ("Classic" in the code: `HorrorClassicHero`, `HorrorIsClassicHero`) is a Normal-mode hero of the plain class (the
  base subclass, no traits), drawn in the original colors (the "Original" entry of the class's color list), and it still passes the appearance screen. It is not the old Classic game mode (separate saves, original rules): that would need the hero
  list to show both save sets. The hero list shows the original banner for such a hero too (`HorrorIsClassicHero`).
  *Fix 2026-12-01:* the banners sat too low, more with each one (Rogue 3 rows, Sorcerer 6, Monk 9). The portrait window shows rows `id * 76` of its sheet, i.e. the pictures of `hero_pix.pcx` are 76 rows apart (measured from the
  jumps between its pictures: the strongest period is 76, offset 0, and the file is 180 x 28440), but the Classic sheet had been built with 79 rows per picture. It is 76 now (`STRIP` in `HorrorClassicBanner`, `HorrorLook.cpp`).

### Voice packs

Voices of your own for the heroes. Put Ogg Vorbis files in a folder of their own in the game folder:

```
voiceover\<name of the voice>\13_cant_use_that.ogg
                              69_hurt_1.ogg
```

The number at the start of a file name says which line it replaces; [`VOICELINES.md`](VOICELINES.md) lists them all. A line a
pack does not have stays the hero's own. Every folder with at least one such file is one more choice on the **Voice** button of
the appearance screen, under the folder's name. The choice is saved with the hero; the other players of a game hear it if they
have a folder of the same name. A file the game cannot play is skipped and noted in `horror.log`.

### Dark levels, the lantern, sight and shy monsters (2026-11-30)

The church and the catacombs are pitch black. A **lantern** (or a light radius item) is what lets you see. It replaces the torches of the build before.

- **Dark levels.** On the church and catacomb levels (and the crypt of Hellfire, which is built like them) you give off **no light at all**, not even on your own tile (a light radius of -1 means no light,
  `Lights.cpp` `DoLighting`). Light comes from a lantern, from light radius bonuses (items, perks: +4 gives a radius of 4), from fixed lights and from whatever else shines; `HorrorDarkGlow` gives a small glow back. The caves,
  hell, the nest and the town keep their light. Only your *light* is turned down, not your *vision* (the split the Thief already has). Your own hero stays faintly visible (`HorrorHeroDark`).
- **The lantern** is an item with its own inventory picture (1 x 2 cells, drawn for this mod: `HorrorLanternPic.h`), dropping like a bottle. A new hero starts with one, **full**. A hero who enters a game or loads a save without one is given one. It can be held in either
  hand together with any one-handed weapon or shield (not with a two-handed weapon or bow), and a held lantern occupies that hand like any item: bonuses for an empty hand do not apply.
- **Lighting it:** click a light source. Large ones (braziers, burning crosses) give `HorrorLanternLargeMinutes` and stay lit. Small ones (candles, wall and floor torches, skull fires) give `HorrorLanternSmallMinutes` and
  go out for good (sprite stays, dim and still; saved with the level, sent to the other players). Time does not add up: the lantern is filled to what the source gives. A source that would give no more than is left is
  left alone. Without a lantern nothing happens but a line from your hero.
- **Its light:** `HorrorLanternPercent` % (40) of the normal radius with it in a hand (4 tiles for a plain hero), half that (2) when it is only carried: inventory, cursor or the other weapon set. In the stash it neither
  shines nor burns. No flicker. Light radius items raise it in proportion. The Thief gives off no light, as before (but can put a lantern down).
- **On the ground** a lit lantern lights the spot as if held, and burns at the same rate. A level you leave notes the time, so the lantern has burned on when you return (not across a save and load).
- **Fixed 2026-11-30:** no class could equip it. The game saw armor with no durability and took it for broken; the lantern now has no durability to lose (no red "broken" icon either). Lanterns in saved games work too.
- **Burning:** everywhere but in the town (where every lantern shines for free, see below), 20 ticks a second. The time left shows in the tooltip, your hero says when it is low (30 seconds) and when it goes out. It is saved with the item.
- **The meter** (`HorrorLanternMeter`; added 2026-12-01): the original game's progress bar (`ui_art\prog_bg.pcx`, `prog_fil.pcx`), shrunk to 91 x 15 and placed above the left end of the main panel, under the "Stats" button. It shows
  the longest any carried lantern still burns, out of what the best light source gives, and empties as it burns. It is there while you carry a lantern, and hidden under windows that reach down to it. It took the place of the line
  "My lantern is lit."; "burning low" and "gone out" are still said.
- **The sound** of filling it (`HorrorLanternSound`): a fire impact, 112.
- **Warm light** (`HorrorLanternWarmth`): `HorrorWarm.hlsl` tints the world pixels around every lit lantern toward orange (`dx_utility.cpp` `HorrorWarm_Present`). Black stays black, panels and text are untouched. It needs the
  shader path the flame halos use.
- **Sight** (`HorrorFogOfWar`). Only what is in a straight line of sight from your hero is drawn, explored or not: walls and closed doors hide what is behind them, monsters, items, objects and effects included (shadow
  casting over the sight-blocking tiles, 24 tiles far, from the tile you stand on and the one you are walking to). The walls facing what you see are drawn. Infravision still shows monsters through walls. Your own sight
  only, not your companions'. The automap is unchanged. Not in town.
- **You only find what you see** (every dungeon level). The mouse, the Alt names and item rings, and a controller's targets work only on tiles in sight and at most `HorrorSightLight` dark. Infravision shows monsters
  anyway; items and objects right next to you can be found by feel; the Thief's eyes still find items and objects in the dark. A monster in the dark can still be hit with Shift + click.
- **Shy monsters.** While a player on the level has a lantern burning (with more than ten seconds left), `HorrorShyPercent` % of the weak monsters (zombies, melee skeletons, scavengers, melee goatmen, fallen ones; never
  bosses, unique monsters, summons or anything hurt, and only between steps) **hesitate** when the lantern bearer is `HorrorShyNear` to `HorrorShyRange` tiles away: they stand and watch, and creep closer in every third
  window of three seconds. Closer, or once hurt, they fight as usual.
- **Multiplayer.** Each computer burns its own hero's lanterns and the ground lanterns it sees; what the others need (in hand, carried or dark, seconds left) goes out as `CMD_110_LANTERN` when it changes, once a second
  while burning. A dropped lantern's time can differ a little between computers. All players need the same lantern settings.
- **Torches of the previous build** left in a save crumble when used.

| Setting | Default | What it does |
|---|---|---|
| `HorrorDarkLevels` | on | The church, catacombs and crypt are dark without a lantern. Off = the old light everywhere |
| `HorrorDarkGlow` | 0 | Your light there with nothing that shines: 0 = none, 1..8 = a small glow |
| `HorrorHeroDark` | 12 | The darkest shade your own hero is drawn in (15 = invisible, -1 = always bright) |
| `HorrorSightLight` | 12 | How dark a tile may be for the mouse, Alt and controller to find what is on it (15 = anything) |
| `HorrorFogOfWar` | on | Walls and closed doors hide what is behind them |
| `HorrorLantern` | on | The lantern; light sources can be clicked |
| `HorrorLanternPercent` | 40 | Light with the lantern in a hand, percent of the normal radius (10..150) |
| `HorrorLanternLargeMinutes` / `HorrorLanternSmallMinutes` | 5 / 3 | Burn time from a large / small source (1..20) |
| `HorrorLanternWarmth` | 50 | Warm tint, 0 = white .. 100 = orange |
| `HorrorLanternMeter` | on | The fuel meter above the panel |
| `HorrorLanternSound` | 112 | The sound of filling the lantern: 111 / 112 fire impact, 109 / 110 fire bolt, 113 flame wave, 146 fire wall (0 = none) |
| `HorrorShyMonsters` | on | Weak monsters hesitate at the edge of a lantern's light |
| `HorrorShyPercent` | 60 | How many of the weak monsters are shy, in percent |
| `HorrorShyNear` / `HorrorShyRange` | 2 / 5 | They fight when you are closer than the first, hesitate up to the second (tiles) |

### Escape menu, menu title and mana color (2026-11-30)

- **Network games:** in a dungeon the escape menu used to offer only *Setup* (the others were disabled and drawn black). With `HorrorNoLockdown` on, *New Game* and *Quit* now work in the dungeon, as in Diablo; a dead
  hero still has to restart in town first. Entries that cannot be chosen are drawn dim instead of black (`menu.cpp`, `MenuEngine.cpp`).
- **Title in the in-game menu:** the original `Data\Diabsmal.CEL`, read from `DIABDAT.MPQ`, in single player and network games (`HorrorOriginalLogo`).
- **Mana is blue** again: the globe (`set panel on`) and the potions (`set potion on`, the original potion pictures). Both are now the defaults.

### The dim town, and no early bosses (2026-11-30)

**The town** (`HorrorTownLight`, 45 % of daylight). Tristram is held dim, to the exposure of the reference screenshot, with a slightly cool shade; lit windows and the light from doorways and the forge keep more of their
glow. **Every lantern shines in town, lit or not, and burns nothing there**: carried 2 tiles, in a hand 4, restoring the daylight around it with the warm tint, so a new hero meets the lantern at once. A lit lantern keeps
its time. Both the darkness and the town lantern light are drawn by the shader pass (`HorrorWarm.hlsl`), so panels and text are untouched, and the game's own town day and night is replaced (its sounds still follow the
clock). Sun rays and cloud shadows are off while the town is dim. 100 = the town of The Hell 4, with its day and night, where lanterns show nothing. Display modes without shaders keep the old town.

**No early bosses** (`HorrorNoEarlyBosses`). No named monsters on the first floor of any area: Cathedral 1, Catacombs 1, Caves 1, Hell 1, Nest 1, Crypt 1. Champions are not counted as bosses and still appear. Quests that
brought a boss there, or too early, are moved:

| Quest | The Hell 4 | Now |
|---|---|---|
| The Butcher | Cathedral 1 | Cathedral 3 (the new floor; floor 3 without extra floors) |
| Warlord of Blood | Hell 1 | Hell 2 |
| The Cursed Blade (its entrance; swaps with the Warlord) | Hell 2 | Hell 1 |
| Skeleton King, network games | Crypt 1 | Crypt 2 |

This takes effect in new games. A saved game moves a quest only if the hero has been to neither floor. The Dark Campaign is unchanged. Boss areas reached through an entrance on a first floor (their own map) keep their
bosses. All players of a network game need the same setting. Code: `HorrorFloors.cpp` (`HorrorMoveEarlyQuests`, `HorrorIsFirstFloor`), `Monster.cpp` (`LoadBossesOnLevel`).

### Sound: footsteps, music, ambient tracks, creatures from afar (2026-11-29/30)

All of it in `HorrorSound.cpp`.

- **Footsteps** were never removed from the code: the switch `PlayerRunningSounds` reads as off when `config.ini` has no such line. While it is off, `HorrorFootsteps` (percent, default 50) plays the original game's step.
- **Music** (changed 2026-11-30) means the end is near: only the last `HorrorMusicFloors` floors of each area play it, and the lair of Lazarus; there it loops. The town theme plays once when a game starts in town (a new game or a
  save loaded from the main menu; not a save loaded from inside the game). Scripted music (the main menu, the ending) is unchanged.
- **Ambient tracks.** Put `.ogg` files into the folder `ambient` next to `DH.exe`: `town.ogg`, `cathedral.ogg`, `catacombs.ogg`, `caves.ogg`, `hell.ogg`, `nest.ogg`, `crypt.ogg`, and if wanted one for a single floor,
  `level07.ogg` (the floor number the game shows, 01..30). Wherever no music plays, the place's track loops, fading in, and fading out when music begins or you walk into a place with another track. It follows the music
  volume (so music switched off silences it too). The game's own ambient loops play underneath, and are all you hear on a floor without a file.
- **The room around you** (`HorrorRoomWet`, `HorrorRoomDry`; added 2026-11-30, wet and dry 2026-12-01). On every level but the town, each sound the game plays (footsteps, voices, spoken lines, spells, monsters, doors, items;
  not the menu's clicks, music or ambient loops) gets an echo of about 1.6 seconds: a second sound holding only the reverb, played beside the original. The wet is that reverb's strength (100 = as much energy as the sound itself);
  the dry turns the sound itself down, so that it sits back in the reverb. Distance and the volume setting act on both. Each echo is computed the first time its sound is heard (about a millisecond; some tens of them for the
  longest speech) and kept, up to 24 MB. A change to either setting needs a restart of the game.
- **Your hero's voice** (2026-12-01): the lines and cries of the playable characters get no reverb, the dry setting does not apply to them, and they play at `HorrorVoiceVolume` % of their loudness, in town as well. Townspeople and
  monsters who speak keep the reverb.
- **Creatures from afar.** Every monster of a level exists from the moment you enter it. About every `HorrorLurkSounds` seconds one that is 9 tiles or more away (no boss) is heard: its attack or special sound (the game
  has no idle or footstep sounds for monsters; the hit and death sounds are not used), panned to its side, quiet, and mostly echo: a reverb computed from the sound itself, muffled and in stereo, in three steps (under 20
  tiles, under 40, farther), each longer (about 3, 4 and 5 seconds), duller and with less of the direct sound (changed 2026-11-30). No extra sound files are needed.
- Only creatures of the level are heard, so the dungeon sounds like what lives in it.

| Setting | Default | What it does |
|---|---|---|
| `HorrorFootsteps` | 50 | Footsteps, percent of the original loudness (0 = none) |
| `HorrorAmbientVolume` | 100 | The ambient tracks, percent of the music volume (0 = off) |
| `HorrorLurkSounds` | 9 | Seconds between two creatures heard from afar, on average (0 = never) |
| `HorrorLurkVolume` | 100 | Their loudness, percent |
| `HorrorLurkReverb` | 100 | Their reverb, percent (0 = none, up to 200) |
| `HorrorRoomWet` | 100 | Reverb on every sound in the dungeons, percent of the sound's own strength (0 = no reverb, 200 = 6 dB more, up to 400) |
| `HorrorRoomDry` | 50 | The sounds themselves in the dungeons, percent of their usual loudness (100 = unchanged, 50 = 6 dB down, 0 = reverb only) |
| `HorrorVoiceVolume` | 70 | Your heroes' own voices, percent of their loudness (100 = unchanged, 70 = 3 dB down) |

### Wandering monsters and extra floors (2026-11-29)

**Wanderers** (`HorrorDark.cpp`, `HorrorWander`). The game creates every monster of a level when you enter it; they sleep until they see a player. Now `HorrorWanderers` % of the ordinary sleepers stroll: three to fourteen
tiles one way (bending around what is in the way), a rest of about three seconds, another way. `HorrorDoorOpeners` % of those get the door opening ability the engine already had, open the door ahead of them, and keep the
ability when they chase you. They stay 7 tiles clear of every stairway. Left standing: bosses and their packs, summons, quest levels, gargoyle statues, invisible lurkers and anything that has no walk. Which monsters wander
is fixed by their slot and the level's layout seed, and the steps use the game's synchronized random numbers, as the AI does. A player who joins a network game late may see strollers jump to their right place.

**Hunters** (`HorrorDark.cpp`, `HorrorHuntSeconds`; added 2026-12-01). Wanderers drift at random and keep away from stairs, so a hero who stood still could be left alone for good. Now, about every
`HorrorHuntSeconds` (half to one and a half times that, the first after the same wait), one ordinary monster that has not noticed anyone sets out for a hero on the level: one of the six nearest by the way on foot, at least
8 steps off. It follows the way round the walls, opens doors (all hunters can), ignores the stairway distance, and walks until it sees the hero, when its own AI takes over; if it loses sight it goes on looking. A monster
that is wedged for long gives up and another is sent later. Nobody comes in town or on quest levels, from behind walls that have no way through (levers, sealed rooms), or once no ordinary monster is left; bosses, their packs,
statues, lurkers and Diablo stay where they are. In a network game the computer of the first hero on the level chooses and tells the others (`CMD_111_HUNT`), so all players need this build and the same setting. Hunts are
not saved: a level entered again starts afresh. The first 40 of a session are noted in `horror.log`.

**Extra floors** (`HorrorFloors.cpp`, `HorrorExtraFloors`).

| Area | Floors, top to bottom (internal number) | Shown as |
|---|---|---|
| Cathedral | 1, 2, **new (122)**, 3, **new (123)**, 4 | 1 - 6 |
| Catacombs | 5, **new (124)**, 6, **new (125)**, 7, **new (126)**, 8 | 7 - 13 |
| Caves | 9, 10, **new (119)**, 11, 12 | 14 - 18 |
| Hell | 13 - 16 | 19 - 22 |
| Nest / Crypt | 17 - 20 / 21 - 24 | 23 - 26 / 27 - 30 |

- A new floor is built like the floor above it: same area, same difficulty level, so the same kinds of monsters and items. It has its own random layout. Its quests, set pieces and named bosses are not on it (they stay where they
  were; only the Butcher is moved to the new Cathedral 3); it gets two champion packs more.
- Quests, town entrances, shortcuts and the return from quest levels are unchanged. Ironman / nightmare "save here" floors stay the old ones.
- Heroes saved before can use their game: walking down from floor 2 now leads to the new floor, which is made fresh.
- The five free floor numbers 122-126 are used up (the game allows 127 in all). The sixth is Dark Campaign mission 11's floor (119); that mode gets it back as it was when it is played.
- Network games: all players need the same `HorrorExtraFloors`.
- If the dial is turned off while a hero stands on a new floor, the stairs there lead to the old floors above and below.

| Setting | Default | What it does |
|---|---|---|
| `HorrorWanderers` | 50 | Percent of the sleeping monsters that stroll about (0 = none) |
| `HorrorDoorOpeners` | 30 | Percent of those that can open doors |
| `HorrorHuntSeconds` | 60 | About this often a monster sets out to find a hero on the level, in seconds (0 = never) |
| `HorrorExtraFloors` | on | Cathedral 6, catacombs 7, caves 5 floors |

### Roguelike or Realtime, Normal or Hardcore (2026-12-02)

Hero creation asks two things, one screen each, between the appearance screen and the Game Changers:

| Screen | Choice | What it means |
|---|---|---|
| Select Game Mode | **Roguelike** | Turn-based: the world moves only while your hero does something (below). Single player only |
| | **Realtime** | The game as Diablo plays it. This is the mode that was called *Normal* |
| Normal or Hardcore | **Normal** | Death is not the end |
| | **Hardcore** | Permanent death: after dying, the menu offers only *Murder Hero*, which erases the character. In single player the menu's Save, New Game, Load and Quit are locked while monsters are after you (as The Hell 4's Hardcore does; `HorrorNoLockdown` does not lift this one) |

Any mode goes with either answer, and all four play by the same rules, those of *The Hell 4*'s Normal. **Hardcore changes nothing but death.** *The Hell 4*'s Hardcore mode (called *Roguelike* here before) also differed in
smaller ways: how often monsters block, the damage of their elemental arrows, the numbers of the Butcher and the Skeleton King, how often gargoyles retreat, a few seconds of safety after changing levels, the sigil drop rate,
the Serenity perk and the list of Game Changers. None of that comes with the new choice.

- **Older heroes:** one made as *Roguelike* before is now Roguelike, Normal: **no longer permanent death**. One made as *Normal* is Realtime, Normal.
- **Multiplayer** offers Realtime alone on the first screen, and both answers on the second.
- The hero list shows *Roguelike* or *Realtime*, with *HC* after it for Hardcore.
- Both answers are kept in the hero file, in a byte that was free (`Player::horrorStyle`, `PlayerInfo.reserved[3]`). With `HorrorTwoModes off` the game mode list of *The Hell 4* comes back for new heroes.

### Turn-based play: the Roguelike heroes (2026-12-02)

The world moves only while your hero does something, and stands still while he does not: the way David Brevik first drew Diablo, before it became real time. Every hero created as **Roguelike** plays this way. In `config.ini`, `HorrorTurnBased 0`
turns it off for everyone and `2` turns it on for every single player hero (start the game again after a change). Single player only; the town stays real time. The game still counts 20 ticks a second and simply leaves a tick out when
nothing calls for one (`HorrorTurn.cpp`, `GameLogic` in `Main.cpp`).

**Time passes** while you

- walk, attack, cast, block or reel from a blow, and when you pick something up;
- press the **wait key, the period** (`.`): a tap lets about one step's worth of time pass (0.4 s), holding it waits on;
- drink a potion or elixir, read a book, open or close a door, open a chest or sarcophagus, use a shrine or a flame, or push a monster with Telekinesis: 0.4 s each, so a belt cannot be emptied between two blows;
- have arrows or spells of your own still on the way (3 s at the most), **only with `HorrorTurnOwnShots` on**. It is **off** (2026-12-02): your shots hang in the air with everything else and move
  only when you act or wait. With it on, a miss gave the monsters free swings while the arrow flew to a wall; letting the shot arrive while they stood still would have taken away their chance to step aside. This way arrows
  and monsters only ever move together, as in real time;
- arrive on a level (half a second).

**While it stands still** nothing of the world moves: monsters, their arrows and spells in mid air (step aside), objects and traps, your cooldowns, regeneration and timed spells, the fuel of your lanterns, the monsters that
hunt you. The cursor, the panels, light and all sound go on: music, ambient tracks and the creatures heard from afar. The smoothing of movement between ticks is off then, so nothing creeps.

**A walk ends when a monster comes into view** (one not seen during the last 2 s of world time). An attack you ordered goes on. Click again to walk on.

**Free**, taking no time: the inventory, changing gear and weapon sets, arranging the belt, dropping things, spending stat and perk points, looking at panels and the map.

| Setting | Default | What it does |
|---|---|---|
| `HorrorTurnBased` | 1 | 0 = never turn-based, 1 = for Roguelike heroes, 2 = for every single player hero |
| `HorrorTurnWaitKey` | 190 | The wait key, as a Windows virtual key code (190 = the period; 0 = none) |
| `HorrorTurnItemTicks` | 8 | Time taken by what happens at once (potion, door ...), in ticks (20 = a second; 0 = none) |
| `HorrorTurnOwnShots` | off | On: your arrows and spells fly on until they are done. Off: they hang in the air too |
| `HorrorTurnStopOnSight` | on | A walk ends when a monster comes into view |

**Known rough edges**, to judge by playing it:

- Changing gear costs nothing, so weapons can be swapped in the middle of a fight for free.
- A quest monster that is talking (Gharbad and the like) only goes on once you do something.
- Nothing is rebalanced: cooldowns, regeneration and spell durations are counted in world time as before.
- **A game controller does not work properly here** (found 2026-12-03 by reading the code, not tried with a pad): the sticks, aiming and attacks are read inside the part of the game that is left out while time stands still, so from a standstill a pad alone cannot set the hero walking or attacking. There is also no wait button on it.
- The logic that decides when time passes is checked by a console test with stand-ins for the game.

### horror.log

Every generated level appends one line to `horror.log` next to the exe, plus up to three lines showing
how a monster's damage was scaled:

```
  monster Zombie: damage up to 8 -> 14
level 2, difficulty 0, mode 1: free cells 2310, random monsters planned 25, monsters now 31 (6 before the random ones), champions 1, damage 175%
```

"Planned" is what the dials asked for; "monsters now" also counts quest monsters and bosses. If a level
looks wrong, this file shows what the game actually generated. Delete it any time.

## Where the code is

| What | File |
|---|---|
| The settings and their defaults | `src\Config.cpp` (search for `Horror`) and `src\vars.h` |
| Monster count, group size, champions, boss escorts, damage | `src\Monster.cpp` (`InitMonsters`, `LoadBossesOnLevel`, `CreateMonster`, `CreateBoss`; helper code just above `VaccinateMonster`) |
| Zero champions allowed | `src\thehell2.cpp` (`MakeChampions`) |
| Three-button main menu | `src\thehorror.rc` (`MAINMENU_DIALOG_HORROR`) and `src\Hell.cpp` (`UiMainMenuDialog`, `DialogMainMenu`) |
| Classic as the base, all classes and traits in the hero creation flow | `src\Hell.cpp` (the `MSG_SELECT_CLASS` ... `MSG_ENTER_NAME` cases), switch `HorrorClassicBase` in `src\Config.cpp` |
| Separate Classic multiplayer saves | `src\CharSlots.cpp` (`SaveArchiveName`) |
| Extra floors (stairs, numbering, names) | `src\HorrorFloors.cpp`; `CurDungeon` `+ 1` / `- 1` in `src\BaseQuests.cpp`, the floor table there |
| Roguelike or Realtime, Normal or Hardcore | `src\GameModes.cpp` (the two screens, permanent death, older heroes), `MSG_SELECT_DEATH` in `src\Hell.cpp`, `src\menu.cpp` (the death menu), `SavePlayerInfo` in `src\SaveInfo.cpp` |
| Voice packs | `src\HorrorVoicePack.cpp`; `PlayGlobalSound` / `PlayLocalSound` in `src\Engine.cpp` |
| The lantern's picture | `src\HorrorLanternPic.h`, `GetItemSprites` in `src\Item.cpp`, `InitItemsCELArrays` in `src\Main.cpp` |
| Turn-based play | `src\HorrorTurn.cpp` (when a tick runs); `GameLogic` in `src\Main.cpp`, `HorrorDarkStill` in `src\HorrorDark.cpp`, `PlayerInterfaceTick` in `src\Player.cpp`, `RightClickOnItem` in `src\Item.cpp`, `OperateObject` in `src\Object.cpp` |
| Footsteps, where the music plays, ambient tracks, creatures from afar | `src\HorrorSound.cpp`; `PlayMusic` in `src\SoundBuffer.cpp`, `HorrorIsLateFloor` in `src\HorrorFloors.cpp`, the ambient channel in `src\OggStream.cpp` |
| Light sources that light the lantern | `src\Object.cpp` (`HorrorUseLightSource`, `HorrorDouseLight`) |
| Warm lantern light | `src\HorrorWarm.hlsl`, `src\dx_utility.cpp` (`HorrorWarm_Present`) |
| Dark levels, the lantern (`CMD_110_LANTERN`), sight, shy monsters | `src\HorrorDark.cpp`; hooks in `src\Item.cpp` (`CalcCharParams`, `PutWeaponFromCursorToArm`, `RecreateItem`), `src\InventoryPanel.cpp` (`IsArmItemsCompatible`), `src\Draw.cpp` (cells out of sight), `src\Player.cpp`, `src\Monster.cpp`, `src\msg.cpp` (`On_LANTERN`), the Lantern row at the end of `src\BaseItems.cpp` |

Every change is marked `(horror)` in a comment.

## Building

```powershell
.\build-horror.ps1
```

This builds with whichever Visual Studio is installed (2019, 2022 or 2026) into the folder named in `personal.props`
(not in git; it also holds the path to `fxc.exe`). See `BUILD.md`.

## Left as they are

- Game Changers, perks, synergies, crafting, transmutation, power-ups and the stash of *The Hell 4* are untouched.
- Quest levels place their monsters from fixed maps (`.dun` files inside the data file); the monster dials do not reach them.
- Friendly escorts in the Dark Campaign are created like uniques and so get the damage dial too.
