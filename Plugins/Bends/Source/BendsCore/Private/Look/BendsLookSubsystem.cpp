// Copyright 2022 wevet works All Rights Reserved.

#include "Look/BendsLookSubsystem.h"
#include "Look/BendsLookAtComponent.h"
#include "Look/BendsLookAtPointComponent.h"
#include "Look/BendsLookAtTarget.h"
#include "Look/BendsLookPresetLibrary.h"
#include "BendsCore.h"
#include "BendsCoreSettings.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLookSubsystem)

namespace BendsLookPrivate
{
	// 最初から入っているプリセット。ライブラリに同じ名前を入れると上書きできる
	void AddBuiltInPresets(TMap<FName, FBendsLookPreset>& Out)
	{
		{
			FBendsLookPreset Hard;
			Hard.Head.InterpSpeed = 6.f;
			Hard.Head.bBlockPlayerLook = true;
			Hard.Gaze.Mode = EBendsGazeMode::Target;
			Out.Add(TEXT("Hard"), Hard);
		}
		{
			FBendsLookPreset Soft;
			Soft.Head.InterpSpeed = 2.5f;
			Soft.Head.BreakAngle = 15.f;
			Soft.Gaze.Mode = EBendsGazeMode::Target;
			Out.Add(TEXT("Soft"), Soft);
		}
		{
			FBendsLookPreset Wander;
			Wander.bUseHead = false;
			Wander.Gaze.Mode = EBendsGazeMode::Wander;
			Out.Add(TEXT("Wander"), Wander);
		}
		{
			FBendsLookPreset Avert;
			Avert.bUseHead = false;
			Avert.Gaze.Mode = EBendsGazeMode::Avert;
			Out.Add(TEXT("Avert"), Avert);
		}
	}
}

UBendsLookSubsystem* UBendsLookSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBendsLookSubsystem>() : nullptr;
}

void UBendsLookSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadPresets();
}

void UBendsLookSubsystem::Deinitialize()
{
	Presets.Reset();
	Handles.Reset();
	Points.Reset();
	Super::Deinitialize();
}

void UBendsLookSubsystem::LoadPresets()
{
	Presets.Reset();
	BendsLookPrivate::AddBuiltInPresets(Presets);

	for (const TSoftObjectPtr<UBendsLookPresetLibrary>& Soft : GetDefault<UBendsCoreSettings>()->LookPresetLibraries)
	{
		if (const UBendsLookPresetLibrary* Library = Soft.LoadSynchronous())
		{
			for (const TPair<FName, FBendsLookPreset>& Pair : Library->GetPresets())
			{
				Presets.Add(Pair.Key, Pair.Value);
			}
		}
	}
}

int32 UBendsLookSubsystem::Look(AActor* Looker, FName PresetName, AActor* Target, float Duration, FName Source)
{
	UBendsLookAtComponent* Component = FindLookComponent(Looker);
	if (!Component)
	{
		UE_LOG(LogBends, Warning, TEXT("[Look] %s has no UBendsLookAtComponent"), *GetNameSafe(Looker));
		return 0;
	}

	const FBendsLookPreset* Preset = FindPreset(PresetName);
	if (!Preset)
	{
		UE_LOG(LogBends, Warning, TEXT("[Look] Preset %s not found"), *PresetName.ToString());
		return 0;
	}

	if (Preset->NeedsTarget() && !IsValid(Target))
	{
		UE_LOG(LogBends, Warning, TEXT("[Look] Preset %s needs a target (%s)"), *PresetName.ToString(), *GetNameSafe(Looker));
		return 0;
	}

	const float ResolvedDuration = Duration < 0.f ? Preset->DefaultDuration : Duration;
	const int32 Handle = NextHandle++;
	Component->AddRequest(Handle, PresetName, *Preset, Target, ResolvedDuration, Source);
	Handles.Add(Handle, Component);

	UE_LOG(LogBends, Log, TEXT("[Look] #%d %s: %s -> %s (Duration %.2f)"), 
		Handle, 
		*PresetName.ToString(),
		*GetNameSafe(Looker),
		*GetNameSafe(Target), 
		ResolvedDuration);
	return Handle;
}

