# Changelog

All notable changes to **AcousticPathTracing** are documented in this file.

## [1.1.0] - 2026-12-09

### Added
- **UE 5.9 First-Person & Third-Person Template Integration (`AcousticPathTracingDemo`)**:
  - Defaults the standalone test level to Unreal Engine 5.9's First Person character (`BP_FirstPersonCharacter`) with seamless runtime switching (`V`) to Third Person (`BP_ThirdPersonCharacter`) while preserving world transform, look rotation, and swimming state.
  - Added `AAcousticDemoPlayerCameraManager` (perspective-adaptive pitch bounds) and `UAcousticDemoCharacterAudioBridgeComponent` (dynamic bridge for template pawns with native swimming controls and cadence spatial footsteps).
  - Added realistic concrete sneaker walk (`30` waves) and run (`29` waves) footstep `USoundCue` assets (`SC_GaspFootstep_Walk`, `SC_GaspFootstep_Run`).
- **World-Space Floating Text Billboarding & Outlined SDF Material**:
  - Added `UAcousticDemoFloatingTextSubsystem` (`UTickableWorldSubsystem`) to orient all floating `UTextRenderComponent` signs and fixture labels toward the active camera along both horizontal (yaw) and vertical (pitch) axes with zero roll.
  - Added `/Game/Materials/M_FloatingText_Outlined` (unlit translucent anti-aliased SDF outer black outline with manually tunable `TextBrightness`) and runtime 1:1 padded `UFont` glyph quads with compensated kerning (`GetOrCreatePaddedFont`) to prevent outline clipping without UV stretching.

### Changed & Optimized
- **Physical Early-Reflection Solver (`UAcousticAudioSubsystem`)**:
  - Replaced strict-cone 20-ray reflection probes with a **12-ray Next-Event-Estimation (NEE)** reflection pass that connects surface hit points directly to the listener head and weights reflection strength smoothly by the normalized incidence-vs-reflection angle ratio (`EvaluateReflectionAngularAttenuation`, peaking at `1.0` when `theta_i == theta_r`).
  - Restricted discrete early-reflection taps (`ShouldSpawnEarlyReflectionTaps`) to onset-only dispatch (`bForceImmediate`) for brief non-looping impulses (`<= 0.65 s`) inside enclosed (`EnclosureRatio >= 0.45`) or submerged spaces within the Haas fusion window (`10..45 ms`) at true image-source path distances, eliminating staggered ghost echoes on orbiting emitters, looping clocks, and sustained sounds.
- **Demo Level & Theme Defaults**:
  - Defaulted `AAcousticDemoThemeManager` to the Light (white) theme (`StyleIndex = 1`) and removed the Station 2 room exposure volume from `/Game/Levels/AcousticLevel` for uniform exposure across all stations.
  - Updated control documentation and bindings (`V` perspective toggle, `C`/`Left Ctrl` dive, `Space` jump/swim upward, `E` interact, `H` telemetry HUD).

### Fixed
- **Enclosed-Hall & Near-Field Reverb Routing**: Routed per-source `ReverbSendLevel` (including room diffuse-field excitation) directly into UE5 Master Reverb via `SetOverrideAttenuation(true)` + `EReverbSendMethod::Manual` when no custom `ReverbSubmixAsset` is configured, fixing dry footsteps and muted reverb in wide enclosed rooms.
- **Native UE5 Water Physics & Idle Sinking**: Paired `AWaterBody` basins at runtime with matching native `APhysicsVolume` (`bWaterVolume = true`, `FluidFriction = 0.85`) and configured `UCharacterMovementComponent::PhysSwimming` (`Buoyancy = 0.95`, `BrakingDecelerationSwimming = 0.0`) so players smoothly swim upward, transition back to walking on land, and gently sink when idle near the waterline without zero-G suspension.
- **Theme Pressure Plates**: Fixed `AAcousticDemoBlock::ApplyThemeColor` so themed blocks with `OverrideMaterial = M_AcousticGrid` create a `UMaterialInstanceDynamic` and update `BaseColor` when stepping on `Theme: Dark`, `Theme: Light`, or `Theme: Colorful` pressure plates.

## [1.0.0] - 2026-04-17

### Added
- **Standalone `AcousticPathTracing` Plugin (`Plugins/AcousticPathTracing/`)**:
  - Client-side `UAcousticAudioSubsystem` with Fibonacci-sphere environment probing (`26` directions amortized at `9` rays/tick), pawn-head listener tracking (`ResolvePawnHeadLocation`), and dynamic procedural/submix reverb synthesis.
  - Mass Law wall-thickness attenuation, Maekawa Fresnel diffraction for open-air detours, ISO 9613-1 air absorption, 1-hop speed-of-sound early reflections, and stratified mixed water-air ray segmentation (`GAcousticWaterCache`, `4.0x` underwater scaling).
  - `UAcousticAudioLibrary` frame-zero pre-configured playback helpers and `UAcousticAudioSettings` (`Project Settings -> Plugins -> Acoustic Path Tracing`).
  - Replicated test actors: `AOrbitAudioEmitter`, `AAcousticSurfaceBeacon`, and `AAcousticObstructionController`.
- **Standalone GASP-Free Demo Project (`AcousticPathTracing.uproject` / `AcousticPathTracingDemo`)**:
  - Native C++ `AAcousticDemoGameMode`, `AAcousticDemoCharacter` (Enhanced Input, UE5 `WaterBody` swimming/diving, cadence spatial footsteps), `AAcousticDemoPlayerController`, `AAcousticDemoHUD`, and native level fixtures (`AAcousticDemoBlock`, `AAcousticDemoButton`, `AAcousticDemoTeleporterDest`, `AAcousticDemoTeleporterSender`, `AAcousticDemoThemeManager`).
  - Self-contained `/Game/Levels/AcousticLevel` with four isolated test stations, synthesized clock/footstep audio, Enhanced Input assets, and basic procedural materials.
- **Tooling, Tests & Documentation**:
  - Unreal Automation suites (`AcousticPathTracing.Audio.AcousticPathTracing` and `AcousticPathTracingDemo.Level.StandaloneParity`).
  - `Scripts/GenerateVisualStudioProjects.ps1`, `Scripts/validate_repository.py`, GitHub Actions workflow, Doxygen (`Doxyfile`), MIT `LICENSE`, `README.md`, and `Docs/` integration/architecture/verification guides.
