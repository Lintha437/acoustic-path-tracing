# Architecture

## Repository Layout

```text
acoustic-path-tracing/
├── AcousticPathTracing.uproject          # UE 5.9 test project descriptor
├── Config/                               # DefaultEngine, DefaultGame, DefaultInput
├── Content/
│   ├── Audio/Test/                       # Synthesized clock & footstep SoundWaves
│   ├── Input/                            # Enhanced Input actions and IMC_AcousticDemo
│   ├── Levels/AcousticLevel.umap         # Standalone 4-station acoustic test lab
│   └── Materials/                        # Basic grid & solid materials
├── Docs/                                 # Architecture, integration, and testing docs
├── Plugins/
│   └── AcousticPathTracing/              # Self-contained runtime acoustic plugin
│       ├── AcousticPathTracing.uplugin
│       └── Source/AcousticPathTracing/
├── Scripts/                              # VS solution helper and repository CI checks
└── Source/
    ├── AcousticPathTracingDemo.Target.cs
    ├── AcousticPathTracingDemoEditor.Target.cs
    └── AcousticPathTracingDemo/          # Lightweight GASP-free demo host module
```

## Module Boundaries

### 1. `AcousticPathTracing` Plugin (`Plugins/AcousticPathTracing/`)

- **Zero host dependency**: Depends solely on Unreal Engine modules (`Core`, `CoreUObject`, `Engine`, `AudioMixer`, `DeveloperSettings`, `InputCore`, `PhysicsCore`, `Water`).
- **Core subsystems & helpers**:
  - `UAcousticAudioSubsystem` (`UTickableWorldSubsystem`): Initializes only on client/standalone worlds with a local listener (`!IsRunningDedicatedServer()`), probes spherical room enclosure (Fibonacci sphere, 26 directions amortized at 9 rays/tick) around the possessed pawn head (`ResolvePawnHeadLocation`), drives `UReverbEffect` or a project-configured `USubmixEffectReverbPreset`, caches `AWaterBody` polygons via `GAcousticWaterCache`, and updates active spatial `UAudioComponent` emitters with Mass Law wall-thickness attenuation, Maekawa Fresnel diffraction, ISO 9613-1 air absorption, mixed water-air ray segmentation, 1-hop early reflections, and `4.0x` underwater scaling.
  - `UAcousticAudioLibrary`: Blueprint and C++ helpers (`PlaySpatialSoundAtLocation`, `PlaySpatialSoundAttached`, `PlaySpatialFoleyEvent`, `PlaySpatialFoleyFromNotify`, `ConfigureDefaultAttenuationAsset`) that pre-configure `UAudioComponent` attenuation, LPF, and reverb send via `FAudioDevice::CreateComponent` before `Play()` to prevent loud frame-0 unfiltered pops.
  - `UAcousticAudioSettings` (`UDeveloperSettings`): Exposes all physics constants, volume multipliers, socket names, and optional asset overrides under **Project Settings -> Plugins -> Acoustic Path Tracing** (`DefaultGame.ini`), falling back to procedural attenuation/reverb when assets are unset.
  - **Interactive Test Actors**: `AOrbitAudioEmitter`, `AAcousticSurfaceBeacon` (`WaterBuoy` / `TickingClock`), and `AAcousticObstructionController` (`Unobstructed` / `PartialObstacle` / `FullObstacle`).

### 2. `AcousticPathTracingDemo` Host Module (`Source/AcousticPathTracingDemo/`)

- Provides a self-contained playable environment for `AcousticLevel.umap` with no dependency on external character/animation sample packs:
  - `AAcousticDemoGameMode` / `AAcousticDemoPlayerController`: Registers `IMC_AcousticDemo` Enhanced Input context and shortcuts (`V` camera toggle, `H` HUD toggle).
  - `AAcousticDemoCharacter`: Standard `ACharacter` supporting WASD movement, mouse look, sprint, jump, `E` interaction, UE5 `WaterBody` swimming/diving (`EvaluateWaterSubmersionAtPoint`), and cadence-driven spatial footsteps via `UAcousticAudioLibrary::PlaySpatialFoleyEvent`.
  - `AAcousticDemoHUD`: Canvas telemetry overlay displaying live `FAcousticEnvironmentState` and nearest-beacon `FAcousticSourcePathResult`.
  - `AcousticDemoFixtures`: Native C++ `AAcousticDemoBlock`, `AAcousticDemoButton`, `AAcousticDemoTeleporterDest`, `AAcousticDemoTeleporterSender`, and `AAcousticDemoThemeManager`.
