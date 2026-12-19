# Solar Wake

Start with **Campaign 1** to learn the controls, **Zen** to explore without damage, or **Boss Rush** to go straight into combat. On the title screen, select **Mode** and use Left or Right to cycle through modes and campaign stages. Enter confirms a selection. The mouse works too.

## Flying

| Control | Action |
| --- | --- |
| A / D or Left / Right | Steer across the course. The camera follows the bends. |
| W or Up | Tap to jump. Hold to fly high. |
| S or Down | Dive and hold below the surface. Release to rise. |
| Shift | Roll through a hazard. The HUD tells you when the dodge recharges. |
| Space | Hold for boost. Gates recharge the engine. Boost can smash mines. |
| P or Esc | Pause or resume |
| R | Restart |
| F11 | Toggle fullscreen |

The white tick below the jet shows your lateral position. Line it up with the green bar, then follow the prompts for height. A gold bar marks a risky alternative. Your jet's center determines clearance. Getting close without colliding earns a near-miss bonus.

At a fork, follow the mint surface gate, climb for a coin trail, dive through the submerged shortcut or fly between the mines for triple gate points. The submerged path grants turbo and bypasses the next ordinary hazard. A purple tunnel also refills boost and grants a time bonus in Time Attack. Line up with the ramp for an automatic launch.

## Modes and progression

- **Endless** mixes four-gate sections. Face a guardian every 5 km. Collisions draw the mechanical Leviathan closer and successful gates push it back. Its gauge tracks pursuit. Hull loss ends the run.
- **Campaign** has three authored courses. Pass 12 gates, collect 20 coins, then pass 30 gates and defeat a guardian. You can select any course directly.
- **Time Attack** adds time at each 500 m checkpoint. Use boost and shortcuts to keep ahead of the clock.
- **Survival** allows one hull hit, even in the armored jet.
- **Boss Rush** pits you against Manta, Hydra and Kraken. Fly through three marked cores per guardian, dodging their attacks between openings.
- **Zen** lets you explore indefinitely without hull damage. Pause and select Main Menu to leave.

Difficulty sets your starting speed and hull. Each kilometre raises the tier until Nightmare. Speed ranges from 1× to 2.25× before boost and the speed setting. The first two zones last 500 m each, followed by kilometre-long zones. After 8 km, environments remix. Campaign 2 starts in Crystal Canyon and Campaign 3 starts in Volcanic Rift.

## Hazards

| Encounter | Response |
| --- | --- |
| Moving laser, giant wave, pulsing electric fence | Jump above the danger. Electric fences have inactive intervals. |
| Low bridge | Hold dive until the deck passes. |
| Cargo ship, falling rock, breaching creature | Move away from the impact area. |
| Tornado, whirlpool | Counter the pull early. |
| Drone, tracking missile | Wait for target lock, then move or roll. |
| Rotating blades, closing walls | Follow the marked opening. |
| Mines, split path | Take the safe gate or use boost against a standalone mine. |

## Pickups and rewards

Power gates activate immediately. Magnet attracts coins, Shield absorbs one hit for up to 30 seconds, Turbo boosts with protection, Time Freeze slows animated hazards, Ghost passes through impacts, Double Score lasts 15 seconds, Auto Pilot steers and changes height, and EMP disables nearby electronic hazards.

Each three consecutive gates raises your multiplier up to 5×. Check **Pilot Log** for the selected mode's record, five sequential missions, six badges and a challenge that changes with the local date. Rewards are automatic. A daily challenge pays 75 coins, missions pay 50 and badges pay 20.

In **Hangar**, use Left and Right to preview a choice, then Enter to buy or equip the highlighted item. With the mouse, use the arrows to browse and click the row label to confirm. Swift steers faster, Bastion adds hull and Comet boosts harder. Paint and trail choices are cosmetic. Three boost upgrades reduce energy consumption.

## Build and checks

Use a Visual Studio 2022 x64 Developer Command Prompt with CMake and Ninja installed.

```bat
cmake --preset x64-Release
cmake --build --preset x64-Release --parallel 4
out\build\msvc-release\SolarWake.exe
```

Scores, settings and pilot progress are separate text files beside the executable. Keep all three when moving the game. Debug and Release have separate saves.

```bat
cmake --preset x64-Release -B out/build/check -DSOLARWAKE_TESTS=ON
cmake --build out/build/check --parallel 4
ctest --test-dir out/build/check --output-on-failure
out\build\check\SolarWakeCheck.exe --gpu
```

The last command needs a desktop OpenGL 3.3 driver. It measures hidden-window rendering without VSync. Frame times exclude display presentation and audio. The simulation checks use temporary saves.
