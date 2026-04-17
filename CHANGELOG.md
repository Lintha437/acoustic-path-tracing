# Changelog

All notable changes to **AcousticPathTracing** are documented in this file.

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
