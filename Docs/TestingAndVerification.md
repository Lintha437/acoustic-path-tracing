# Testing & Verification

This document records the verification procedures and observed results for **AcousticPathTracing** (`AcousticPathTracing.uplugin`) and its standalone **AcousticPathTracingDemo** test project (`AcousticPathTracing.uproject`).

## Verification Matrix

| Check | Command / Scope | Observed Result |
| --- | --- | --- |
| **Editor Target Build** | `Build.bat AcousticPathTracingDemoEditor Win64 Development -Project=AcousticPathTracing.uproject -WaitMutex` | Passed (`ExitCode = 0`) |
| **Game Target Build** | `Build.bat AcousticPathTracingDemo Win64 Development -Project=AcousticPathTracing.uproject -WaitMutex` | Passed (`ExitCode = 0`) |
| **Isolated Plugin Packaging (`RunUAT BuildPlugin`)** | `RunUAT.bat BuildPlugin -Plugin=Plugins/AcousticPathTracing/AcousticPathTracing.uplugin -TargetPlatforms=Win64 -Rocket` (`UnrealEditor`, `UnrealGame Development`, `UnrealGame Shipping`) | Passed (`ExitCode = 0`, `BUILD SUCCESSFUL`) |
| **Visual Studio Project Generation** | `./Scripts/GenerateVisualStudioProjects.ps1 -EngineRoot '<UE5_ROOT>'` | Passed (`AcousticPathTracing.sln`, `.slnx`, `Automation_AcousticPathTracing.sln`, `.slnx` verified) |
| **Unreal Automation Suite** | `UnrealEditor-Cmd.exe AcousticPathTracing.uproject -Unattended -NullRHI -NoSound -ExecCmds="Automation RunTests AcousticPathTracing+AcousticPathTracingDemo"` | Passed (`2/2` tests: `AcousticPathTracing.Audio.AcousticPathTracing`, `AcousticPathTracingDemo.Level.StandaloneParity`) |
| **Standalone `-game` Launch** | `UnrealEditor-Cmd.exe AcousticPathTracing.uproject -game -Unattended -NullRHI -NoSound -Benchmark -FPS=60 -Seconds=2` | Passed (`ExitCode = 0`, loads `/Game/Levels/AcousticLevel`) |
| **Level Composition Check** | Loaded `/Game/Levels/AcousticLevel` (`91` actors, `DefaultGameMode = AAcousticDemoGameMode`, all 4 stations + `WaterBodyLake` + `ObstructionController` cycle) | Passed (`0` errors, `0` warnings) |
| **Doxygen API Documentation** | `doxygen Doxyfile` (`WARN_AS_ERROR = FAIL_ON_WARNINGS`) | Passed (`ExitCode = 0`, `0` warnings) |
| **Repository & Git LFS Checks** | `python Scripts/validate_repository.py --project AcousticPathTracing` and `git lfs fsck --pointers HEAD` | Passed (`Git LFS fsck OK`) |

## Interactive Walkthrough Checklist (`AcousticLevel`)

When opening `AcousticPathTracing.uproject` in Unreal Editor and pressing **Play**:

1. **Spawn Promenade (`Y = 0`)**: Confirm play starts in **First Person** mode (`BP_FirstPersonCharacter`), HUD telemetry (`H` toggles) shows low outdoor `EnclosureRatio` (`~0.2–0.3`) and `Submerged: NO`, and pressing **`V`** switches cleanly to **Third Person** (`BP_ThirdPersonCharacter`) and back while preserving position and view direction. Walk over `Button_Color_1/2/3` to verify Dark, Light, and Colorful theme switching.
2. **Station 1 (`Y = -34000`)**: Step onto `Sender_Spawn_To_Orbit` to hear `OrbitAudioEmitter` clock pulses rotating 360 degrees around the pawn head; step onto `Button_ToggleOrbit` to toggle playback.
3. **Station 2 (`Y = -16000`)**: Step onto `Sender_Spawn_To_Obstruction`, walk inside the chamber, and press **`E`** (or step on `Button_ObsModeSwitch`) to compare `Unobstructed` -> `PartialObstacle` (open-air Maekawa diffraction) -> `FullObstacle` (Mass Law wall occlusion).
4. **Station 3 (`Y = +16000`)**: Step onto `Sender_Spawn_To_WaterPool`, climb `Pool_Exterior_Ramp`, enter `Outdoors_WaterBodyLake` (driven by UE5 native `APhysicsVolume` water physics and `PhysSwimming`), dive with **`C`** (`Submerged: YES`, `GainHF = 0.08`, `190 Hz` LPF, `4.0x` underwater scale), hold **`Space`** to swim upward, and release keys to settle naturally downward under gravity and fluid friction without hovering.
5. **Station 4 (`Y = +34000`)**: Step onto `Sender_Spawn_To_Hall`, walk through the West doorway into the stone hall, and verify `EnclosureRatio`, `CeilingEnclosureRatio`, and `DecayTimeSeconds` rise smoothly around the ticking `Hall_ClockBeacon` with smooth reverb tailing and no repeated discrete clock-strike echoes.
