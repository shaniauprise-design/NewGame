# Steal the Noise
A multiplayer horror game about taking sounds out of the world and planting them elsewhere to mislead a rival. This production branch dresses the playable two-floor elevator bluff route in the Night Service hotel. The match still runs for 90 seconds.

## The listening room

Take the keycard, steal the lower chime and ride upstairs. Plant immediately at the lift or follow the south passage around the slatted screen to the radio. Press **E** there and leave by either aisle. Four seconds later the stolen chime plays at the radio. Reach the service exit with the card before time runs out.

[Room render, build commands, server sizing and test evidence](Docs/LISTENING_ROOM.md)

## What is in source
A bronze and stone elevator bank, walnut guest-room bays, a concierge desk lamp, a carpet runner with woven borders, an upstairs service exit, two connected hotel floors, a service stair, a lift call/ride interaction (instant travel placeholder), an identical original and planted chime, a contested keycard, an upstairs extraction, a 90-second round clock, draws, resets and an escape tally. Footsteps and ambience are in the offline palette; they are not hooked into live play yet.

## Open and test on an approved Unreal 5.7 machine
1. Build the editor target, for example on Windows: `powershell -File Tools/BuildEditor.ps1 -EngineRoot "C:/Program Files/Epic Games/UE_5.7"`. The script also generates the eleven project-owned hotel materials. Open the project after the script finishes.
2. Open an **Empty Level** without a level-specific game mode or custom player starts. Use **Default Player Start**. The game mode spawns the test set and starts at runtime.
3. Choose **New Editor Window**, **2 players**, **Play As Listen Server**, and **Create Audio Device for Every Player** in Play settings. [Epic's multiplayer editor guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/testing-multiplayer-in-unreal-engine). Evaluate one listener at a time if both windows share a headset.
4. **WASD** moves, **mouse** looks, **E** interacts, and **F** calls or rides the lift. Use the east service stair as the alternate route. The ground-floor lift is the original source, the upper lift is the decoy, the card is at the concierge desk and the upper service exit is extraction.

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
