# Research: the mods of Mod Loader in the settings

**Question:** the stock menu gets a page of [Mod Loader](https://github.com/thelink2012/modloader) where every mod can be turned on and off. The mod's menus replace the stock one, so that page can't be reached any more. How can the settings screen show the same list?

**Answer:** by changing Mod Loader's settings file. Mod Loader has no functions for other mods, but it watches its own folder: about a second after `modloader.ini` has changed it reads the file again and loads or unloads the mods. So a **Mods** tab needs nothing from Mod Loader's memory, and works with every version that has profiles (0.2.4 and later).

What follows comes from Mod Loader's source, which is under the MIT license. The names of files are those in its repository, version 0.3.11-dev.

---

## Is Mod Loader there

The mod can also be installed with nothing but an ASI loader. `GetModuleHandle("modloader.asi")` tells whether Mod Loader runs. Without it there is no tab.

The mods are the folders in `modloader`. Since 0.3.10 this folder is looked for beside `modloader.asi` first and then in the folder of the game (`src/core/loader.cpp`). Names that begin with a dot, such as `.data` and `.profiles`, are its own.

## The settings file

| Section | What it holds |
|---|---|
| `[Folder.Config]` | `Profile`: the profile in use. `PriorityLimit`: the highest priority, 100 |
| `[Profiles.<name>.Config]` | `IgnoreAllMods`, `ExcludeAllMods`, `Parents` |
| `[Profiles.<name>.IgnoreMods]` | The mods that are off, one name on a line. Patterns such as `HD*` work too |
| `[Profiles.<name>.IncludeMods]` | The mods that are on, if `ExcludeAllMods` is |
| `[Profiles.<name>.Priority]` | `name = 70`. Without a line it is 50; 0 also turns the mod off |
| `[Profiles.<name>.ExclusiveMods]` | The mods that only this profile may load |

More profiles can lie in `.profiles/*.ini`. A profile takes over what its parents have. The names of folders are compared without regard to capitals, in the Windows ANSI code page.

The reader (`src/shared/ini_parser`) has rules of its own: a semicolon starts a comment anywhere in a line, a line of the form `[…]` is always a heading, and of two equal names the first one counts. The patterns (`src/core/wildcard.cpp`) know only one `*`. `core/ModLoaderSettings` follows all of this; it was compared with the original code on 20,000 random files and over 100,000 random patterns, without a difference.

## Chosen: change as little of the file as possible

Mod Loader itself writes the whole file anew and loses the player's comments. The tab replaces only the lines of the mod that changes. What one line can't decide stays locked, with the reason beside it:

- a pattern or another profile covers the mod;
- `IgnoreAllMods` is on;
- the name of the folder has a semicolon, an equals sign or letters that the code page doesn't have;
- it is ParallaxHUD itself.

The file is written once, when the tab closes. Every write makes Mod Loader go through all mods again, which can stop the game for a moment.

## What changes at once

Models, textures, sounds and many data files are replaced while the game runs. Plugins (`.asi`) and CLEO scripts can't be taken out of a running game (`src/plugins/gta3/std.asi`), so the tab says for each mod that has them that a restart is needed. If `AutoRefresh` is off in `.data/config.ini`, everything waits for the next start.

**Rejected: calling into `modloader.asi`.** It exports nothing for this, and addresses inside it change with every version.

**Not taken over:** the logging options of Mod Loader's page, and turning its automatic refresh off.
