# AcousticPathTracing

**AcousticPathTracing** is a standalone, zero-dependency Unreal Engine 5.9+ runtime C++ plugin for client-side physical acoustic path tracing, material-aware solid and liquid transmission physics, speed-of-sound early reflections, dynamic environmental reverberation synthesis, and 360-degree binaural spatialization.

This repository provides both:
1. **The reusable `AcousticPathTracing` plugin** ([Plugins/AcousticPathTracing/](Plugins/AcousticPathTracing/README.md)) ready to drop into any UE5 C++ or Blueprint project.
2. **A ready-to-open Unreal Engine 5.9 test project** (`AcousticPathTracing.uproject`) featuring a self-contained **AcousticLevel** (`/Game/Levels/AcousticLevel`) with native C++ player movement, UE5 `WaterBody` swimming, real-time acoustic HUD telemetry, and four isolated acoustic test stations—requiring no external character or animation asset packs.

---

## Key Acoustic Features

- **Client-Only Execution**: `UAcousticAudioSubsystem` activates only on worlds with a local listener (`!IsRunningDedicatedServer()`), imposing zero tick or trace overhead on dedicated servers.
- **Physical Spatial Attenuation & HRTF**: Configures `USoundAttenuation` (`Inverse` `1/r` rolloff, HRTF spatialization, ISO 9613-1 air absorption LPF `20000 -> 4330 Hz`, listener focus, and optional submix sends; coarse native `bEnableOcclusion` is disabled so `UAcousticAudioSubsystem` acts as the single authoritative solver).
- **Spherical Listener Environment Probes & Pawn-Head Reception**: Traces amortized Fibonacci-sphere probe rays (`26` directions, `9` rays/tick) from the possessed pawn's head/ear location (`ResolvePawnHeadLocation` + `SetAudioListenerOverride`) to measure `EnclosureRatio`, `CeilingEnclosureRatio`, and `MeanFreePathCm`.
- **Dynamic Reverb Synthesis**: Drives either a project-assigned `USubmixEffectReverbPreset` or a procedural `UReverbEffect` fallback across outdoor dry air, semi-enclosed chambers, large stone halls, and dark underwater environments (`GainHF = 0.08`).
- **Wall-Thickness Mass Law, Maekawa Diffraction & Mixed Water-Air Segmentation**:
  - Paired forward/reverse `ECC_Visibility` traces evaluate actual barrier thickness and `UPhysicalMaterial` density (`2.2 g/cm^3` default masonry fallback).
  - Partial barriers with open lateral or overhead air routes apply Maekawa/Kurze–Anderson Fresnel diffraction instead of solid-wall over-attenuation.
  - Stratified 3D liquid/air ray segmentation (`GAcousticWaterCache`) evaluates `AWaterBody` and `APhysicsVolume(bWaterVolume)` boundaries with `1480 m/s` liquid sound speed, `0.16` Rayleigh air-water transmission loss, `190–320 Hz` submerged ear coupling, and configurable `4.0x` `UnderwaterVolumeMultiplier`.
- **Frame-Zero Pre-Configured Playback**: `UAcousticAudioLibrary` uses `FAudioDevice::CreateComponent` before `Play()` so short transients (such as underwater footsteps) never emit an unfiltered frame-0 pop.

---

## Environment Requirements

Do not rely on machine-specific paths; configure your local environment with the following verified toolchain requirements:

| Requirement | Supported Version / Details |
| --- | --- |
| **Operating System** | Windows 10 / Windows 11 (64-bit) |
| **Unreal Engine** | Unreal Engine **5.9** (with `Water` and `EnhancedInput` built-in plugins enabled) |
| **Compiler & IDE** | Visual Studio 2022 or Visual Studio 2026 with *Game development with C++*, *Desktop development with C++*, *.NET desktop development*, .NET SDK, and Windows 10/11 SDK |
| **Version Control** | Git 2.40+ with **Git LFS** (`git lfs install --local`) |
| **Scripting & Docs (Optional)** | Python **3.10+** (for `Scripts/validate_repository.py`), Doxygen **1.10+** (for `doxygen Doxyfile`) |

Set `UE_ROOT` (or pass `-EngineRoot`) to your local Unreal Engine 5.9 installation directory when running CLI build or solution-generation scripts.

---

## Quick Start: Opening & Running the Test Project

### 1. Clone and Pull LFS Assets

```powershell
git clone <REPOSITORY_URL>
cd acoustic-path-tracing
git lfs install --local
git lfs pull
```

### 2. Generate Visual Studio Project Files & Build

Generate `.sln` / `.slnx` files (or right-click `AcousticPathTracing.uproject` in Explorer and choose **Generate Visual Studio project files**):

```powershell
./Scripts/GenerateVisualStudioProjects.ps1 -EngineRoot '<UE5_ROOT>'
```

Build both `Win64 Development` targets from PowerShell:

```powershell
$project = (Resolve-Path .\AcousticPathTracing.uproject).Path
$build = Join-Path $env:UE_ROOT 'Engine\Build\BatchFiles\Build.bat'
& $build AcousticPathTracingDemoEditor Win64 Development "-Project=$project" -WaitMutex
& $build AcousticPathTracingDemo Win64 Development "-Project=$project" -WaitMutex
```

