# Contributing to ParallaxHUD

Thanks for your interest in the project. This document describes how changes get into the repository.

## Before you start

- **Bugs and ideas** go through [issues](https://github.com/anc1eeent/parallax-hud-gta/issues/new/choose). Please use the forms; they ask for the information needed to act on a report.
- **For anything larger than a small fix**, open an issue first and describe what you want to change. This avoids work on something that doesn't fit the [roadmap](docs/ROADMAP.md).
- **Building** is described in the [README](README.md#building). Testing requires GTA San Andreas **1.0 US**.

## What can't be accepted

- Game files or anything made from them (textures, models, maps), and that includes the scene file of the 3D map, `map-scene.bin`. The mod makes it on the player's PC from their own copy of the game.
- Assets taken from GTA 6 or other Rockstar games: icons, fonts, logos, artwork. The project takes concepts, not assets. Screenshots that show ParallaxHUD itself are fine in the documentation, but the mod never uses them.
- Multiplayer features of our own. On SA-MP servers the menus and the map work, and that is all the mod does there.

## Use of AI

AI tools are welcome, under three conditions:

- **Say so.** Name the tool in the pull request, and add a line such as `Assisted-by: Claude` at the end of the commit message.
- **Understand it.** You can explain every change you send, and you answer for it as for your own work.
- **Test it.** You have built it and tried it in the game yourself.

The rules above count for AI too: nothing from game files, and no code from other projects without its license and author.

## Workflow

`main` is protected: nobody pushes to it directly. Every change arrives through a pull request and is merged with a **merge commit**, so each commit stays visible in the history of `main`.

There are two kinds of branches:

- **Feature branches** carry a larger piece of a version, such as the start menu. The branch collects several commits, usually one or more per issue, and one pull request closes all of its issues.
- **Fix branches** carry a single small change: a bug fix, a typo, a dependency update. One branch, one issue, one pull request.

Steps:

1. Pick or open an issue for the change. Small fixes such as typos can go straight to a pull request.
2. Fork the repository and create a branch from an up-to-date `main`.
3. Keep the commits clean before opening the pull request: every commit lands on `main`, so squash "fix typo" or "wip" commits into the commit they belong to.
4. Open a pull request; the description template is filled in automatically.

### Branch names

| Branch | Pattern | Examples |
|---|---|---|
| Feature | `feat/<feature>` | `feat/main-menu`, `feat/pause-menu` |
| Fix | `<type>/<issue>-<short-name>` | `fix/57-minimap-rotation`, `docs/61-install-guide` |

### Commit messages and pull request titles

Both follow [Conventional Commits](https://www.conventionalcommits.org/). Every commit ends up on `main`, so each commit message has to follow the format. The pull request title becomes the message of the merge commit.

| Type | Use for | Example |
|---|---|---|
| `feat` | A new feature | `feat: add oxygen bar` |
| `fix` | A bug fix | `fix: hide HUD during cutscenes` |
| `docs` | Documentation only | `docs: add installation guide` |
| `chore` | Repository maintenance | `chore: update plugin-sdk` |
| `ci` | Build and release workflows | `ci: build Release on pull requests` |
| `refactor` | Code changes that don't change behavior | `refactor: split palette blending into its own module` |
| `test` | Adding or fixing tests | `test: cover zone palette blending` |

Write the description in the imperative mood and lower case, without a trailing period: `fix: clamp blips to the minimap edge`, not `Fixed blips.`

Add the issue number to the commit body, for example `Refs #22`. Each commit then shows up on its issue.

### Pull request description

The template asks for:

- **Summary**: what the change does and why.
- **Changes**: the main changes, as a list.
- **Testing**: how it was verified. For visual changes, add screenshots.
- `Closes #N`: links the issue so it closes on merge. A feature branch lists one line per issue.

## Versions and releases

- Version numbers follow [Semantic Versioning](https://semver.org/). Before 1.0, a minor version (`0.1`, `0.2`) adds features, and a patch version (`0.1.1`) fixes bugs and may bring small additions to what is there.
- Each version is a [milestone](https://github.com/anc1eeent/parallax-hud-gta/milestones). Its scope is described in the [roadmap](docs/ROADMAP.md).
- Changes for every version are listed in [`CHANGELOG.md`](CHANGELOG.md).
- Pushing a tag to GitHub releases the version. The [release workflow](.github/workflows/release.yml) checks the tag, builds the mod and publishes a GitHub Release with a zip that is unpacked into the game folder.

To release a version:

1. In a pull request, set the version in `src/core/Version.h` and describe the changes in `CHANGELOG.md` under a heading such as `## 0.1.0`. The text below that heading becomes the release notes. For a final version, `docs/releases/v0.1.0.md` takes its place if it is there.
2. After the merge, tag `main` with a release candidate, such as `v0.1.0-rc.1`, and test the zip from its pre-release. If something has to be fixed, merge the fix and tag `v0.1.0-rc.2`.
3. Tag the tested commit with `v0.1.0`, and close the milestone.

The workflow stops before the build if the tagged commit is not on `main`, if the version in the tag differs from `Version.h`, or if `CHANGELOG.md` has no notes for it.

## Repository layout

```
ParallaxHUD.slnx          Visual Studio solution
Directory.Build.props     build settings shared by all projects
assets/                   the project's own files that come with the mod
docs/                     roadmap and documentation
src/
  core/                   code that knows nothing about a certain game
    render/               2D drawing and text
    map/                  the 3D map: its scene, camera and renderer
    files/                readers for the file formats of the games
    bake/                 tools for making the 3D map: pictures, meshes, polygons
  games/sa/               San Andreas plugin (ParallaxHUD.SA.asi)
    map/                  the map screen
    bake/                 makes the 3D map from the files of the game: a library of its own
tests/                    unit tests (ParallaxHUD.Tests.exe)
third_party/              code of others, each with its license
```

`src/games/vc` and `src/games/iii` come later. Build output goes to `bin/` and `obj/` in the repository root.

`src/games/sa/Precompiled.h` holds the large headers that never change, so the compiler reads them only once. The project includes it in every file of the plugin by itself. Please still include what a file uses.

## Tests

Everything that makes the 3D map has unit tests: `src/core/files`, `src/core/bake` and `src/games/sa/bake`. They need no game, because they make their own small files. The report of a crash has tests too: the program starts itself, crashes, and reads the log. Build the solution and run `bin\Debug\ParallaxHUD.Tests.exe`; to run a single test, add `-tc="part of its name*"`. CI runs all of them for every pull request.

## Working on the 3D map

- The mod makes the map at the first start of the game and keeps it in `ParallaxHUD\map-scene.bin`, next to the ASI. How that works is described in [docs/research/map-scene.md](docs/research/map-scene.md).
- After a change that gives another map, raise `kBakerVersion` in `src/games/sa/bake/Baker.cpp`. After a change of the file format, raise `kSceneVersion` in `src/core/map/SceneFormat.h`. Otherwise players keep their old map.
- The test program can make a map without starting the game:

  ```
  bin\Release\ParallaxHUD.Tests.exe --bake "%GTA_SA_DIR%" "%GTA_SA_DIR%\scripts\ParallaxHUD\map-scene.bin"
  ```

  The Release build of it is several times faster than the Debug one, and a Debug build of the mod uses the finished file. This saves waiting for the first start of a Debug build.
- A Debug build has a form for writing down flaws. Point the ring at the flaw and press **M**, choose the kind and the priority with the arrow keys, type what is wrong, and press **Enter**. Every report is a picture with the text above it, `ParallaxHUD\bugs\bug-001.png` next to the ASI, and a line in `bugs.jsonl` with the exact view of the camera. **F11** shows the speed and the place that the camera looks at.

## Reading the log

Next to the ASI are up to three logs: `ParallaxHUD.log` of the last run, `ParallaxHUD.previous.log` of the one before it, and `ParallaxHUD.crash.log` of the last run that broke off. A run that ended well has the lines "The game closes" and "The program ends".

- **CRASH:** the kind of the error, the place, what the game and the mod were doing, and the way there. Read the way from the top: the first line that belongs to a mod is usually the interesting one. Some lines are remains of calls that were over already.
- **Error in the game:** an error that some mod may have repaired. If a crash follows, this is where it began.
- **No frame for ... seconds:** the game stood still, with the place where it was. The same place two times means that it hangs.
- **Hooks:** another mod changes the same function as ParallaxHUD.

A log that just ends has no report: Windows, the player or a mod ended the program at once.

`gta_sa.exe 0x0053BEE0` is an address in the game's program. For any other file the log has the distance from its beginning, `ParallaxHUD.SA.asi+0x1a2b3`. The `.pdb` file of the same build turns that into a line of the code. For a release it is in `ParallaxHUD-<tag>-debug-symbols.zip`, for a pull request among the artifacts of the build. The first line of the log says which build it was. With [LLVM](https://github.com/llvm/llvm-project/releases), and with the ASI and the `.pdb` in one folder:

```
llvm-symbolizer --relative-address --obj=ParallaxHUD.SA.asi 0x1a2b3
```

In your own code, `Guarded("drawing the map", ...)` from `src/core/Guard.h` goes around everything that the game calls, and `hooks::Create()` puts the mod into a function of the game. Then both show up in the log by themselves.

## Trying a gamepad without one

In a Debug build **F4** turns the keyboard into a gamepad, and F4 again turns it back. The arrows are the D-pad, W A S D and I J K L the sticks, Enter is A, Backspace B, Del X, R Y, Q and E are LB and RB, 1 and 2 the triggers, and P is Start. The menus show the buttons of a gamepad then; the setting **Button Icons** chooses between Xbox and PlayStation. It doesn't replace a test with a real gamepad: nothing goes through Windows or the game here.

## Code style

- [`.editorconfig`](.editorconfig) sets encoding, line endings and indentation. Visual Studio supports it out of the box; VS Code needs the *EditorConfig for VS Code* extension.
- Text files are stored with LF line endings; Visual Studio solution and project files keep CRLF. [`.gitattributes`](.gitattributes) enforces this.
- C++ formatting will be defined by a clang-format configuration.

## Labels

Maintainers label issues and pull requests:

- **type:** `feature`, `research`, `design`, `bug`, `chore`, `ci`, `documentation`
- **area:** `core`, `render`, `hud`, `minimap`, `menu`, `map`, `baker`, `tests`
- **game:** `sa`, `vc`, `iii`, `all`
- **extra:** `compat` for compatibility with other mods

## License

By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE).
