# Steal the Noise: elevator bluff

An Unreal Engine 5.7 C++ prototype for one multiplayer interaction: steal an elevator chime, plant it at another door, and use the diversion to get the keycard out. This is a graybox, not a release or a playable download. The first technical test uses two stations on one floor to isolate the audio mechanic; it does not simulate a moving elevator yet. Configure Git LFS before committing binary Unreal assets.

## Try it in Unreal
1. Install Unreal Engine 5.7 and its C++ build toolchain on an approved machine. Open `StealTheNoise.uproject` and build when prompted.
2. Open or create an **Empty Level** with no level-specific game mode override. The project game mode spawns the test set and two starts at runtime; no external assets or custom map are needed.
3. In the editor's Play settings choose **New Editor Window**, **2 players**, **Play As Listen Server**, and **Create Audio Device for Every Player**. Use headphones; if using one headset for both windows, test each listener separately so the outputs do not mask direction. [Epic's PIE guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/testing-multiplayer-in-unreal-engine)
4. **WASD** to move, **mouse** to look, **E** within reach of a station to use it. Gold is the original elevator, blue the decoy, red the key, and green the exit. The HUD shows the controls, nearby action, and objective state. Grab the key and reach the exit to win; the round resets after five seconds.

## What to verify
- Both clients hear the original bell at the gold station before capture. A single player captures it; no further original bell should play while it is held.
- Only the carrier can plant the chime at the blue station. Both listeners should hear the decoy in the right direction, never a simultaneous original chime. A held chime expires after 20 seconds; the original resumes after a six-second post-plant cooldown.
- Swap roles and test without coaching. Does the second player understand the bluff and have a fair clue? There is no visible elevator activity at the blue station when the decoy plays.
- Test your two windows contesting the key, then walk it to the exit. Verify that only the holder wins and that both windows see the reset. Test a disconnect during carry; the key returns and a held sound is released.

## Checks and limits
Run `python3 Tests/run_rules.py` with a C++17 compiler available. This runs the engine-independent match rules, not UnrealBuildTool or a network/audio playtest. Unreal compilation and the hands-on checks above are still required. No voice capture, live generation, doppelgängers, online matchmaking, external art or hosting in this slice.