### 3. Open in Unreal Editor and Play `AcousticLevel`

Double-click `AcousticPathTracing.uproject` to open `/Game/Levels/AcousticLevel` directly in Unreal Editor and press **Play (PIE)**.

#### Four Isolated Test Stations

| Station | Location (`Y`) | What It Tests |
| --- | --- | --- |
| **Spawn Promenade** | `Y = 0` | Outdoor dry air baseline (`Enclosure ~0.2–0.3`), intra-level teleporter pads (`Sender_Spawn_To_*`), and Dark / Light / Colorful level theme buttons. |
| **1. Stereo Clock Orbit** | `Y = -34000` | `AOrbitAudioEmitter` orbiting at `400 cm` radius (`4.0x` gain) with binaural HRTF clock pulses and `Button_ToggleOrbit` pressure plate. |
| **2. Obstruction Chamber** | `Y = -16000` | `AAcousticObstructionController` cycling `Unobstructed` -> `PartialObstacle` (blue open-air Maekawa diffraction baffle) -> `FullObstacle` (red sealed Mass Law wall) via **`E`** or `Button_ObsModeSwitch`. |
| **3. Deep UE5 Water Pool** | `Y = +16000` | `WaterZone` + `WaterBodyLake` (`290 cm` deep) with smooth entry/exit ramps, floating `Outdoors_WaterSurfaceBeacon`, submerged `190 Hz` LPF (`4.0x` underwater boost), and underwater wading footsteps. |
| **4. Enclosed Reverb Hall** | `Y = +34000` | Stone hall (`2400 x 1800 x 1200 cm`) with West doorway transition, occlusion baffles, `Hall_ClockBeacon`, and live `Enclosure` / `Ceiling` / `DecayTime` escalation. |

#### Controls

| Input | Action |
| --- | --- |
| `W` / `A` / `S` / `D` | Walk / Swim forward, strafe, backward |
| `Mouse` | Look yaw / pitch |
| `Left Shift` | Sprint on land / Fast swim in water |
| `Space` | Jump on land / Swim upward in water |
| `C` or `Left Ctrl` | Dive downward while submerged |
| `E` | Cycle obstruction barrier inside Station 2 or press nearby floor button |
| `V` | Toggle Third-Person / First-Person camera perspective (First Person default) |
| `H` | Show / hide live acoustic telemetry HUD |

---

## Real-Project Integration Guide (Production Projects)

Follow these steps to integrate `Plugins/AcousticPathTracing` into an existing UE 5.9+ C++ or Blueprint game project. Full details are also maintained in [Docs/IntegrationGuide.md](Docs/IntegrationGuide.md).

### Step 1: Add the Plugin to Your Project

Add as a Git submodule inside your project's `Plugins/` folder (or copy `Plugins/AcousticPathTracing/` excluding `Binaries/` and `Intermediate/`):

```powershell
git submodule add <REPOSITORY_URL> Plugins/AcousticPathTracing
```

> If your target repository is structured with this repo's root layout, copy only `Plugins/AcousticPathTracing/` into `<YourProject>/Plugins/AcousticPathTracing/`.

Enable **AcousticPathTracing** and **Water** in `<YourProject>.uproject`:

```json
{
  "Plugins": [
    { "Name": "AcousticPathTracing", "Enabled": true },
    { "Name": "Water", "Enabled": true }
  ]
}
```

### Step 2: Link the Module in C++ (`.Build.cs`)

In `<YourProject>/Source/<YourModule>/<YourModule>.Build.cs`:

```csharp
PublicDependencyModuleNames.AddRange(new[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "AcousticPathTracing"
});
```

Blueprint-only projects can use all `UAcousticAudioLibrary`, `UAcousticAudioSubsystem`, `AOrbitAudioEmitter`, `AAcousticSurfaceBeacon`, and `AAcousticObstructionController` nodes without modifying `.Build.cs`.

### Step 3: Configure `Config/DefaultGame.ini`

The plugin works immediately with zero project assets via procedural `USoundAttenuation` and `UReverbEffect` fallbacks. To wire production submixes, attenuation presets, ambient exclusions, and character foot sockets, add the following to `Config/DefaultGame.ini` (or edit **Project Settings -> Plugins -> Acoustic Path Tracing**):

```ini
[/Script/AcousticPathTracing.AcousticAudioSettings]
DefaultAttenuationAsset=/Game/Audio/YourAttenuation.YourAttenuation
ReverbSubmixAsset=/Game/Audio/Mix/YourReverbSubmix.YourReverbSubmix
ReverbPresetAsset=/Game/Audio/Mix/Effects/YourReverbPreset.YourReverbPreset
+AmbientExclusionPathFragments=/Game/Audio/Music/
+AmbientExclusionPathFragments=/Game/Audio/Ambient/
AirSoundSpeedCmPerSec=34300.0
LiquidSoundSpeedCmPerSec=148000.0
MaxEnvironmentRayCm=6500.0
MaxAudibleSourceTraceCm=20000.0
MinAudibleAmplitudeThreshold=0.025
EmitterVolumeMultiplier=4.0
GlobalVolumeMultiplier=1.0
UnderwaterVolumeMultiplier=4.0
LeftFootSocketName=foot_l
RightFootSocketName=foot_r
```

