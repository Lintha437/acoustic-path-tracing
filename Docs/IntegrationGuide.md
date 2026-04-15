# Real-Project Integration & Developer Guide

This guide explains how to install `AcousticPathTracing` into an existing Unreal Engine 5.9+ C++ or Blueprint project, wire production audio/material/water assets, and validate behavior in standalone and multiplayer builds.

---

## 1. Installation in a Production Project

### Option A: Git Submodule (Recommended for Teams)

From the root of your Unreal Engine project repository:

```powershell
git submodule add <REPOSITORY_URL> Plugins/AcousticPathTracing
```

### Option B: Direct Copy

Copy the `Plugins/AcousticPathTracing/` directory (omitting `Binaries/` and `Intermediate/`) into `<YourProject>/Plugins/AcousticPathTracing/`.

### Enable Required Plugins

In `<YourProject>.uproject`, enable both `AcousticPathTracing` and UE5's `Water` plugin:

```json
{
  "Plugins": [
    {
      "Name": "AcousticPathTracing",
      "Enabled": true
    },
    {
      "Name": "Water",
      "Enabled": true
    }
  ]
}
```

### Add C++ Module Dependency (C++ Projects)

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

Regenerate Visual Studio / IDE project files and build your `Editor` and `Game` targets.

---

## 2. Configuration (`Config/DefaultGame.ini`)

The plugin works immediately with zero project assets because `UAcousticAudioSubsystem` creates procedural `USoundAttenuation` and `UReverbEffect` fallbacks automatically. For production mix control, configure **Project Settings -> Plugins -> Acoustic Path Tracing** or add the following section to `Config/DefaultGame.ini`:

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

> **Note on AudioMixer**: Ensure `[Audio] UseAudioMixer=True` is enabled in `Config/DefaultEngine.ini` (default in UE 5.9).

---

## 3. C++ Implementation Examples

### 3.1 Playing Spatialized 3D Sounds Without Frame-0 Pops

Unreal's standard `UGameplayStatics::SpawnSoundAtLocation` starts playback before custom LPF/submix overrides apply. Use `UAcousticAudioLibrary` so frame 0 is pre-evaluated against walls, diffraction detours, and water boundaries before `Play()` begins:

```cpp
#include "AcousticAudioLibrary.h"

void AMyWeaponActor::PlayGunshot(const FVector& MuzzleLocation)
{
    if (GunshotSound)
    {
        UAcousticAudioLibrary::PlaySpatialSoundAtLocation(
            this,
            GunshotSound,
            MuzzleLocation,
            GetActorRotation(),
            1.0f,  // VolumeMultiplier
            1.0f); // PitchMultiplier
    }
}

void AMyVehicleActor::AttachEngineLoop(USceneComponent* EngineMount, USoundBase* EngineLoop)
{
    UAcousticAudioLibrary::PlaySpatialSoundAttached(
        EngineLoop,
        EngineMount,
        TEXT("EngineAudioSocket"),
        FVector::ZeroVector,
        EAttachLocation::SnapToTarget);
}
```

### 3.2 Playing Character Footsteps & Foley

```cpp
#include "AcousticAudioLibrary.h"

void AMyCharacter::TriggerFootstep(uint8 FootIndex)
{
    // FootIndex 0 -> LeftFootSocketName ("foot_l"), 1 -> RightFootSocketName ("foot_r")
    UAcousticAudioLibrary::PlaySpatialFoleyEvent(
        this,
        FootstepSound,
        FootIndex,
        1.0f,
        1.0f,
        /*bCheckCanPlayInterface=*/ false);
}
```

If your character implements a `UFUNCTION(BlueprintCallable, BlueprintNativeEvent) bool CanPlayFoleyEvents()` method (or Blueprint function), pass `bCheckCanPlayInterface = true` to respect custom suppression states (such as ragdoll or cutscenes).

### 3.3 Querying Room Acoustics & Source Audibility in Gameplay Code

