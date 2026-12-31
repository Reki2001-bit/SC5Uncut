# Splinter Cell: Conviction – Uncut

**More control over Sam in Tom Clancy's Splinter Cell: Conviction: restored cut content, marking and shooting lights, body dragging and carrying, guard interrogations and throws, sharper shadows and its own on-screen prompts.**

This single-player ASI plugin restores the hidden `H2H Real` camera from the May 29, 2009 E3 prototype, brings back marking and shooting lights with Mark & Execute, lets you interrogate ordinary guards, release them, take them as a human shield, throw them or kick them through a door, adds a Force Throw for human shields, and lets Sam drag bodies out of sight or carry them on his shoulder. The plugin changes memory only. The one exception is optional: body carrying, the interrogation throws and the kick need extra animations, which scripts add to two of your game files (and can remove again).

Press **F1** in game (or hold **Back** on a controller) to see the controls.

Current version: **v1.9.0**

## H2H Real Comparison

The following comparison shows the original game behavior alongside the restored H2H Real functionality.

| Without H2H Real | With H2H Real |
|:---:|:---:|
| Original behavior | Restored behavior |

![H2H Real Comparison](media/h2h-real-comparison.gif)

## See It in Action

| E3 Prototype Throws Restored | Mark & Execute Lights from E3 Restored |
|:---:|:---:|
| ![E3 Prototype Throws Restored](media/e3-throws.gif) | ![Mark & Execute Lights from E3 Restored](media/mark-lights.gif) |
| **Special Moves at walls and low walls** | **Kick guards through doors** |
| ![Special Moves at walls and low walls](media/special-moves.gif) | ![Kick guards through doors](media/kick-through-door.gif) |
| **Hold guards out of windows** | **Drag, carry and throw bodies** |
| ![Hold guards out of windows](media/out-of-the-window.gif) | ![Drag, carry and throw bodies](media/body-carrying.gif) |
| **Split-screen support for the mod** | **Sharper shadows** |
| ![Split-screen support for the mod](media/split-screen.gif) | ![Sharper shadows](media/shadows.gif) |
| **Free camera** |  |
| ![Free camera](media/free-camera.gif) |  |

## Features

### Body Dragging
- Grab a body and drag it into the dark. Guards who find a body in the open still raise the alarm.
- Optional, off by default: also drag living guards you knocked down, for example by sliding into them. They stay limp while you hold them and get back up when you let go (`DragLivingGuards=1`).
- Sam holds the body in whichever hand is closer. There is no animation for dragging; his free movement is unchanged.

