# Architecture

## Repository Layout

```text
acoustic-path-tracing/
├── AcousticPathTracing.uproject          # UE 5.9 test project descriptor
├── Config/                               # DefaultEngine, DefaultGame, DefaultInput
├── Content/
│   ├── Audio/Test/                       # Synthesized clock & footstep SoundWaves
│   ├── Characters/Mannequins/            # UE 5.9 Mannequin meshes, animations & IK rigs
│   ├── FirstPerson/                      # UE 5.9 First Person character template (default)
│   ├── Input/                            # UE 5.9 Enhanced Input actions & mapping contexts
│   ├── Levels/AcousticLevel.umap         # Standalone 4-station acoustic test lab
│   ├── Materials/                        # Basic grid & solid materials
│   └── ThirdPerson/                      # UE 5.9 Third Person character template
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
  - `UAcousticAudioSubsystem` (`UTickableWorldSubsystem`): Initializes only on client/standalone worlds with a local listener (`!IsRunningDedicatedServer()`), probes spherical room enclosure (Fibonacci sphere, 26 directions amortized at 9 rays/tick) around the possessed pawn head (`ResolvePawnHeadLocation`), drives `UReverbEffect` or a project-configured `USubmixEffectReverbPreset`, caches `AWaterBody` polygons via `GAcousticWaterCache`, and updates active spatial `UAudioComponent` emitters with Mass Law wall-thickness attenuation, Maekawa Fresnel diffraction, ISO 9613-1 air absorption, mixed water-air ray segmentation, onset-only Next-Event-Estimation (NEE) sub-Haas early reflections (`12` probe rays connected directly to the listener head, weighted smoothly by incidence-vs-reflection angle ratio `EvaluateReflectionAngularAttenuation`, `10..45 ms`, true image-source path distance) exclusively for brief impulses (`<= 0.65 s`) inside enclosed or submerged spaces, and `4.0x` underwater scaling.
  - `UAcousticAudioLibrary`: Blueprint and C++ helpers (`PlaySpatialSoundAtLocation`, `PlaySpatialSoundAttached`, `PlaySpatialFoleyEvent`, `PlaySpatialFoleyFromNotify`, `ConfigureDefaultAttenuationAsset`) that pre-configure `UAudioComponent` attenuation, LPF, and reverb send via `FAudioDevice::CreateComponent` before `Play()` to prevent loud frame-0 unfiltered pops.
  - `UAcousticAudioSettings` (`UDeveloperSettings`): Exposes all physics constants, volume multipliers, socket names, and optional asset overrides under **Project Settings -> Plugins -> Acoustic Path Tracing** (`DefaultGame.ini`), falling back to procedural attenuation/reverb when assets are unset.
  - **Interactive Test Actors**: `AOrbitAudioEmitter`, `AAcousticSurfaceBeacon` (`WaterBuoy` / `TickingClock`), and `AAcousticObstructionController` (`Unobstructed` / `PartialObstacle` / `FullObstacle`).

### 2. `AcousticPathTracingDemo` Host Module (`Source/AcousticPathTracingDemo/`)

- Provides a self-contained playable environment for `AcousticLevel.umap` built on Unreal Engine 5.9's built-in First Person and Third Person character templates:
  - `AAcousticDemoGameMode` / `AAcousticDemoPlayerController`: Defaults to Unreal Engine's First Person character (`BP_FirstPersonCharacter`), ensures any `AWaterBody` basin in the level is paired with a matching native UE5 `APhysicsVolume` (`bWaterVolume = true`) for Archimedes buoyancy and swimming physics, registers UE 5.9 `IMC_Default` and `IMC_MouseLook` Enhanced Input mapping contexts, and binds **`V`** to switch seamlessly at runtime between First Person and Third Person (`BP_ThirdPersonCharacter`) while preserving world transform, view orientation, and swimming state (`E` interact, `H` HUD toggle, `Shift` sprint/fast swim).
  - `AAcousticDemoPlayerCameraManager`: Applies first-person pitch bounds (`[-70, 80]` deg) in 1P mode and full orbit pitch bounds (`[-89, 89]` deg) in 3P mode.
  - `UAcousticDemoCharacterAudioBridgeComponent`: Dynamically attaches to possessed First/Third Person template characters, configures native `UCharacterMovementComponent::PhysSwimming` parameters (`bCanSwim = true`, `Buoyancy = 0.95`, `BrakingDecelerationSwimming = 0.0`), adds vertical swim input (`Space` / `C`), and triggers cadence-driven spatial concrete footsteps (`SC_GaspFootstep_Walk` / `SC_GaspFootstep_Run`) via `UAcousticAudioLibrary::PlaySpatialFoleyEvent`.
  - `AAcousticDemoCharacter`: Optional native `ACharacter` fallback class if blueprint template pawns are overridden or absent.
  - `AAcousticDemoHUD`: Canvas telemetry overlay displaying active view mode, live `FAcousticEnvironmentState`, and nearest-beacon `FAcousticSourcePathResult`.
  - `UAcousticDemoFloatingTextSubsystem`: Runtime `UTickableWorldSubsystem` that discovers all world-space `UTextRenderComponent` labels (placed signs and fixture labels), applies the unlit translucent outer-outline SDF material (`/Game/Materials/M_FloatingText_Outlined`, exposing `TextBrightness`, `OutlineColor`, and edge thresholds), clones offline `UFont` assets with 1:1 padded glyph quad/UV bounds and compensated kerning so outer outlines never clip at glyph edges while keeping tight letter spacing, and continuously orients them along both horizontal (yaw) and vertical (pitch) axes with zero roll toward the active camera.
  - `AcousticDemoFixtures`: Native C++ `AAcousticDemoBlock`, `AAcousticDemoButton`, `AAcousticDemoTeleporterDest`, `AAcousticDemoTeleporterSender`, and `AAcousticDemoThemeManager`.
