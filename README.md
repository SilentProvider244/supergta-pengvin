# SuperGTA for PengVIn (a port)

**This is a port, not our own mod.** The mod is **[SuperGTA](https://github.com/iDannyMZ/SuperGTA) by DannyMZ**, version 1.4.1. The powers, the animations, the effects and the sounds are all their work. All credit goes to them, and the port is published with their permission. If you like the mod, support the author: **[DannyMZ on Ko-fi](https://ko-fi.com/dannymz)**.

This port makes it run on Linux with [PengVIn](https://git.gtahub.st/pengvin-community).

- Original mod: https://github.com/iDannyMZ/SuperGTA
- Original releases: https://github.com/iDannyMZ/SuperGTA/releases

Fly, launch into the sky, break the sound barrier, use heat vision, run at super speed, punch and throw people and cars. New since 1.3: rebuilt flight, hold on to helicopters, planes and jets, swing vehicles by the tail and throw them.

## Install

**With one click:** in PengVIn open **Mods → Browse → Sources**, paste `github.com/SilentProvider244/supergta-pengvin`, press **Add**, then **Install** the mod. PengVIn gets VISE too if it is missing. For all our mods at once use `github.com/SilentProvider244/pengvin-mods` instead (one of the two links is enough). If you unpacked the zip by hand before, remove that mod first.

**By hand:**

1. You need PengVIn 0.3.3 or newer. Install VISE 1.2.5 or newer from the mod list in PengVIn.
2. Download the zip from [Releases](https://github.com/SilentProvider244/supergta-pengvin/releases/latest) and unpack it into PengVIn's `mods` folder.
3. Switch **SuperGTA (Port)** on and start the game. The first time, the mod sets itself up and asks you to **restart the game once**.

## Controls

| | Keyboard | Controller |
|---|---|---|
| Menu | F6 | RB + D-pad up |
| Powers on / off | P | not set, use the menu |
| Take off / land | Space twice | RB + LB |
| Launch | hold Space | hold RB + A |
| Up / down | Space / left Ctrl | RT / LT |
| Fast (again: faster) | left Shift | RB + left stick |
| Punch, throw | left mouse button | RB + X |
| Grab, let go | right mouse button | RB + Y |
| Hold on to an aircraft in the air | right mouse button | RB + Y |
| Pull the pilot out while holding on | E (or F, 5) | Y |
| Swing what he holds, let go to throw | hold left mouse button | hold RB + X |
| Lock on | middle mouse button | not set |
| Heat vision | hold 1 | hold RB + RT |
| Next laser type, glowing eyes | 3, 2 | not set |
| Slow motion on or off | 4 | RB + D-pad down |

Keys can be changed in the mod's own menu or in the pause menu: PengVIn → Mods → SuperGTA (Port). The pause menu needs a single key, without Ctrl, Alt or Shift held, and one or two buttons. They are shown on screen when the powers go on.

## Settings of the port

- **Police react to your powers** (on by default): crimes with your powers can bring you a wanted level. Off: no wanted level while the powers are on.
- **Show the keys** (on by default): lists the keys when the powers go on.

These two and the key list are in English and German, following the language of the game. The mod's own menu has more languages. On Automatic it follows the language of the game too.

## What the port changes

- Runs the four original plugins on Linux and loads the scripts and animations through VISE.
- The menu is on F6 instead of M, which opens the map.
- The heat vision beam is drawn on the screen instead of being a glowing object in the world, because those objects can look black here. The setting "Laser as a glowing object" brings the original back.
- E pulls the pilot out while you hold on to an aircraft, because E is PengVIn's key for getting in. F works too.
- Buttons you give to the powers do not trigger the game's own action at the same time.
- The settings above.

The files of the mod itself are unchanged. Please report problems with the port [here](https://github.com/SilentProvider244/supergta-pengvin/issues) and not to the author of the mod.

## Uninstall

To switch the mod off, close the game and turn it off in PengVIn. Since 1.3.1-pengvin.4 its script no longer runs then.

To remove it, delete the folder `supergta` in PengVIn's `mods` folder, and also `mods/.pengvin/data/vise/packages/superman`.

If you still see "SuperGTA is off: VISE does not run superman_guard.asi" with the mod switched off (after a crash, or if you switched off an older version), delete that second folder. The mod puts it back when you switch it on again.

> **This mod is designed to work on a NON-OFFICIAL port of GTA VI on PC.**
> It may be unstable or not work properly.
>
> This mod contains no files belonging to Rockstar Games, no port or files required for a port, and no bypassing of anti-piracy protections.

## Credits and licence

- **[SuperGTA](https://github.com/iDannyMZ/SuperGTA)** by **DannyMZ**: the mod itself (`packages/`, `mods/`, `README.txt` in the release). Included with the author's permission; ask them before you share it anywhere else. Its third-party notices are in `packages/superman/licenses/`.
- **Port:** SilentProvider244. The port layer (`src/`) is under the MIT License, see [LICENSE](LICENSE).
- `vise.h` belongs to VISE ([MIT](LICENSE-VISE.txt)), `pengvin_mod.h` to PengVIn (MIT).

Not affiliated with or endorsed by DC Comics, Warner Bros., Rockstar Games or Take-Two Interactive.