### Step 4: C++ Implementation & Integration Examples

#### A. Spawn 3D Sounds & Foley with Frame-Zero Acoustic Evaluation

```cpp
#include "AcousticAudioLibrary.h"

void AMyCharacter::PlayFootstep(uint8 FootIndex)
{
    // Automatically attaches to LeftFootSocketName/RightFootSocketName and evaluates
    // wall occlusion, Maekawa diffraction, and water-air boundary crossings before Play().
    UAcousticAudioLibrary::PlaySpatialFoleyEvent(
        this,
        FootstepSound,
        FootIndex,
        1.0f,
        1.0f,
        /*bCheckCanPlayInterface=*/ false);
}

void AMyWeapon::FireAtLocation(const FVector& MuzzleLocation)
{
    UAcousticAudioLibrary::PlaySpatialSoundAtLocation(
        this,
        FireSound,
        MuzzleLocation,
        GetActorRotation(),
        1.0f,
        1.0f);
}
```

#### B. Query Live Room Acoustics & Occlusion in Gameplay Systems

```cpp
#include "AcousticAudioSubsystem.h"
#include "AcousticAudioTypes.h"

void UMyStealthAudioSensor::EvaluateNoiseToPlayer(const FVector& NoiseOrigin, float NoiseScale) const
{
    const UWorld* World = GetWorld();
    const UAcousticAudioSubsystem* Acoustics = World ? World->GetSubsystem<UAcousticAudioSubsystem>() : nullptr;
    if (!Acoustics)
    {
        return;
    }

    const FAcousticEnvironmentState Env = Acoustics->GetCurrentEnvironmentState();
    const FVector EarPos = UAcousticAudioSubsystem::ResolvePawnHeadLocation(*GetOwner());

    TArray<const AActor*> Ignored;
    Ignored.Add(GetOwner());

    const FAcousticSourcePathResult Path = UAcousticAudioSubsystem::EvaluateSourceAcousticPath(
        *World, NoiseOrigin, EarPos, Env, Ignored, NoiseScale, Env.bListenerSubmerged);

    if (!Path.bBelowAudibleThreshold)
    {
        // Use Path.TransmissionGain, Path.LowPassCutoffHz, Path.bHasOpenAirPath, Path.LiquidPathCm
    }
}
```

#### C. Physical Materials, Water Volumes & Existing `UAudioComponent`s

- **Walls & Floors**: Assign `UPhysicalMaterial` assets (`Density` drives Mass Law attenuation; `Restitution` drives 1-hop early reflection brightness) and ensure solid blockers block `ECC_Visibility`.
- **Water**: Place UE5 `AWaterBody` or `APhysicsVolume` (`bWaterVolume = true`). `GAcousticWaterCache` caches liquid boundaries automatically and skips segmentation on dry worlds.
- **Automatic Discovery**: Any active 3D `UAudioComponent` (`bAllowSpatialization = true`, `bIsUISound = false`) is automatically discovered within `0.10 s` unless its sound path matches `AmbientExclusionPathFragments`.

---

## Testing, Validation & API Documentation

Run repository metadata & Git LFS pointer checks:

```powershell
python Scripts/validate_repository.py --project AcousticPathTracing
git lfs fsck --pointers HEAD
```

Run the plugin and demo Automation test suites headless:

```powershell
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = (Resolve-Path .\AcousticPathTracing.uproject).Path
& $editor $project -Unattended -NullRHI -NoSound -NoSplash '-ExecCmds=Automation RunTests AcousticPathTracing+AcousticPathTracingDemo' '-TestExit=Automation Test Queue Empty'
```

Verify isolated standalone plugin packaging with Unreal Automation Tool (`BuildPlugin`):

```powershell
$uat = Join-Path $env:UE_ROOT 'Engine\Build\BatchFiles\RunUAT.bat'
$plugin = (Resolve-Path .\Plugins\AcousticPathTracing\AcousticPathTracing.uplugin).Path
& $uat BuildPlugin "-Plugin=$plugin" -Package='<TempOutputDir>' -TargetPlatforms=Win64 -Rocket
```

Generate the HTML C++ API reference (`Saved/Doxygen/html/index.html`, zero warnings required):

```powershell
doxygen Doxyfile
```

See [Docs/TestingAndVerification.md](Docs/TestingAndVerification.md) for verified build and test results, [Docs/Architecture.md](Docs/Architecture.md) for module boundaries, and [CONTRIBUTING.md](CONTRIBUTING.md) for Git Flow conventions.

---

## License

## License

This project is licensed under **The MIT License** — see [LICENSE](LICENSE) (`Copyright (c) 2026 Fadewstz (lintha437@gmail.com)`).
Bundled Unreal Engine 5 template character, animation, and input assets under `Content/Characters/`, `Content/FirstPerson/`, `Content/ThirdPerson/`, and `Content/Input/` are included for standalone test-project playability and remain subject to the Unreal Engine EULA.
