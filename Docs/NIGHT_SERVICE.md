# Night Service • elevator gallery

![Blender inspection render of the upstairs lift bank](upper-bank.jpg)

The photograph-style frame is a CPU Cycles inspection render of the authored route geometry. Blender uses its own procedural shaders, beveled edges, exposure and light conversion. Unreal has separate world-space material graphs and its own renderer. Use a two-player editor session for visual and audio sign-off.

## Play the route

Build from the repository root on Windows with Visual Studio C++ tools, a Windows SDK and Unreal 5.7:

```powershell
.\Tools\BuildEditor.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.7"
```

The build script compiles the editor target and runs the bundled editor Python commandlet to save eleven materials under `Content/Hotel/Finishes`. It replaces the generated graphs at those exact names on subsequent builds. Open the project after that process exits. The arena uses the checked-in geometry schedule in every instance of the normal game mode. Set two players, Listen Server, New Editor Window and one audio device per player. The lobby and upper gallery should have warm pools of light under the downlights, readable silhouettes around the privacy screens and distinct carpet, stone, wood and metal responses when moving the camera.

Stand at the lower pedestal and capture the ringing chime. Ride up, plant at the upper pedestal, then return for the card at the concierge desk. The exit is upstairs beside the green service door. Check both listeners, both role assignments, unobstructed lift arrivals and the reset. Listen for silence at the original and a single identical cue upstairs.

## Source and reproducibility

All route dimensions, material parameters, patterns and inspection geometry were authored for this project. The runtime uses the Unreal Engine basic cube supplied with the engine. There are no downloaded textures or scanned assets in this pass. Existing optional prop imports retain their own documented provenance. Lighting uses local practical fixtures. No external sound service is required.

```sh
python3 Tools/Hotel/route.py
python3 Tests/run_rules.py
blender -b -t 12 --python-exit-code 2 -P Tools/Hotel/preview.py -- /absolute/path/upper-bank.jpg
```

The generator writes the C++ include consumed by the arena. The test checks it against the schedule, validates positive dimensions, samples standing clearance at starts, arrivals and along the upper escape route, and checks fixture coverage at each station. The rules suite covers cue ownership, deadlines, lift calls, escape, reset and deterministic PCM. The preview shows the upper bank from standing height.

Engine-side checks still required include compiling the module and shaders, generating and cooking materials, confirming both clients see identical staging, listening in stereo, checking exposure while walking the stairs, and timing GPU frames on target hardware. The lift remains instant travel. The hour-scale campaign and Steam build are outside the implemented route.
