# Hero voice lines

Every line the player characters can speak in this game, with the file name to give your recording.

## How to deliver a voice pack

```
voiceover\
  <PackName>\              e.g. voiceover\Gravedigger\
    13_cant_use_that.ogg
    14_no_room_1.ogg
    ...
```

- **One folder per voice.** The folder name is what the voice will be called in the game.
- **The number at the start of the file name is what counts** (`13`, `14B`, `96B`); the words after it are for you. Keep the names below and nothing can go wrong.
- **Format:** Ogg Vorbis (`.ogg`), mono, 22050 or 44100 Hz. Trim the silence at both ends. Aim for the loudness of the original lines (peaks around -6 dB).
- **You do not need all of them.** A line your pack does not have stays the hero's own, as with the Voice choice that is there now. Section 1 and 2 are what you hear all the time.
- The new voice is on the **Voice** button of the appearance screen when you create a hero, under the folder's name.
- The folder `voiceover\reference` is never read as a pack.

## Hearing the originals

The original lines (what is said, and how long it takes) are the best guide. They are in `DIABDAT.MPQ` and the data file, under
`sfx\warrior`, `sfx\rogue`, `sfx\sorceror` and `sfx\monk`; extract them with any MPQ tool. The file number is the ID in the
tables (`Warior13.wav` = ID 13). "Mage" files are the Sorcerer.

The last column says which of the four original voices have the line: **W**arrior, **R**ogue, **S**orcerer, **M**onk. "Mage" files are the Sorcerer.


## 1. Everyday lines (record these first)

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 13 | `13_cant_use_that.ogg` | You try to use or equip something your stats do not allow. | W R S M |
| 14 | `14_no_room_1.ogg` | No room in the inventory (14, 14B and 14C: one of the three is picked). | W R S M |
| 14B | `14B_no_room_2.ogg` | No room in the inventory (second take). | W |
| 14C | `14C_no_room_3.ogg` | No room in the inventory (third take). | W |
| 27 | `27_not_here.ogg` | You try to cast a spell that is not allowed here (in town). | W R S M |
| 34 | `34_no_spell.ogg` | You press cast with no spell readied. | W R S M |
| 35 | `35_no_mana.ogg` | Not enough mana (or no charges / scrolls) for the spell. | W R S M |
| 37 | `37_not_yet.ogg` | The spell is still cooling down. | W R S |
| 43 | `43_cannot_yet.ogg` | You cannot leave or use the portal yet (the area is not cleared). | W R S M |

## 2. Pain, death and rage

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 69 | `69_hurt_1.ogg` | Taking a hit: a grunt (69 and 69B: one of the two is picked). Also when burned by another player. | W R S M |
| 69B | `69B_hurt_2.ogg` | Taking a hit: second grunt. | W R S M |
| 71 | `71_death.ogg` | Dying. | W S |
| 68 | `68_burning.ogg` | Standing in fire / being burned by an object. | W R S M |
| 70 | `70_fury_1.ogg` | Casting Fury (Savage, Monk voices). | S M |
| 71B | `71B_fury_1_rogue.ogg` | Casting Fury (Rogue voice). | R |
| 72 | `72_fury_2.ogg` | While Fury runs / ends. | W R S |

## 3. Entering a new area (the most atmospheric ones)

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 96 | `96_enter_cathedral.ogg` | The first time you go down into the Cathedral (warriors use 96B). This is the "sanctity of this place" moment. | R S M |
| 96B | `96B_enter_cathedral_b.ogg` | The same, the take the Warrior and Savage voices use. | W |
| 90 | `90_enter_catacombs.ogg` | The first time you reach the Catacombs (Warrior, Rogue voices). | W R |
| 91 | `91_enter_catacombs_b.ogg` | The first time you reach the Catacombs (Sorcerer, Monk voices). | S M |
| 98 | `98_enter_caves.ogg` | The first time you reach the Caves. | W R M |
| 99 | `99_enter_hell.ogg` | The first time you reach Hell. | W R S M |
| 92 | `92_enter_crypt.ogg` | The first time you reach the Crypt. | W R S M |