void UBendsLookSubsystem::Release(int32 Handle)
{
	if (UBendsLookAtComponent* Component = Handles.FindRef(Handle).Get())
	{
		Component->RemoveRequest(Handle);
	}
	Handles.Remove(Handle);
}

void UBendsLookSubsystem::ReleaseLooker(AActor* Looker)
{
	if (UBendsLookAtComponent* Component = FindLookComponent(Looker))
	{
		Component->RemoveAll();
	}
}

void UBendsLookSubsystem::ReleaseSource(AActor* Looker, FName Source)
{
	if (UBendsLookAtComponent* Component = FindLookComponent(Looker))
	{
		Component->RemoveBySource(Source);
	}
}

bool UBendsLookSubsystem::ResolveLookAtPoint(AActor* Target, FVector& OutPoint)
{
	if (!IsValid(Target))
	{
		return false;
	}
	if (const IBendsLookAtTarget* Provider = Cast<IBendsLookAtTarget>(Target))
	{
		if (Provider->GetLookAtPoint(OutPoint))
		{
			return true;
		}
	}
	if (const UBendsLookAtPointComponent* Point = Target->FindComponentByClass<UBendsLookAtPointComponent>())
	{
		OutPoint = Point->GetComponentLocation();
		return true;
	}
	if (const APawn* Pawn = Cast<APawn>(Target))
	{
		OutPoint = Pawn->GetPawnViewLocation();
		return true;
	}
	OutPoint = Target->GetActorLocation();
	return true;
}

UBendsLookAtComponent* UBendsLookSubsystem::FindLookComponent(AActor* Looker)
{
	if (!IsValid(Looker))
	{
		return nullptr;
	}
	if (UBendsLookAtComponent* Component = Looker->FindComponentByClass<UBendsLookAtComponent>())
	{
		return Component;
	}
	// コントローラーを渡されたら、操作しているポーン
	if (const AController* Controller = Cast<AController>(Looker))
	{
		if (APawn* Pawn = Controller->GetPawn())
		{
			return Pawn->FindComponentByClass<UBendsLookAtComponent>();
		}
	}
	return nullptr;
}

void UBendsLookSubsystem::RegisterPoint(UBendsLookAtPointComponent* Point)
{
	if (!Point || Point->GetPointName().IsNone())
	{
		return;
	}
	const UBendsLookAtPointComponent* Existing = Points.FindRef(Point->GetPointName()).Get();
	if (Existing && Existing != Point)
	{
		UE_LOG(LogBends, Warning, TEXT("[Look] Point name %s is used by %s and %s. The newer one wins"),
			*Point->GetPointName().ToString(), *GetNameSafe(Existing->GetOwner()), *GetNameSafe(Point->GetOwner()));
	}
	Points.Add(Point->GetPointName(), Point);
}

void UBendsLookSubsystem::UnregisterPoint(UBendsLookAtPointComponent* Point)
{
	if (Point && Points.FindRef(Point->GetPointName()).Get() == Point)
	{
		Points.Remove(Point->GetPointName());
	}
}

AActor* UBendsLookSubsystem::FindPointActor(FName PointName) const
{
	const UBendsLookAtPointComponent* Point = Points.FindRef(PointName).Get();
	return Point ? Point->GetOwner() : nullptr;
}

int32 UBendsLookSubsystem::K2_Look(AActor* Looker, FName PresetName, AActor* Target, float Duration)
{
	return Look(Looker, PresetName, Target, Duration);
}

void UBendsLookSubsystem::K2_Release(int32 Handle)
{
	Release(Handle);
}

void UBendsLookSubsystem::K2_ReleaseLooker(AActor* Looker)
{
	ReleaseLooker(Looker);
}

