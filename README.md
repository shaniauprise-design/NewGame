# Steal the Noise
A multiplayer horror game about taking sounds out of the world and planting them elsewhere to mislead a rival. This production branch dresses the playable two-floor elevator bluff route in the Night Service hotel. The match still runs for 90 seconds.

## The listening room

Take the keycard, steal the lower chime and ride upstairs. Plant immediately at the lift or follow the south passage around the slatted screen to the radio. Press **E** there and leave by either aisle. Four seconds later the stolen chime plays at the radio. Reach the service exit with the card before time runs out.

[Room render, build commands, server sizing and test evidence](Docs/LISTENING_ROOM.md)

## What is in source
A bronze and stone elevator bank, walnut guest-room bays, a concierge desk lamp, a carpet runner with woven borders, an upstairs service exit, two connected hotel floors, a service stair, a lift call/ride interaction (instant travel placeholder), an identical original and planted chime, a contested keycard, an upstairs extraction, a 90-second round clock, draws, resets and an escape tally. Footsteps and ambience are in the offline palette; they are not hooked into live play yet.

## First playtest on Windows with Unreal Engine 5.9

1. Extract the entire ZIP into a fresh, writable folder, for example `C:\Games\Noise59`. Keep your previous project folder separate. Sign in to the private repository if GitHub asks.
2. Use Epic Games Launcher 5.9.x and the Visual Studio **Game development with C++** workload. Epic lists Visual Studio 2022 17.14 as the minimum and recommends VS 2026. Include MSVC x64/x86 tools and a Windows SDK at least 10.0.22621.0. [UE 5.9 Windows requirements](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes)
3. Close any existing editor window for this project. Double-click **Playtest.cmd** in the extracted folder. It checks the installed version, builds the editor module, regenerates the eleven project-owned finish materials and opens the editor. For a custom install, open a terminal here and run `.\Playtest.cmd "D:\Epic Games\UE_5.9"` with the actual engine folder.
4. In the Play menu choose **New Editor Window (PIE)**, **2 players** and **Play As Listen Server**. Confirm **Create Audio Device for Every Player** in Play settings. The hotel appears at runtime on the Entry map. If another map opens, create an empty level with Default Player Start and the project game mode. Listen to one window at a time when sharing a headset.
5. Move with WASD and the mouse. Press E to interact and F to call or ride the lift. The ground-floor concierge holds the keycard. Take the chime at the ground lift, then choose the upstairs lift or the radio. Extract at the upper service exit.

### If setup stops

- **Engine check** — use the folder containing the Engine subfolder. Check the installed version under Epic Games Launcher → Unreal Engine → Library. Use Verify on that installation if files are missing.
- **Build error** — in Visual Studio Installer choose Modify, check C++ tools and SDK versions and close Live Coding. Retry after reviewing the first error in `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`.
- **Material error** — check `Saved\Logs\HotelMaterials.log` for the first Python error. Keep Python Editor Script Plugin and Editor Scripting Utilities enabled. The commandlet uses Unreal's bundled Python. Generated assets go to `Content\Hotel\Finishes`.
- **Managed PC** — if Windows policy blocks a tool, use your administrator's approved development setup. The launcher runs with the current user's permissions.
- **Dedicated tests** — use the [separate 5.9 source engine workflow](Docs/LISTENING_ROOM.md#one-duel-per-dedicated-process). The local two-window playtest uses the Launcher editor.

## Verification checklist
- Start both players downstairs. Walk the service stair and confirm it meets the upper deck; check that E does not reach a station on the other floor.
- Hear the original at the lower station. Capture during its tail and confirm both listeners lose the original. Only the holder can plant the identical cue upstairs. Check that it comes from the decoy location for each listener, with no original duplicate. Check attenuation and the capture/cooldown timers.
- Call, then ride the lift. Check that the indicator/prompt agrees on both clients, a sound holder can ride without the lower bell giving them away, and a blocked arrival doesn't move the other player.
- Contest the keycard, escape upstairs and confirm both clients see the winner, score and five-second reset. Let a round reach 90 seconds and verify a draw. Test disconnect while holding each item. Walk players through repeated resets and check spawn placement.
- For a repeatable run, leave the rival downstairs at the gold station. Capture with E, ride up with F, plant with E within 20 seconds, ride down after the 1.25-second lift lockout, take the red keycard, then ride back up and use the green exit. At the lower station the rival should hear the captured tail stop and should be unable to capture while the lift is upstairs. After five seconds verify both players start downstairs, the lift is downstairs, and only the winner gained one escape.
- Swap roles and try the elevator bluff without coaching. Ask what clue could have given away the fake.

Run `python3 Tests/run_rules.py` for engine-independent C++17 rules and PCM tests. They do not compile Unreal modules, test spatial audio, or certify a networked build. The editor Entry map is not a packaged-game level.

[Player experience](Docs/PLAYER_EXPERIENCE.md) · [Photoreal art/import handoff](Docs/ART_HANDOFF.md)

[Hotel production source, inspection render and verification](Docs/NIGHT_SERVICE.md)