```cpp
#include "AcousticAudioSubsystem.h"
#include "AcousticAudioTypes.h"

void UMyGameplayComponent::SampleAcousticContext() const
{
    const UWorld* World = GetWorld();
    const UAcousticAudioSubsystem* Acoustics = World ? World->GetSubsystem<UAcousticAudioSubsystem>() : nullptr;
    if (!Acoustics)
    {
        return;
    }

    const FAcousticEnvironmentState Env = Acoustics->GetCurrentEnvironmentState();
    const bool bIndoors = (Env.EnclosureRatio > 0.55f && Env.CeilingEnclosureRatio > 0.35f);
    const bool bSubmerged = Env.bListenerSubmerged;

    // Evaluate path from a specific threat/sound location to the local listener head
    if (const AActor* Owner = GetOwner())
    {
        const FVector ListenerHead = UAcousticAudioSubsystem::ResolvePawnHeadLocation(*Owner);
        TArray<const AActor*> Ignored;
        Ignored.Add(Owner);

        const FAcousticSourcePathResult Path = UAcousticAudioSubsystem::EvaluateSourceAcousticPath(
            *World,
            ThreatSoundWorldLocation,
            ListenerHead,
            Env,
            Ignored,
            /*SourceBaseVolume=*/ 4.0f,
            bSubmerged);

        if (!Path.bBelowAudibleThreshold)
        {
            UE_LOG(LogTemp, Verbose, TEXT("Indoors=%d Gain=%.2f LPF=%.0fHz Detour=%.2fx"),
                bIndoors, Path.TransmissionGain, Path.LowPassCutoffHz, Path.BestAirDetourRatio);
        }
    }
}
```

### 3.4 Automatic Tracking of Existing `UAudioComponent`s

Any active 3D `UAudioComponent` in the world with `bAllowSpatialization = true` and `bIsUISound = false` (and whose sound asset path does not match `AmbientExclusionPathFragments`) is discovered automatically within `0.10 s` and managed by `UAcousticAudioSubsystem`. To exclude 2D UI sounds, background music, or wind beds, set `bIsUISound = true` or add their asset folder prefix to `AmbientExclusionPathFragments`.

---

## 4. Physical Materials, Water Volumes & Collision Setup

- **Solid Wall Mass Law & Reflections**: Assign `UPhysicalMaterial` assets to architectural meshes or floors.
  - Higher `Density` increases low-pass filtering and transmission loss across solid walls (untagged geometry defaults to `2.2 g/cm^3` masonry density).
  - Higher `Restitution` produces brighter, stronger 1-hop early reflections.
- **Line-of-Sight Obstruction Channel**: Acoustic traces query `ECC_Visibility`. Ensure walls/ceilings block `Visibility` and glass/foliage/triggers ignore `Visibility` unless meant to occlude sound.
- **Water & Liquid Media**: Place UE5 `AWaterBody` (e.g., `WaterBodyLake`, `WaterBodyOcean`, `WaterBodyRiver`) or `APhysicsVolume` with `bWaterVolume = true`. The subsystem automatically caches water boundaries via `GAcousticWaterCache` (skipping liquid ray segmentation at zero cost on dry worlds) and applies:
  - `1480 m/s` underwater speed of sound
  - `0.16` Rayleigh air-to-liquid boundary transmission loss
  - `190–320 Hz` submerged ear low-pass coupling (`GainHF = 0.08`) and `UnderwaterVolumeMultiplier` (`4.0x`).

---

## 5. Multiplayer Behavior

- `UAcousticAudioSubsystem::ShouldCreateSubsystem` returns `false` on `NM_DedicatedServer`, so dedicated servers incur zero tick or ray-trace overhead.
- On Listen Servers and Clients, each client evaluates its own local `PlayerController` pawn's head location (`ResolvePawnHeadLocation`) and configures `SetAudioListenerOverride` / `SetAudioListenerAttenuationOverride` automatically.
- `AOrbitAudioEmitter`, `AAcousticSurfaceBeacon`, and `AAcousticObstructionController` replicate their active/mode state (`DOREPLIFETIME`) for synchronized multiplayer testing.