### Body Carrying
- Pick a body up, carry it on Sam's shoulder, put it down or throw it, with the moves from Splinter Cell: Blacklist.
- **Tap** the drag button to drag, **hold** it for half a second to carry. It also works on a body you are already dragging.
- While carrying, Sam walks and keeps his hands on the body: no shooting, cover, crouching, climbing or takedowns. Doors and switches still work.
- Needs Sam standing with his weapon put away.
- Needs your own copy of **Splinter Cell: Blacklist** and a [one-time setup](#optional-body-carrying). Without it, everything else in Uncut works as before.

### Guard Interrogations
- Press **V** near an ordinary guard to grab him for interrogation, not just story targets. Your melee key still does normal takedowns; there is no mode to switch.
- **Release** him while you're walking him around, instead of having to finish him.
- A guard you let go sits on the floor. Press **V** to pick him up again.
- **Archer and Kestrel** keep holding a guard after hitting him, like Sam. In the original game they let go after the first hit.

### Special Moves
- Near a wall, a low wall or a door, press the melee key **twice** (**C C**, or **B B** on a controller) for a special move. One press is still a normal hit.
- **Walls:** a kick, a face punch, a wall slam, a pillar slam and a knee slam. **Low walls:** the table, pool table, mixing desk and piano slams. **Doors:** the restroom door slam first, then the wall moves.
- They take turns, and none repeats until all have played.
- These are the game's own moves from its story interrogations, so this needs no setup.

### From Interrogation to Human Shield and Back
- While interrogating, hold **V** (**Y** on a controller, when no window or low wall is offered) to turn the guard into your human shield. The game itself does this in two co-op scenes.
- With a human shield, hold **V** (**X** on a controller) to go back to interrogating him.
- Works without setup. The [one-time setup for the kick](#optional-the-kick-and-the-way-back-from-the-human-shield) also adds the animation for the way back.

### The Kick
- Press the release key **twice** (**V V**, or **A A**): Sam lets go of the guard and kicks him away. At a wooden or glass door, he flies through it.
- Needs a [one-time setup](#optional-the-kick-and-the-way-back-from-the-human-shield), but no other game.

### Interrogation Throws
- **Throw** the guard you are interrogating, with the throws of the E3 2009 prototype: forward, backward, left or right.
- Press the throw key **twice** for a far throw. He flies several metres, so mind the windows.
- Thrown guards stay limp for 5 seconds, so they can fall down stairs.
- A guard thrown forward **breaks the door** he hits, like the game's own human shield bash. This works for closed wooden doors, also locked ones, and for closed glass doors that are not locked. Metal and open doors stay as they are, and so do some single doors that the game builds differently.
- Change how the regular forward throw flies while you play: **I** / **O** for less or more upward, **Shift + I** / **Shift + O** for less or more ahead. It is saved.
- Needs your own copy of the **May 29, 2009 E3 prototype** and a [one-time setup](#optional-interrogation-throws). Without it, you can still interrogate and release.

### Holding Guards Out of Windows
- Interrogate a guard, face a window and press **F** (**Y** on a controller): Sam pushes him out over the sill and holds him there, like Kobin in the museum.
- It also works at **low walls**, wherever a guard you are holding leans back over one.
- While he hangs outside, press the throw key to **drop** him. Otherwise Sam pulls him back in after a few seconds and you keep holding him.
- A fall of 7 metres or more kills him; change that in the game with **J** (lower) and **K** (higher), or with `DeadlyFallHeight`. After a short fall he gets up again. This is only for drops, not for throws.
- The moves are the game's own, so this needs no setup. Not every window is recognized.

### Force Throw
- Throw your human shield clear without smashing their head into a nearby wall, so no more unwanted contextual hits.
- Keyboard: a single key press. Controller: hold LB and press melee (B).

### Mark & Execute Lights
- Mark working lights and shoot them out with Mark & Execute, as in the E3 2009 prototype. Works together with guards.
- Marking a light plays the game's guard mark sound. The prototype had its own sound for this, which is [optional](#optional-the-e3-sound-for-marking-lights).

### Sharper Shadows
- Raises the resolution of the game's soft shadows up to four times and lets you reduce their blur.
- Off by default: the shadows look like the original game until you change `ShadowResolution` and `ShadowSoftness`. Recommended: `ShadowResolution=4` and `ShadowSoftness=0.4`.
- Works with the game's soft shadows set to High or Very High.
- **F11** steps through the softness in game, **F10** compares with the original blur.

### Shoulder Swap
- Press **H** (hold **LT** and press **D-pad Left** on a controller) to move the camera to Sam's left shoulder, and again to move it back. Useful for looking around a corner on the other side.
- Works while walking, running, crouching, aiming and holding a human shield. Shots still land on the crosshair.
- **Sam changes hands:** on the left shoulder he aims, shoots and reloads with the gun in his left hand. With a human shield, he and the guard change sides together.
- At a left corner he can aim as early as he normally can at a right one. At a right corner, he has to step out further instead.
- Cover, takedowns, interrogations, throws, carrying and climbing stay as the game made them. In cover, the game's own left and right cameras are used as before.
- It only swaps the camera side and Sam's animation, so expect a wonky muzzle flash. `SwapShoulder=0` turns all of it off.
- While Sam aims outside of cover (right stick click, or middle mouse button), **LT** no longer takes cover, rolls or slides, so you can swap safely. Stop aiming to take cover. This applies to the keyboard's cover key too.
- After two seconds of aiming, a prompt reminds you of the shoulder swap.
- While you hold LT, D-pad Left does not change your gadget. D-pad Right still does.
- In split screen, each player has their own side.

### H2H Real Camera
- Restores the cinematic camera behavior during hand-to-hand takedowns.
- Restores the accompanying slow-motion audio effects.
- Off by default; press **F8** to toggle it.

### Free Camera
- Press **F9** to leave Sam and fly the camera with W A S D, E / Q and the mouse, or a controller. **P** freezes the world, **+** / **-** zooms, **Z** / **X** tilts.
- **Keyframes:** set views on a timeline with **K** and play them as one smooth flight with **L**. Two keyframes with the same view make the camera wait.
- **Nine shots per map** are saved by themselves, so you can reload a checkpoint and film another take.
- **Takes:** **Enter** counts down 3, 2, 1, then the shot starts and you play Sam while the camera films.
- **T** keeps a character in the middle of the picture, **G** rides along with him, **H** adds a handheld shake, and holding **B** zooms in for an impact.
- **F2** leaves the camera where it is and gives you Sam, and takes it back. **Shift + F2** hides or shows the whole HUD, at any time.
- **Tab** steps through the camera's prompts: keyframes, shots, zoom and tilt, follow and shake, game. Every key works whichever group is showing.

### Cheats
- **God Mode** (F6)
- **Invisibility** (F7)

### On-Screen Prompts
- Prompts for interrogating, releasing, throwing, dragging and Force Throw, shown with the game's own button prompts at the bottom left, in its own font and icons.
- Prompts switch between keyboard keys and controller icons depending on what you used last.
- The controls screen (**F1**, or hold **Back**) shows every key and what is switched on. It can show controller icons in color or in black and white.
- The keys in the mod's prompts are green, so you can tell them from the game's own red ones. Choose another color with `PromptKeyColor`.
- Press **F12** to hide or show them, for HUD-free play or recording. It is saved (`ShowPrompts`). Steam takes a screenshot with F12 too; change either key if that bothers you.

### Convenience
- Settings and key bindings in a simple `.ini` file.
- Reloads itself after checkpoints and level changes (or press **F5**).

### Split Screen (with FusionFix)
- Player 2 can interrogate, release, throw, hold guards out of windows, drag and carry too, with the controller buttons and prompts on their own half of the screen.
- Both of you can carry a body on the shoulder at the same time, each your own.
- Whose controller is whose follows FusionFix's own settings for player 1's and player 2's gamepad, in its new `.cfg` file or its older `.ini`. Restart the game after changing them.
- **Linux:** the FusionFix release from October 4, 2026 crashed the game in our tests with split screen on ("General protection fault"). [FusionFix has fixed this since](https://github.com/ThirteenAG/WidescreenFixesPack/issues/2363): use a newer build. Uncut was tested with the developer build from December 28, 2026.

## Installation

### Requirements

- A PC copy of Tom Clancy's Splinter Cell: Conviction (made with the Steam version on Linux/Proton, also tried on Windows).
- The game running in DirectX 9.
- A 32-bit ASI Loader named `version.dll`, such as [ThirteenAG's Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

### Installing

1. Download the latest release from the **Releases** section.
2. Copy `conviction_uncut.asi` and your `version.dll` into:

   `Splinter Cell Conviction/src/system/`

3. **Linux only:** set the Steam launch options to `WINEDLLOVERRIDES="version=n,b" %command%`
   - Together with FusionFix: `WINEDLLOVERRIDES="dinput8,version,Xidi.32=n,b" %command%`
4. Updating from an earlier Uncut version: replace the old `conviction_uncut.asi`. Your settings are kept.
5. If you used **H2H-RealRestored**, delete its `h2h_real.asi`; Uncut already includes it.
6. If you used the separate shadow plugin, delete `conviction_shadows.asi`; Uncut now includes it and takes over its settings.
7. Launch the game. The mod's credit appears a couple of seconds after startup.

### Optional extras: preparing the scripts

The next four sections use small scripts that take what they need from your own copies of the games.

1. Install [Python](https://www.python.org) 3.8 or newer and close the game.
2. Copy the `.py` files from the release zip (or from [`tools`](tools)) into Conviction's **main folder**, the one with the folders `data` and `src` in it.
3. Put your copy of the other game, if the section asks for one, into that folder too, as a folder of its own. **Don't mix its files with Conviction's.** Its name doesn't matter. If it's a disc image or an archive, unpack it first.
4. Double-click a script. It finds the games by itself, and the window stays open until you press Enter.

You can delete the scripts and the other game's folder afterwards. If you prefer a terminal, each script also takes the folders as before; `--help` shows how.

### Optional: the E3 sound for marking lights

The retail game still lists the prototype's sounds for marking objects, but their audio was removed. If you have your own copy of the **May 29, 2009 E3 prototype**, you can get them from it. They are not included here and can't be.

1. [Prepare the scripts](#optional-extras-preparing-the-scripts). This one also needs [ffmpeg](https://ffmpeg.org) (on Windows you can put `ffmpeg.exe` next to the script).
2. Put the prototype's folder into Conviction's main folder.
3. Run `extract_e3_sounds.py`.
4. Restart the game. Uncut finds the new `uncut_sounds` folder by itself. Change how loud it is with `LightMarkVolume`.

### Optional: body carrying

The moves come from Splinter Cell: Blacklist. They are not included here and can't be, so a script makes them on your PC from your own copies of both games. Blacklist is only read.

1. [Prepare the scripts](#optional-extras-preparing-the-scripts).
2. Put your Blacklist folder into Conviction's main folder. You don't have to if Blacklist is already installed right beside Conviction, in the same Steam library.
   - Blacklist is big, but only one small file of it is needed. You can also make a new folder called `Blacklist` there, with just `data/AnimationsBundle/PC/Auto/Movebody/Animations.bundle` from your copy, in the same subfolders.
3. Run `install_carry.py`.
4. Start the game and hold the drag button by a body.

The script adds 49 animations to two `Animations.bundle` files (in `data/AnimationsBundle/Pc/Auto/Common` and `.../OnDemand/Common`) and makes `src/system/uncut_carry.dat`. It keeps the originals beside them and checks that every original animation is unchanged. To put everything back, run the script again and type `R` when it asks.

If Steam or Ubisoft Connect checks or repairs the game's files, run the script again.

### Optional: interrogation throws

Four of the five throws come from the **May 29, 2009 E3 prototype** (Xbox 360), the fifth is a leftover in the finished game. They are not included here and can't be, so a script makes them on your PC from your own copies. The prototype is only read.

1. [Prepare the scripts](#optional-extras-preparing-the-scripts).
2. Put the prototype's folder into Conviction's main folder.
3. Run `install_throws.py`.
4. Start the game, interrogate a guard, and the throws appear in the prompts.

The script adds 10 animations to the same two `Animations.bundle` files as body carrying and checks that everything else in them is unchanged. To take them out again, run the script again and type `R` when it asks.

You can use all the scripts, in any order. Use the scripts of one version together: an older `install_carry.py` can remove what the newer scripts added when you run it again. If Steam or Ubisoft Connect checks or repairs the game's files, run the scripts again.

### Optional: the kick and the way back from the human shield

Both are made on your PC from animations that are already in your copy of Conviction. You don't need another game.

1. [Prepare the scripts](#optional-extras-preparing-the-scripts), without step 3.
2. Run `install_moves.py`. It needs `install_carry.py` and `install_throws.py` beside it, but you don't have to run those.
3. Start the game, interrogate a guard, and the kick appears in the prompts.

The script adds 4 animations to the same two `Animations.bundle` files and checks that everything else in them is unchanged. To take them out again, run the script again and type `R` when it asks.

### Controls

| Action | Keyboard | Controller |
|---|---|---|
| Interrogate a guard | V | RB + D-pad Right |
| Drag body / let go | G (tap) | RB + D-pad Left (tap) |
| Carry body | G (hold) | RB + D-pad Left (hold) |
| While carrying: put down (standing) / let go (walking) | G | RB + D-pad Left |
| While carrying: throw | C | B |
| Release target | V | A |
| Kick target away / through a door | V twice | A twice |
| Interrogation: take as a human shield | V (hold) | Y |
| Human shield: back to interrogation | V (hold) | X |
| Special move near a wall, low wall or door | C twice | B twice |
| Throw target backward | X | X |
| Throw target forward / left / back / right | W / A / S / D + X | Left stick + X |
| Far throw | X twice | X twice |
| Hold target out of a window / over a low wall | F | Y |
| Drop him while he hangs outside | X | X |
| Force Throw (holding a human shield) | X | LB + B |
| Swap shoulder | H | LT + D-pad Left |
| Show controls | F1 | Hold Back |
| God Mode | F6 | |
| Invisibility | F7 | |
| H2H Real camera | F8 | |
| Deadly height for drops: lower / higher | J / K | |
| Regular forward throw, upward: less / more | I / O | |
| Regular forward throw, ahead: less / more | Shift + I / Shift + O | |
| Shadow softness | F11 | |
| Compare with the original shadow blur | F10 | |
| Hide / show the mod's prompts | F12 | |
| Free camera on / off | F9 | |
| Leave the free camera there / take it back | F2 | |
| Hide / show the HUD | Shift + F2 | |
| Next group of camera prompts | Tab | Back |
| Reload mod | F5 | |

### Settings

`conviction_uncut.ini` is created next to the game's executable on first start. Edit it, save, and press **F5**.

| Setting | What it does |
|---|---|
| `[Keyboard]`, `[Controller]` | Change any key or button. Set `GameMeleeKey` to your in-game melee key. |
| `ShowPrompts` | `0` hides the mod's prompts, the same as pressing F12 |
| `ShowStartupCredit` | `0` skips the credit and controls hint at the start |
| `PromptKeyColor` | Color of the key in the mod's prompts, so they stand out from the game's red ones: a name like `GREEN` or `BLUE`, or a color code like `3CB043` |
| `CameraPromptKeyColor` | The same for the free camera's prompts |
| `FreeCameraSpeed`, `FreeCameraLookSpeed` | How fast the free camera flies (metres per second) and turns |
| `ImpactZoomStrength` | How far the impact zoom goes in, `1.1` to `5` |
| `ButtonIconStyle` | `COLOR` or `BW` controller icons on the controls screen |
| `StartWithGodMode`, `StartWithInvincible`, `StartWithInvisible`, `StartWithTakedownCamera` | `1` turns the feature on at startup |
| `InterrogateReach` | How close a guard must be to be interrogated (100 = 1 metre) |
| `DeadlyFallHeight` | A guard you drop dies if he falls this many metres or more; `0` = never |
| `ForwardThrowUpSpeed`, `ForwardThrowAhead` | Only the regular forward throw: upward speed in metres per second, and speed ahead in percent of the game's own throw |
| `FarThrowSpeed`, `FarThrowUpSpeed` | Speed of the far throw, forward and up, in metres per second |
| `KeepHoldingAfterHit` | `0` lets Archer and Kestrel let go after a hit, as in the original game |
| `ThrowsBreakDoors` | `0` keeps doors whole when you throw a guard at them |
| `DragBodies` | `0` turns body dragging off (needs a restart) |
| `DragMaxDistance` | How far away a stuck body can be before Sam lets go, in metres |
| `CarryBodies` | `0` turns body carrying off |
| `CarryHoldSeconds` | How long to hold the drag button to carry |
| `MarkLights` | `0` turns marking lights off |
| `LightMarkSound` | `1` E3 sound if you have it, otherwise the guard sound; `2` always the guard sound; `0` none |
| `LightMarkVolume` | Volume of the E3 sound, `0` to `100`. It doesn't follow the game's volume setting |
| `SwapShoulder` | `0` turns the shoulder swap off, camera and animation |
| `ShadowResolution` | `1` (original) to `4` (needs a restart) |
| `ShadowSoftness` | `1` (original) to `0.1` (sharpest) |

**`[Experimental]`**

| Setting | What it does |
|---|---|
| `DragLivingGuards` | `1` lets you also drag living guards you knocked down |
| `ClimbWhileDragging` | `0` makes Sam let go when he climbs |
| `DragOnlyWhileCrouched` | `1` allows dragging only while crouched |

Every setting has its options in a comment behind it. The settings have new names since v1.6.0. A file from an older version is converted by itself: your values are kept, and the old file is saved as `conviction_uncut_old.ini`.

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
- Throwing an interrogation target by pointing that release move to a pair of throw animations for the length of one throw.
- Holding a guard out of a window by pointing the game's hits during an interrogation to its window move for that moment, and keeping Sam's left arm still at low walls by changing the loaded animation in memory.
- Playing special moves and the move into the human shield the same way, then starting the human shield with the steps the game uses in its co-op scenes.
- Dropping him by starting the release move with its limp moment at the beginning. A deadly fall uses the game's own damage function.
- Breaking a door by calling the function the game itself uses when Sam bashes a human shield through one.
- Patching one byte of game code in memory while a Force Throw is active.
- Dragging bodies by setting the speed of one of their physics parts so it follows Sam's hand.
- Carrying bodies by pointing Sam's standing and walking entries in the game's move table to the added animations, and holding the body's hips and spine to his shoulders while its limbs hang free.
- Making Sam walk while he carries by lowering the movement strength inside the game, and refusing crouching there. Your key and stick input is not changed.
- Hooking the game's own ragdoll switch, so a living guard stays limp while he is held.
- Hooking the check that decides what can be marked, so it accepts lights that still work.
- Adding a "shoot the light" action next to each "shoot the trap" action in the game's own list, in memory. Those for lights are switched off in the retail game.
- Enlarging the game's shadow map and scaling the blur in its shadow shaders, in memory.
- Putting its prompts into the game's own HUD, by hooking the functions that fill and fade its button prompts.
- Moving the camera to the other shoulder by turning the sign of the sideways distance in the game's own camera settings, in memory, so the game still takes care of walls and the crosshair.
- Letting Sam change hands by mirroring his finished pose just before the game draws it, bone by bone, so it works with every animation. His gun, its attachments, his headset, the muzzle flash and the ejected cases are moved with it, and the game's "too close to a wall to aim" check is asked from his other side.
- Drawing the credit and the controls screen through a Direct3D 9 hook using MinHook.

The plugin no longer writes a log. For debugging, build it with `WRITE_LOG` defined (see the top of `src/main.cpp`); it then writes `conviction_uncut.log` next to the game's executable.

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

## License

GPL-3.0. MinHook keeps its own license, see `minhook/`.

## Disclaimer

This is an unofficial fan-made modification. It is not affiliated with, endorsed by, or supported by Ubisoft.

Tom Clancy's Splinter Cell and all associated trademarks and assets belong to their respective owners.

This project does not include or distribute any original Ubisoft game assets.

## Detailed Credits

**Guesses that turned out right.** Some problems were only solved because one of us had the right hunch. These were confirmed by later tests in the game.

### Splinter Cell Video Game Series

- **Button prompts:** they had to come from the HUD at the bottom left, not from the prompts in the world, and searching for a prompt's text while it was on screen would lead to the functions that draw and hide it.
- **Light marking sound:** the prototype had its own sound for lights, and its audio had been removed from the finished game.
- **Body carrying:** the skeletons of Blacklist and Conviction are close enough to share animations.
- **Limp bodies:** hold only the core of the body and leave the limbs to the physics.
- **Floating body:** it had to hang from Sam's collarbones instead of a point near his head.
- **Body stuck at doors:** its limbs still collided with things, and Sam could run again after opening a door.
- **Running and walking:** Shift changes the strength of Sam's movement, not an on/off setting.
- **Swaying camera:** it follows something that bobs along with Sam. Claude had blamed the game's footstep shake.
- **Jerky carry walk:** Blacklist's walk was the problem. Conviction's legs with Blacklist's upper body fixed it.
- **Pickups and throws playing twice:** it only happened in run mode, so Sam had to be made to walk without touching the player's input.
- **Interrogation throws:** the real ones were still in the E3 prototype.
- **Breaking doors:** the game's own human shield bash would lead to the function that breaks them.
- **Shoulder swap:** shots do not come out of the gun, so the camera could be swapped without touching the gun, as in Blacklist. Mirroring Sam came after that.
- **Low walls:** guards bend back when Sam holds them at a low wall, so the game already knows where one is. That made holding them over any low wall possible, not just out of windows.

### Claude AI

- **Marking lights:** one check in the game decides what can be marked, and answering it differently for lights would be enough.
- **Shooting lights:** the finished game still needed the prototype's "shoot the light" actions, which were switched off in its files.
- **Crash when picking up bodies:** the game treats idle animations differently from single moves, so the moves were put inside an idle animation.
- **Jerky carry walk:** the game was mixing several walking directions, which was part of the cause.
- **Guards on the floor:** a switch called `m_bInStayOnGround` would make Sam pick a sitting guard up instead of grabbing him as if he stood.
