# Diablo: The Horror

A mod that brings back the creepy atmosphere of Diablo 1: a dark, slow, lonely dungeon where you carry your own light. It's also the first (AFAIK) mod to re-enable Diablo's original turn-based Roguelike gameplay.

It is built on the public source of *The Hell 4* (v0.774) by Mordor and team. **This project is not affiliated with the
The Hell team or with Blizzard Entertainment.** *The Hell 4* is theirs; you find them on their
[Patreon page](https://www.patreon.com/thmod). Diablo is Blizzard's.

**Status: finished, version 1.0.** No further work is planned. Do what you like with it (see *Permissions*).

**Comments? Requests? Bug fixes? <a href="https://discord.com/channels/1493728394297212988/1582938137041313874/1582938137041313874">Let me know on Discord</a>.**

<img src="press/gif1.gif">

## What is different

<img src="press/ui2.png">
<img src="press/ui1.png">

**Darkness**
- The church, the catacombs and the crypt are pitch black without a light. You carry a **lantern** and fill it at braziers
  and candles. A small meter shows the fuel left.
- Walls and closed doors hide what is behind them. You can only click what you can see.
- Weak monsters hesitate at the edge of your light.

**Danger**
- Far fewer monsters, hitting harder. Some stroll the level, some open doors, and now and then one comes looking for you.
- Monsters show their wounds in words, not hit points. No floating numbers, no monster counter, no items dotted on the map.
- No bosses on the first floor of an area. More floors: cathedral 6, catacombs 7, caves 5.

**Sound**
- Reverb in the dungeons, creatures heard from far off, footsteps.
- Music only on the last two floors of each area. Elsewhere it is quiet (or your own ambient tracks).


<img src="press/gif3.gif">

- **ROGUELIKE MODE**: Turn-based gameplay where the world moves only when you do. Play the game as it was originally designed before the shift to realtime!

<img src="press/gif2.gif">

- Change the looks & voice of your character no matter what class you are.
- Local co-op for 2-4 players on one PC. (experimental)

Most of this is a line in `config.ini` that you can change or switch off. [`HORROR.md`](HORROR.md) lists every setting and
what *The Hell 4* does instead.

## Installing

You need two files that are **not** included:

| File | Where it comes from |
|---|---|
| `DIABDAT.MPQ` | Your copy of Diablo |
| `TH4data.mor` | *The Hell 4* v0.774 |

1. Download the zip from **Releases** and unpack it into a new, empty folder.
2. Copy `DIABDAT.MPQ` into that folder.
3. Copy `TH4data.mor` into it and **rename it to `DHdata.mor`**.
4. Run `DH.exe`.

Settings are in `config.ini`. Heroes and saves are written next to the game, so it does not touch an existing Diablo or
*The Hell 4* install.

## Playing

- **Mouse and keyboard**, as in Diablo. The mouse wheel zooms.
- **Lantern:** click a brazier, burning cross, candle or torch to fill it. It shines when carried, and twice as far in a hand.
- **Roguelike:** tap the **period** key to let a moment pass, hold it to wait.
- **Alt** names the items on the floor that you can see.
- **Local co-op:** run `Horror Local Co-op.bat`. See *Local co-op* in [`HORROR.md`](HORROR.md).

### Your own sounds

- **Voice packs:** `voiceover\<name>\13_cant_use_that.ogg` and so on. The new voice is on the *Voice* button when you
  create a hero. [`VOICELINES.md`](VOICELINES.md) lists every line and its number.
- **Ambient tracks:** `ambient\cathedral.ogg` and so on, played where there is no music. See `ambient\README.txt`.

## Known problems

- **Game controllers:** the controller support that came with *The Hell 4* is still there, but a controller alone does not
  work for **Roguelike** heroes in dungeons, and typing a new hero's name or confirming *Murder Hero* needs a keyboard.
- **Multiplayer** players must use the same `DH.exe` and the same gameplay settings, or the game falls out of step.
- The mod was tested by hand, feature by feature, not through complete playthroughs. Voice packs and the lantern's new
  inventory picture are the newest additions and have had the least play.
- The interface text added by this mod is English only.

## Building from source

Windows, Visual Studio or Build Tools 2019, 2022 or 2026 with the C++ workload. See [`BUILD.md`](BUILD.md).

```powershell
.\build-horror.ps1
```

`.\make-release.ps1` puts the zip together.

## Credits

- **The Hell 4** — Mordor and team: the game this is built on, its classes, items, art and music.
  **Additional Music:** Raphael Reed, Kirill Polyanskiy, Ben Wallace, Christopher Purnell, Julian Culme-Seymour,
  Alex Trz. **Sound Design & Audio Engineering:** Mordor.
- **Diablo** — Blizzard North; music by Matt Uelmen.
- **Source fork and build system** — [roboserg/the-hell-4-src](https://github.com/roboserg/the-hell-4-src).
- **The Horror** — prwockle.

## Permissions

The author of *The Hell 4* allows derivative works under a different name, and redistribution with his readme included:
[`__README.txt`](__README.txt). Keep that file with anything you pass on, and do not call your version "The Hell".
That permission covers his work only, not Blizzard's: you need your own copy of Diablo.


**Comments? Requests? Bug fixes? <a href="https://discord.com/channels/1493728394297212988/1582938137041313874/1582938137041313874">Let me know on Discord</a>.**
