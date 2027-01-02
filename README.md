# M3DW3DS

An experimental native port of Super Mario 3D World (Wii U) for **New Nintendo 3DS**, developed by Kondo.

The R6 runtime uses a custom C engine, libctru and Citro3D. It draws converted geometry on the PICA200 and runs movement, collision and camera logic on the console. The first world is the main testing area. The game is still in development.

**Source only.** This repository contains the runtime and build scripts. Game data, generated game-specific headers, the asset converter and playable binaries are excluded. A fresh clone alone cannot produce a playable build. There is no public ROM-to-R6 conversion workflow yet.

[Build requirements](#building-r6) · [Controls](#controls) · [Performance testing](PERFORMANCE.md) · [Report a bug](https://github.com/Kondodude778/M3DW3DS/issues)

## What works in The current build (haven't updated the source code yet)

| Area | Current status |
| --- | --- |
| ALL world maps| Walkable map, course selection, and animated miniatures. Multiple destinations passed scripted navigation checks. |
| Characters | Mario, Luigi, Peach, Toad and Rosalina. Movement uses character-specific parameters with estimated defaults. Multiplayer is unavailable. |
| Super Bell Hill | Primary movement and rendering test. Includes Cat climbing, clear pipes, enemies, collectibles and a goal sequence. |
| Plessie's Plunging Falls | Mount, steer, jump, ride through three water sections and take the exit pipe to the goal. A scripted route reached the flagpole. |
| Course catalog | 154 entries passed a host-side load and grounding check after 60 ticks. Other worlds are accessed through the selector. |
| Presentation | File and character selection, pause menu, sampled opening scenes, music and sound effects. Timing and visual accuracy vary. |

A successful load only confirms that the engine entered a stage and found ground for the player. Boss logic, Toad Houses, special objectives, later world maps and full campaign progression are incomplete. Some slopes, pipe entrances, miniature animations, character poses and river obstacles still need work.

## Performance

The target is **60 FPS** on New Nintendo 3DS with **30 FPS** as the fallback goal in demanding scenes. Development emulator runs have been reported around 60 FPS. Sustained hardware performance and a 30 FPS minimum have yet to be verified.

The renderer uses visibility checks, distance-based detail, offline lighting, texture reuse and animated mesh samples. Water uses scrolling textures. The [performance guide](PERFORMANCE.md) explains how to measure individual scenes, read frame times and compare runs.

## Building R6

The tested setup uses Windows, PowerShell, devkitARM, libctru, Citro3D, picasso, smdhtool and 3dsxtool. The script looks for DEVKITPRO and falls back to C:/devkitPro. Use a matching private R6 data directory with all files listed in [private-inputs.txt](private-inputs.txt). Keep it outside the repository.

The data directory contains generated headers and icon.png at its root, plus a romfstest directory containing converted assets. The package step embeds everything under romfstest. Keep unrelated files out of that directory. Only use game data from your own copy.

Run these commands from the repository root, replacing the sample path with your private directory.

```powershell
./build.ps1 -DataRoot D:/M3DW-R6 -CompileOnly
./build.ps1 -DataRoot D:/M3DW-R6
```

The first command assembles the shader and links the ELF. The second also packages **build/WorldNative.3dsx**. Both require the matching headers and private inputs. The build enables COURSE_TEST for the catalog and CAMPAIGN for normal save handling.

Using the original private R6 inputs and toolchain, this source reproduced the R6 executable with SHA-256 `3504f8a445311b4e36d68d5036dc8db5747f57cda9f5426a0e36bafac973e95a`. Toolchain or data changes can change the hash.

## Running a private build

1. Back up **/3DW-Native-v1.sav** on the SD card. R6 shares the campaign save with earlier builds.
2. Allow at least 1 GB free. Copy the built 3DSX into **/3ds/** on the SD card.
3. Launch through the Homebrew Launcher. If startup stalls, hold L during launch to try the simplified title screen.
4. Check **/3ds/WorldNative-boot.txt** or **/WorldNative-boot.txt** for the last startup checkpoint. A missing DSP service can leave the game running silently.

## Controls

| Context | Input | Action |
| --- | --- | --- |
| Menus | D-pad, A, B | Navigate, confirm, return |
| File select | X or Y | Copy or erase a cleared file. A confirms, B cancels. |
| Character select | X | Preview four panels. Only one character is playable. |
| Character select | Hold Y and press A | Replay the opening on an existing file |
| World map | Circle Pad, A | Walk and enter a nearby destination |
| World map | SELECT | Open the course catalog |
| Catalog | Left / right, up / down | Change world or course. A loads and B returns. |
| Course | Circle Pad, C Stick | Move and adjust camera |
| Course | A or B | Jump. Hold while pushing into a wall in Cat form to climb. |
| Course | X or Y | Sprint. X also attacks. |
| Course | R | Crouch on the ground or ground pound in the air |
| Course | R + X | Roll while crouching |
| Pipe | Down or R | Enter near a supported opening |
| Plessie | Circle Pad, A or B | Steer, adjust speed and jump |
| Course or cutscene | START | Pause gameplay or skip a supported scene |

## Code guide

- [source/main.c](source/main.c) owns the main loop, input, movement, rendering and timing recorder.
- [source/view.v.pica](source/view.v.pica) transforms vertices and prepares texture coordinates and fog.
- [visibility.h](visibility.h) handles camera visibility tests. [contact.h](contact.h) handles terrain queries.
- [source/overlay.h](source/overlay.h) handles HUD rendering and animation sampling. [menus5.h](menus5.h) lays out the menus.
- [riverstep.h](riverstep.h) and [riverdraw.h](riverdraw.h) handle Plessie and the river.
- [courses.h](courses.h) loads course data. [cine.h](cine.h) handles cinematic playback.

## Contributing

Include your revision, console model or emulator version, course, character, power-up and exact reproduction steps in bug reports. For slowdowns, include timing rows and the camera position. Avoid attaching game files, keys, saves or packaged builds.

## Credits

- **Kondo** — native port and integration.
- **EstebanPdN** — [CitroGX](https://github.com/EstebanPdN/CitroGX) bounds logic adapted in visibility.h. See [CitroGX-LICENSE.txt](CitroGX-LICENSE.txt) for the applicable MIT notice.
- **devkitPro contributors** — devkitARM, libctru and Citro3D.

Unofficial fan project. Nintendo owns Super Mario 3D World and its associated characters, artwork and music. This project is independent of Nintendo.