## 4. Quests, items and people

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 08 | `08_wounded_man.ogg` | Talking to the wounded townsman (Monk voice; the others use 47). | M |
| 47 | `47_wounded_man_b.ogg` | Talking to the wounded townsman. | W R S |
| 09 | `09_slain_hero.ogg` | Searching the body of a slain hero. | W R S M |
| 24 | `24_empty_chest.ogg` | Trying Ogden's chest. | W R S M |
| 29 | `29_quest_item.ogg` | Using one of the quest items. | W R S M |
| 46 | `46_found_note.ogg` | Picking up the map to the crypt, or a torn page of a note. | W R S M |
| 57 | `57_grimspike.ogg` | The scripted moment with Grimspike. | W R S |
| 81 | `81_cellar_cleared.ogg` | The infested cellar is cleared and the gates open. | W R S |
| 86 | `86_cursed_blade_a.ogg` | The cursed blade quest: first remark about the blade. | W R S M |
| 93 | `93_cursed_blade_b.ogg` | The cursed blade quest: the blade, later in the quest. | W R S M |
| 87 | `87_magic_rock.ogg` | Picking up the magic rock. | W R S M |
| 88 | `88_golden_elixir.ogg` | Picking up the golden elixir. | W R S M |
| 89 | `89_anvil.ogg` | Picking up the anvil. | W R S M |
| 49 | `49_cow_1.ogg` | Clicking the cows (first). | W R S M |
| 50 | `50_cow_2.ogg` | Clicking the cows (again). | W R S M |
| 52 | `52_cow_3.ogg` | Clicking the cows (once too often). | W R S M |

## 5. After a boss dies

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 80 | `80_kill_butcher.ogg` | After killing the Butcher. | W R S M |
| 82 | `82_kill_skeleton_king.ogg` | After killing the Skeleton King. | W R S M |
| 61 | `61_kill_gharbad.ogg` | After killing Gharbad the Weak. | W R S M |
| 62 | `62_kill_zhar.ogg` | After killing Zhar the Mad. | W R S M |
| 94 | `94_kill_warlord.ogg` | After killing the Warlord of Blood. | W R S M |
| 83 | `83_kill_lazarus.ogg` | After killing Archbishop Lazarus. | W R S M |
| 84 | `84_kill_andariel.ogg` | After killing Andariel. | W R S |
| 85 | `85_kill_izual.ogg` | After killing Izual. | W R S |
| 77 | `77_kill_hive_mother.ogg` | After killing the Hive Mother. | W R S |
| 58 | `58_kill_bloodhoof.ogg` | After killing Bloodhoof Twinaxe. | W R S |

## 6. Reading books aloud

The hero reads these books out loud. The full text is already in the source, at the line given.

| ID | Name your file | When it plays | Original voices |
|---|---|---|---|
| 01 | `01_book_bone_chamber.ogg` | Reading about the Chamber of Bone. Text: `src\structs_speech.cpp` line 241. | W R S M |
| 02 | `02_book_horazon_warning.ogg` | Reading Horazon's warning. Text: `src\structs_speech.cpp` line 365. | W R S |
| 03 | `03_book_horazon_binding.ogg` | Horazon's journal: binding a spirit. Text: `src\structs_speech.cpp` line 353. | W R S |
| 04 | `04_book_horazon_flame.ogg` | Horazon's journal: the creature of flame. Text: `src\structs_speech.cpp` line 349. | W R S |
| 05 | `05_book_incantation_1.ogg` | Reading an incantation. Text: `src\structs_speech.cpp` line 357. | W R S |
| 06 | `06_book_horazon_grimspike.ogg` | Horazon's journal: Grimspike. Text: `src\structs_speech.cpp` line 345. | W R S |
| 07 | `07_book_horazon_summoning.ogg` | Horazon's journal: something went wrong. Text: `src\structs_speech.cpp` line 361. | W R S |
| 10 | `10_book_gateway.ogg` | The book about the Gateway of Blood. Text: `src\structs_speech.cpp` line 242. | W R S M |
| 11 | `11_book_riddle.ogg` | The riddle in verse. Text: `src\structs_speech.cpp` line 243. | W R S M |
| 12 | `12_book_warlord.ogg` | The book about the armories of Hell. Text: `src\structs_speech.cpp` line 244. | W R S M |
| 54 | `54_spell_book_1.ogg` | Quest book, first Latin incantation. Text: `src\structs_speech.cpp` line 329. | W R S M |
| 55 | `55_spell_book_2.ogg` | Quest book, second incantation. Text: `src\structs_speech.cpp` line 330. | W R S M |
| 56 | `56_spell_book_3.ogg` | Quest book, third incantation. Text: `src\structs_speech.cpp` line 331. | W R S M |

## Not needed

These files come with the original voices, but nothing in the code of this game plays them by name, so you can skip them (a few may be leftovers of Diablo, or the extra takes 15/16):

`15`, `15B`, `15C`, `16`, `16B`, `16C`, `17`, `18`, `19`, `20`, `21`, `22`, `23`, `25`, `26`, `28`, `30`, `31`, `32`, `33`, `36`, `38`, `39`, `40`, `41`, `42`, `44`, `45`, `48`, `51`, `53`, `59`, `60`, `63`, `64`, `65`, `66`, `67`, `73`, `74`, `75`, `76`, `78`, `95B`, `95C`, `95D`, `95E`, `95F`, `97`, `100`, `101`, `102`

Short effect files outside the numbering (`...SL`, `...DC`, `Fury.wav`) are sound effects rather than lines.

