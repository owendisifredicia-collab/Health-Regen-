# Health Regen — GTA San Andreas Android

Configurable automatic health regeneration for **GTA SA 2.10 ARM64 + AML**.

## Features
- Gradual CJ health regeneration using the game's process event and timer.
- Configurable health-per-second rate and damage recovery delay.
- Optional combat cooldown after CJ fires a weapon or receives damage (event-based heuristic).
- Optional restrictions while driving and while wanted.
- Optional custom health ceiling / overheal.
- Settings loaded through AML's native config system.

## Build target
- GTA San Andreas Android 2.10 (64-bit / ARM64)
- Android NDK r27c, C++17
- Official AML Plugin SDK

GitHub Actions builds HealthRegen64.so and packages it with HealthRegen.ini.

## Configuration
The first game launch creates the active AML config automatically. Edit the Health Regen config in AML's config directory, then restart the game.

| Key | Default | Meaning |
|---|---:|---|
| Enabled | 1 | Master switch |
| RegenPerSecond | 2.0 | HP restored per game second |
| RegenDelayMs | 7000 | Delay after CJ takes damage |
| MaxHealth | 0 | 0 uses GTA's native maximum health |
| AllowOverheal | 0 | Allows exceeding native maximum when MaxHealth is set higher |
| RegenWhileFighting | 0 | Allows regen during combat activity |
| CombatCooldownMs | 4000 | Time after CJ attacks / is damaged before regen resumes |
| RegenWhileInVehicle | 1 | Allows regen inside vehicles |
| RegenWhileWanted | 1 | Allows regen with wanted stars |
| MaxFrameDeltaMs | 1000 | Caps elapsed time counted per update; 0 disables the cap |
| MaxFrameDeltaMs | 1000 | Caps elapsed time counted per update; 0 disables the cap |

### Example settings
For faster healing, set RegenPerSecond to 5.0. For a shorter damage delay, set RegenDelayMs to 3000. To use a 150 HP ceiling, set MaxHealth to 150 and AllowOverheal to 1.

## Install
1. Install the compiled .so into the GTA SA AML mods folder.
2. Launch the game once so AML creates the config.
3. Edit the generated Health Regen config.
4. Restart the game after changing settings.

## Notes
The combat check tracks player weapon-fire events and player damage responses. It is not a universal detector for every NPC's hostile state. Health gain is capped by MaxFrameDeltaMs per update to prevent large bursts after frame stalls; user pause/resume resets the timer baseline. Set MaxFrameDeltaMs=0 to disable the cap. The plugin is restricted to the GTA SA Android package. Health gain is capped by MaxFrameDeltaMs per update to prevent large bursts after frame stalls; user pause/resume resets the timer baseline. Set MaxFrameDeltaMs=0 to disable the cap. The plugin is restricted to the GTA SA Android package. No game binary or proprietary game assets are included.
