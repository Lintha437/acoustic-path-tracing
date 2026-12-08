#include "AcousticDemoHUD.h"

#include "AcousticAudioSubsystem.h"
#include "AcousticAudioTypes.h"
#include "AcousticDemoPlayerController.h"
#include "AcousticObstructionController.h"
#include "AcousticSurfaceBeacon.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void AAcousticDemoHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!bShowTelemetryOverlay || !Canvas)
    {
        return;
    }

    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const UAcousticAudioSubsystem* Acoustics = World->GetSubsystem<UAcousticAudioSubsystem>();
    const FAcousticEnvironmentState Env = Acoustics ? Acoustics->GetCurrentEnvironmentState() : FAcousticEnvironmentState();

    const float X = 20.0f;
    const float Y = 20.0f;
    const float W = 490.0f;
    const float H = 248.0f;
    DrawRect(FLinearColor(0.03f, 0.05f, 0.08f, 0.72f), X, Y, W, H);

    UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
    const FLinearColor TitleColor(0.45f, 0.88f, 1.0f, 1.0f);
    const FLinearColor TextColor(0.92f, 0.95f, 0.98f, 1.0f);
    const FLinearColor AccentColor(0.55f, 0.96f, 0.72f, 1.0f);

    float LineY = Y + 12.0f;
    const float LineStep = 20.0f;

    DrawText(TEXT("ACOUSTIC PATH TRACING - LIVE TELEMETRY"), TitleColor, X + 14.0f, LineY, Font, 1.05f);
    LineY += LineStep + 2.0f;

    const AAcousticDemoPlayerController* DemoPC = Cast<AAcousticDemoPlayerController>(GetOwningPlayerController());
    const bool bFirstPerson = DemoPC ? DemoPC->IsFirstPersonMode() : true;
    DrawText(
        bFirstPerson
            ? TEXT("Perspective: First Person (Default)  |  Press V to switch")
            : TEXT("Perspective: Third Person  |  Press V to switch"),
        AccentColor, X + 14.0f, LineY, Font);
    LineY += LineStep + 2.0f;

    DrawText(
        FString::Printf(
            TEXT("Enclosure: %.2f  |  Ceiling: %.2f  |  MeanFreePath: %.0f cm"),
            Env.EnclosureRatio, Env.CeilingEnclosureRatio, Env.MeanFreePathCm),
        TextColor, X + 14.0f, LineY, Font);
    LineY += LineStep;

    DrawText(
        FString::Printf(
            TEXT("Decay: %.2f s  |  Wet: %.2f  |  GainHF: %.2f  |  Submerged: %s"),
            Env.DecayTimeSeconds, Env.WetLevel, Env.GainHF, Env.bListenerSubmerged ? TEXT("YES") : TEXT("NO")),
        Env.bListenerSubmerged ? TitleColor : TextColor, X + 14.0f, LineY, Font);
    LineY += LineStep;

    DrawText(
        FString::Printf(
            TEXT("ReflGain: %.2f (%.0f ms)  |  LateGain: %.2f (%.0f ms)"),
            Env.ReflectionsGain, Env.ReflectionsDelay * 1000.0f, Env.LateGain, Env.LateDelay * 1000.0f),
        TextColor, X + 14.0f, LineY, Font);
    LineY += LineStep + 4.0f;

    const APlayerController* PC = GetOwningPlayerController();
    const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    if (Pawn)
    {
        const FVector ListenerLoc = UAcousticAudioSubsystem::ResolvePawnHeadLocation(*Pawn);
        const AAcousticSurfaceBeacon* NearestBeacon = nullptr;
        float BestDistSq = TNumericLimits<float>::Max();
        for (TActorIterator<AAcousticSurfaceBeacon> It(World); It; ++It)
        {
            const AAcousticSurfaceBeacon* Beacon = *It;
            if (!IsValid(Beacon))
            {
                continue;
            }
            const float DistSq = FVector::DistSquared(ListenerLoc, Beacon->GetActorLocation());
            if (DistSq < BestDistSq)
            {
                BestDistSq = DistSq;
                NearestBeacon = Beacon;
            }
        }

        if (NearestBeacon)
        {
            TArray<const AActor*> Ignored;
            Ignored.Add(Pawn);
            Ignored.Add(NearestBeacon);
            const FAcousticSourcePathResult PathResult = UAcousticAudioSubsystem::EvaluateSourceAcousticPath(
                *World,
                NearestBeacon->GetActorLocation() + FVector(0.0, 0.0, 120.0),
                ListenerLoc,
                Env,
                Ignored,
                NearestBeacon->SourceVolumeMultiplier,
                Env.bListenerSubmerged);

            DrawText(
                FString::Printf(
                    TEXT("Nearest Beacon (%s): Dist %.0f cm | Gain %.2f | LPF %.0f Hz"),
                    *NearestBeacon->GetName(), PathResult.DistanceCm, PathResult.TransmissionGain, PathResult.LowPassCutoffHz),
                AccentColor, X + 14.0f, LineY, Font);
            LineY += LineStep;
            DrawText(
                FString::Printf(
                    TEXT("OpenAir: %s (Detour %.2fx) | LiquidPath: %.0f cm | UnderwaterScale: %.1fx"),
                    PathResult.bHasOpenAirPath ? TEXT("Yes") : TEXT("No"),
                    PathResult.BestAirDetourRatio,
                    PathResult.LiquidPathCm,
                    PathResult.UnderwaterGainMultiplier),
                TextColor, X + 14.0f, LineY, Font);
            LineY += LineStep + 4.0f;
        }
    }

    DrawText(TEXT("Controls: WASD Move | Mouse Look | Shift Sprint | Space Jump/SwimUp | C/Ctrl Dive"), TitleColor, X + 14.0f, LineY, Font);
    LineY += LineStep;
    DrawText(TEXT("          E Interact/Cycle Obstruction | V Toggle 1P/3P | H Toggle HUD"), TitleColor, X + 14.0f, LineY, Font);
}
