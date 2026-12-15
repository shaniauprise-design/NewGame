# Night Service • the listening room

![Blender Cycles inspection render of the listening room and radio](listening-room.jpg)

This is a CPU Blender render of the generated upper-room geometry. Its shaders, edge bevels, exposure and photometric conversion belong to the inspection scene. Unreal material generation, image quality, shadow readability and frame times await an editor run.

## Play both sides

Follow the two-player setup in the [project guide](../README.md). As the carrier, collect the concierge card, capture the lower chime and ride up. Use E at the upper lift for an immediate bluff, or walk south past the right end of the slatted screen and arm the glowing radio within the 20-second hold. Leave the room via either aisle. The same chime plays once at the radio four seconds later, followed by six seconds of source cooldown. Extraction still requires the card. A committed radio cue stays in the room if its planter disconnects. Escape and timeout cancel it.

As the rival, stand near the service exit and compare the two approaches. Listen separately in each client. Check the original tail stops on capture, the rival cannot arm the radio, and the sound stays at the chosen emitter as the carrier moves. Try intercepting the route, swapping roles, exiting during the delay and letting the clock expire. The tactical question is whether the delayed sound buys enough time to clear the screen unseen.

## Art and geometry

The room uses project-authored centimeter dimensions, procedural material patterns and engine cube instances. The back bar, radio grille, brass dial, wall lamps, screen, carpet and banquette share the existing source palette. The two lamp pools use 410 lm at 2650 K and the cabinet light uses 345 lm at 3050 K. The material graph uses grain to vary roughness and pixel derivatives to reduce distant fabric and metal shimmer. These are generated material inputs. Check them in motion after shader compilation.

| Whole arena source budget | Observed | Limit |
|---|---:|---:|
| Decorative instances | 490 | 520 |
| Finish batches | 11 | 12 |
| Local lights | 22 | 22 |
| Largest attenuation radius | 580 cm | 580 cm |

Dedicated server targets omit the finish batches, markers and practical lights from arena construction. They retain structural collision and station coordinates. These counts exclude structural cubes and actors. Actual draw calls, shadow cost, package size and GPU time remain unmeasured. Provisional client goal is p95 GPU time below 16.7 ms at 1080p on a documented target GPU.

```sh
python3 Tools/Hotel/route.py
python3 Tests/run_rules.py
blender -b -t 10 --python-exit-code 2 -P Tools/Hotel/preview.py -- --lounge /absolute/path/listening-room.jpg
```

Use Python 3.10+ and a C++17 compiler for the portable suite. The checked-in schedule must equal the generator output. The test samples clearance along both approaches and the exit route and checks five station sightlines against structural boxes. Unreal collision, character movement and actual listening are separate tests.

## One duel per dedicated process

Two players share one authoritative arena. The game session caps admissions and the game mode checks capacity again when creating each player. Each world owns its round clock, lift, scores, pending radio, unique match ID and event sequence. Each pawn shares a four-action burst budget across E and F, replenished at eight actions per second. This limits server work after RPC receipt. It does not bound transport queues or connection bandwidth. Clients receive the emitter index, match ID and a serial over the arena channel and synthesize PCM locally. Each listener rejects repeated and older serials.

Use an approved UE 5.9 **source build**, its Win64 C++ toolchain and SDK, and matching game source. [Epic dedicated server setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine?application_version=5.9)

From the repository root in PowerShell, supply the source build path and a fresh log directory. The build script runs editor material generation, builds the Development Server and Client targets and cooks Entry for each platform. Use the actual project binaries from Binaries/Win64 so the probe owns the processes it starts.

```powershell
.\Tools\BuildDuels.ps1 -EngineRoot "D:\UE59-source"
python Tests/duel_processes.py --server Binaries/Win64/StealTheNoiseServer.exe --client Binaries/Win64/StealTheNoiseClient.exe --matches 2 --logs Saved/Duels/first
python Tests/duel_processes.py --validate-only --matches 2 --logs Saved/Duels/first
```

The probe launches separate loopback servers on consecutive ports starting at 17777 with two stationary development clients each. Each client sends 400 alternating station and lift presses at 20 Hz through the gameplay RPCs. Servers record admissions on request 400. Each client must report two or more shared source events from the correct server, in order. The check permits startup skew and one final in-flight event. The probe uses null rendering and disabled audio and checks playback requests only. Close the test with a normal rendered two-listener session to verify audible timing, direction and the moving bluff. Manually attempt a third join and verify rejection, then disconnect one player and confirm the slot is reusable.

## Measurements and gates

A single-threaded Linux C++ simulation interleaved 512 independent rule objects for ten simulated seconds. Each of 1,024 input budgets saw 16 attempts per frame at 64 frames per simulated second. Of 10,485,760 checks, 84,992 passed the gate and 10,400,768 were rejected. All 2,048 simulated listener deliveries passed, including rejection of duplicate, stale and invalid emitter events. Scripted game transitions were injected separately from the input pressure. The log parser passed synthetic wrong-match, duplicate, missing-event and incomplete-input cases. No Unreal server or client ran on this host.

Start hardware testing at one match per process and two concurrent matches per host. Increase simultaneous process count only after measuring a 30-minute moving-player soak at each tier. Record CPU cores occupied per process, private memory high-water mark, p95 and p99 server frame time, outbound bytes per second, RPC backlog, disconnects and mismatched playback events. Provisional targets are p95 server frame time below 33.3 ms at 30 Hz, zero cross-match events, zero unexplained disconnects and at least 30% CPU, memory and egress headroom. Establish host density using the lowest measured resource limit, then confirm it under concurrent load. Two active players per full match means 100 active players need 50 matches. Host count and supported concurrency are unmeasured.
