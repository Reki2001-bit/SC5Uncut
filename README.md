# Splinter Cell: Conviction – Uncut

**More control over Sam in Tom Clancy's Splinter Cell: Conviction: restored cut content, new abilities and its own on-screen prompts.**

This single-player ASI plugin restores the hidden `H2H Real` camera from the May 29, 2009 E3 prototype, lets you interrogate ordinary guards and release them, adds a Force Throw for human shields, and more. It changes memory only; no game files are modified.

Press **F1** in game (or hold **Back** on a controller) to see the controls.

Current version: **v1.0.0**

## H2H Real Comparison

The following comparison shows the original game behavior alongside the restored H2H Real functionality.

| Without H2H Real | With H2H Real |
|:---:|:---:|
| Original behavior | Restored behavior |

![H2H Real Comparison](media/h2h-real-comparison.gif)

## Features

### Guard Interrogations
- Turn on **Interrogate Mode** to grab the nearest ordinary guard for interrogation, not just story targets.
- **Release** him whenever you like.
- Switch back to **Kill Mode** for normal takedowns.

### Force Throw
- Throw your human shield clear without smashing their head into a nearby wall, so no more unwanted contextual hits.
- Keyboard: a single key press. Controller: hold LB and press melee (B).

### H2H Real Camera
- Restores the cinematic camera behavior during hand-to-hand takedowns.
- Restores the accompanying slow-motion audio effects.
- Off by default; press **F8** to toggle it.

### Cheats
- **God Mode** (F6)
- **Invisibility** (F7)

### On-Screen Prompts
- Prompts for interrogating, releasing and Force Throw.
- Prompts switch between keyboard keys and controller icons depending on what you used last.
- Controller icons in color, or black and white to match the game's UI.
- Can be hidden completely for HUD-free play.

### Convenience
- Settings and key bindings in a simple `.ini` file.
- Reloads itself after checkpoints and level changes (or press **F5**).

## Installation

### Requirements

- A PC copy of Tom Clancy's Splinter Cell: Conviction (made and tried with the Steam version on Linux/Proton).
- The game running in DirectX 9.
- A 32-bit ASI Loader named `version.dll`, such as [ThirteenAG's Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

### Installing

1. Download the latest release from the **Releases** section.
2. Copy `conviction_mods.asi` and your `version.dll` into:

   `Splinter Cell Conviction/src/system/`

3. **Linux only:** set the Steam launch options to `WINEDLLOVERRIDES="version=n,b" %command%`
4. Launch the game. The mod's credit appears a couple of seconds after startup.

### Controls

| Action | Keyboard | Controller |
|---|---|---|
| Interrogate Mode | V | RB + D-pad Right |
| Kill Mode | V | RB + D-pad Left |
| Release target | V | A |
| Force Throw (holding a human shield) | X | LB + B |
| Show controls | F1 | Hold Back |
| God Mode | F6 | |
| Invisibility | F7 | |
| H2H Real camera | F8 | |
| Reload mod | F5 | |

### Settings

`conviction_mods.ini` is created next to the game's executable on first start. Edit it, save, and press **F5**.

| Setting | What it does |
|---|---|
| `[Keys]` | Change any keyboard or controller binding. Set `Melee` to your in-game melee key. |
| `H2HCamera`, `GodMode`, `Invincible`, `Invisible` | `1` turns the feature on at startup |
| `Reach` | How close a guard must be to be interrogated |
| `ButtonStyle` | `COLOR` or `BW` controller icons |
| `Show` | `0` hides all of the mod's on-screen text |
| `Intro` | `0` skips the startup credit |
| `Height`, `Across`, `Size` | Position and size of the text |
| `LabelSeconds` | How long the mode label stays before fading |

## Background & Discovery

The H2H Real functionality originally appeared in an early development build of Splinter Cell: Conviction, specifically the **May 29, 2009 E3 prototype**.

The prototype featured a cinematic camera during hand-to-hand takedowns, accompanied by slow-motion sound effects.

In August 2026, while investigating the Windows version of the game using Cheat Engine, I came across the internal variable:

`m_bEnableH2HReal`

Its presence suggested that the functionality might not have been completely removed from the retail version of the game.

This discovery led me to investigate whether it was possible to reactivate the feature.

On **December 25, 2026**, I consulted Claude AI (Anthropic) to investigate how the hidden functionality could be restored.

With Claude's assistance, I managed to develop an ASI plugin that restored it, released as [H2H-RealRestored](https://github.com/Reki2001-bit/H2H-RealRestored).

It didn't stop there. The same investigation led to throwing human shields, interrogating ordinary guards, finding a way to let them go, and finally on-screen prompts to tie it all together. The result is **Uncut**.

## Technical Information

The plugin works by:

- Finding the player and guard objects in memory.
- Flipping the game's own flags, such as `m_bEnableH2HReal` at offset `+0xA28` (bit `2`).
- Using the game's own `InterrogateDropState` to release an interrogation target.
- Patching one byte of game code in memory while a Force Throw is active.
- Drawing its prompts through a Direct3D 9 hook using MinHook.

The plugin also writes `conviction_mods.log` next to the game's executable for basic debugging information.

### Building

Run `./build.sh` (needs mingw-w64). Logic test: `g++ -std=gnu++17 -w src/test.cpp -o /tmp/test && /tmp/test`

## Credits & Acknowledgements

**Original discovery, research, testing and project direction:**

[Splinter Cell Video Game Series](https://www.youtube.com/@SplinterCellVideoGameSeries) – Original discoverer and project creator.

**AI-assisted reverse engineering and development:**

Claude AI (Anthropic) – Assistance with investigating, understanding and implementing the features of this mod.

Gemini (Google) – Assistance with the guard interrogation flag.

**ASI Loader:**

[ThirteenAG](https://github.com/ThirteenAG) – Ultimate ASI Loader, and the WidescreenFixesPack / Fusion Fix, which served as a reference for the first H2H Real version.

**Function hooking:**

[MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (license in `minhook/`).

**Documentation and README:**

ChatGPT (OpenAI) and Claude AI (Anthropic) – Assistance with project documentation and GitHub README preparation.

Special thanks to the Splinter Cell modding community for keeping these games alive and making restorations like this possible.

## Disclaimer

This is an unofficial fan-made modification. It is not affiliated with, endorsed by, or supported by Ubisoft.

Tom Clancy's Splinter Cell and all associated trademarks and assets belong to their respective owners.

This project does not include or distribute any original Ubisoft game assets.
