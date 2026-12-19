// Copyright 2022 wevet works All Rights Reserved.

#include "Look/BendsLookAtComponent.h"
#include "Look/BendsLookSubsystem.h"
#include "BendsCore.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(BendsLookAtComponent)

UBendsLookAtComponent::UBendsLookAtComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // 依頼があるときだけ回す
	// PlayerController の入力（PrePhysics）が向きを足したあとに上書きする
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBendsLookAtComponent::BeginPlay()
{
	Super::BeginPlay();
	Random.GenerateNewSeed();
}


void UBendsLookAtComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TArray<int32> Finished;

	// 頭
	FBendsLookRequest* Head = FindNewest(true);
	const int32 NewHeadHandle = Head ? Head->Handle : 0;
	if (NewHeadHandle != HeadHandle)
	{
		if (!Head)
		{
			ClearHead();
		}
		ResetHeadState();
		OnHeadRequestChanged(Head ? &Head->Preset.Head : nullptr);
		HeadHandle = NewHeadHandle;
	}
	if (Head)
	{
		FVector Point;
		if (!ResolveTargetPoint(*Head, Point))
		{
			Finished.Add(Head->Handle); // 見る先が消えた
		}
		else if (IsHeadBroken(Head->Preset.Head, DeltaTime))
		{
			UE_LOG(LogBends, Log, TEXT("[Look] #%d broken by player"), Head->Handle);
			Finished.Add(Head->Handle);
		}
		else if (ApplyHead(Point, Head->Preset.Head, DeltaTime))
		{
			Head->bAcquired = true;
		}
	}

	// 目
	FBendsLookRequest* Gaze = FindNewest(false);
	const int32 NewGazeHandle = Gaze ? Gaze->Handle : 0;
	if (NewGazeHandle != GazeHandle)
	{
		GazeHandle = NewGazeHandle;
		FixationTimer = 0.f; // すぐに次の場所へ
	}
	UpdateGaze(Gaze, DeltaTime, Finished);

	// 時間（頭を使う依頼は、向いてから数える）
	for (FBendsLookRequest& Request : Requests)
	{
		if (Request.Duration <= 0.f || Finished.Contains(Request.Handle))
		{
			continue;
		}
		if (Request.bAcquired || !Request.Preset.bUseHead)
		{
			Request.HeldTime += DeltaTime;
			if (Request.HeldTime >= Request.Duration)
			{
				Finished.Add(Request.Handle);
			}
		}
	}

	for (const int32 Handle : Finished)
	{
		RemoveRequest(Handle);
	}

	// 何もなく、目も戻りきったら止める
	if (Requests.IsEmpty() && HeadHandle == 0 && GazeAlpha <= KINDA_SMALL_NUMBER)
	{
		GazeAlpha = 0.f;
		SetComponentTickEnabled(false);
	}
}


void UBendsLookAtComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveAll();
	if (HeadHandle != 0)
	{
		ClearHead();
		OnHeadRequestChanged(nullptr);
		HeadHandle = 0;
	}
	Super::EndPlay(EndPlayReason);
}

void UBendsLookAtComponent::AddRequest(int32 Handle, FName PresetName, const FBendsLookPreset& Preset, AActor* Target, float Duration, FName Source)
{
	FBendsLookRequest& Request = Requests.AddDefaulted_GetRef();
	Request.Handle = Handle;
	Request.PresetName = PresetName;
	Request.Preset = Preset;
	Request.Target = Target;
	Request.Duration = Duration;
	Request.Source = Source;

	SetComponentTickEnabled(true);
}

bool UBendsLookAtComponent::RemoveRequest(int32 Handle)
{
	const int32 Removed = Requests.RemoveAll([Handle](const FBendsLookRequest& Request) { return Request.Handle == Handle; });
	if (Removed > 0)
	{
		if (UBendsLookSubsystem* Subsystem = UBendsLookSubsystem::Get(this))
		{
			Subsystem->ForgetHandle(Handle);
		}
	}
	return Removed > 0;
}

void UBendsLookAtComponent::RemoveBySource(FName Source)
{
	TArray<int32> Handles;
	for (const FBendsLookRequest& Request : Requests)
	{
		if (Request.Source == Source)
		{
			Handles.Add(Request.Handle);
		}
	}
	for (const int32 Handle : Handles)
	{
		RemoveRequest(Handle);
	}
}

void UBendsLookAtComponent::RemoveAll()
{
	TArray<int32> Handles;
	for (const FBendsLookRequest& Request : Requests)
	{
		Handles.Add(Request.Handle);
	}
	for (const int32 Handle : Handles)
	{
		RemoveRequest(Handle);
	}
}

FBendsLookRequest* UBendsLookAtComponent::FindNewest(bool bHead)
{
	for (int32 Index = Requests.Num() - 1; Index >= 0; --Index)
	{
		FBendsLookRequest& Request = Requests[Index];
		if (bHead ? Request.Preset.bUseHead : Request.Preset.bUseGaze)
		{
			return &Request;
		}
	}
	return nullptr;
}

bool UBendsLookAtComponent::ResolveTargetPoint(const FBendsLookRequest& Request, FVector& OutPoint) const
{
	AActor* Target = Request.Target.Get();
	return Target && UBendsLookSubsystem::ResolveLookAtPoint(Target, OutPoint);
}

void UBendsLookAtComponent::UpdateGaze(FBendsLookRequest* Request, float DeltaTime, TArray<int32>& OutFinished)
{
	float TargetAlpha = 0.f;

	if (Request && Request->Preset.Gaze.Mode != EBendsGazeMode::Free)
	{
		const FBendsLookGazeSettings& Settings = Request->Preset.Gaze;
		CurrentBlendSpeed = Settings.BlendSpeed;

		FVector2D TargetAngles = FVector2D::ZeroVector;
		if (Settings.Mode == EBendsGazeMode::Target || Settings.Mode == EBendsGazeMode::Avert)
		{
			FVector Point;
			if (!ResolveTargetPoint(*Request, Point))
			{
				OutFinished.Add(Request->Handle);
				return;
			}
			TargetAngles = ToHeadAngles(Point);
		}

		FVector2D Center = FVector2D::ZeroVector;
		switch (Settings.Mode)
		{
		case EBendsGazeMode::Target: Center = TargetAngles; break;
		case EBendsGazeMode::Avert:  Center = MakeAvertCenter(Settings, TargetAngles); break;
		default: break;
		}

		// 泳がせる：止まる時間が過ぎたら、範囲の中の次の場所へ
		if (Settings.Mode == EBendsGazeMode::Wander || Settings.Mode == EBendsGazeMode::Avert)
		{
			FixationTimer -= DeltaTime;
			if (FixationTimer <= 0.f)
			{
				SaccadeOffset.X = Random.FRandRange(-Settings.WanderRange.X, Settings.WanderRange.X);
				SaccadeOffset.Y = Random.FRandRange(-Settings.WanderRange.Y, Settings.WanderRange.Y);
				FixationTimer = Random.FRandRange(Settings.FixationTime.Min, Settings.FixationTime.Max);
			}
		}
		else
		{
			SaccadeOffset = FVector2D::ZeroVector;
		}

		// 小さな揺れ
		JitterTimer -= DeltaTime;
		if (JitterTimer <= 0.f)
		{
			JitterOffset.X = Random.FRandRange(-Settings.Jitter, Settings.Jitter);
			JitterOffset.Y = Random.FRandRange(-Settings.Jitter, Settings.Jitter);
			JitterTimer = 0.1f;
		}

		FVector2D Desired = Center + SaccadeOffset + JitterOffset;
		Desired.X = FMath::Clamp(Desired.X, -Settings.Limit.X, Settings.Limit.X);
		Desired.Y = FMath::Clamp(Desired.Y, -Settings.Limit.Y, Settings.Limit.Y);

		// 目は一定の速さで飛ぶ（サッカード）
		GazeCurrent = FMath::Vector2DInterpConstantTo(GazeCurrent, Desired, DeltaTime, Settings.SaccadeSpeed);
		TargetAlpha = 1.f;
	}

	GazeAlpha = FMath::FInterpTo(GazeAlpha, TargetAlpha, DeltaTime, CurrentBlendSpeed);
	GazeYaw = GazeCurrent.X;
	GazePitch = GazeCurrent.Y;
}

FVector2D UBendsLookAtComponent::ToHeadAngles(const FVector& Point) const
{
	const FVector Local = GetHeadRotation().UnrotateVector(Point - GetEyeLocation());
	const FRotator Rotation = Local.Rotation();
	return FVector2D(FRotator::NormalizeAxis(Rotation.Yaw), FRotator::NormalizeAxis(Rotation.Pitch));
}

FVector2D UBendsLookAtComponent::MakeAvertCenter(const FBendsLookGazeSettings& Settings, const FVector2D& TargetAngles) const
{
	// 見る先と反対の横
	const float SideSign = TargetAngles.X >= 0.f ? -1.f : 1.f;
	switch (Settings.AvertDirection)
	{
	case EBendsGazeAvertDirection::Down:
		return FVector2D(0.f, -Settings.AvertAngle);
	case EBendsGazeAvertDirection::Side:
		return FVector2D(TargetAngles.X + SideSign * Settings.AvertAngle, TargetAngles.Y);
	case EBendsGazeAvertDirection::Away:
	default:
		return FVector2D(TargetAngles.X + SideSign * Settings.AvertAngle * 0.7f, TargetAngles.Y - Settings.AvertAngle * 0.7f);
	}
}

FVector UBendsLookAtComponent::GetEyeLocation() const
{
	if (const APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		return Pawn->GetPawnViewLocation();
	}
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

FRotator UBendsLookAtComponent::GetHeadRotation() const
{
	if (const APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		return Pawn->GetViewRotation();
	}
	return GetOwner() ? GetOwner()->GetActorRotation() : FRotator::ZeroRotator;
}

APlayerController* UBendsLookAtComponent::GetLocalPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	return (PC && PC->IsLocalController()) ? PC : nullptr;
}

float UBendsLookAtComponent::AngleBetween(const FRotator& A, const FRotator& B)
{
	const float Dot = FVector::DotProduct(A.Vector(), B.Vector());
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)));
}

bool UBendsLookAtComponent::ApplyHead(const FVector& TargetPoint, const FBendsLookHeadSettings& Settings, float DeltaTime)
{
	APlayerController* PC = GetLocalPlayerController();
	if (!PC)
	{
		return true; // 頭を向ける手段がない（NPC は派生クラスで当てる）
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FRotator Current = PC->GetControlRotation();
	FRotator Desired = (TargetPoint - ViewLocation).Rotation();
	Desired.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Desired.Pitch), PlayerPitchRange.Min, PlayerPitchRange.Max);
	Desired.Roll = Current.Roll;

	const FRotator NewRotation = FMath::RInterpTo(Current, Desired, DeltaTime, Settings.InterpSpeed);
	PC->SetControlRotation(NewRotation);
	LastApplied = NewRotation;
	bHasLastApplied = true;

	return AngleBetween(NewRotation, Desired) <= Settings.AcquireAngle;
}

void UBendsLookAtComponent::OnHeadRequestChanged(const FBendsLookHeadSettings* NewSettings)
{
	// SetIgnoreLookInput は回数で管理されるので、掛けた分だけ戻す
	if (bLookBlocked)
	{
		if (APlayerController* PC = BlockedController.Get())
		{
			PC->SetIgnoreLookInput(false);
		}
		bLookBlocked = false;
		BlockedController.Reset();
	}

	if (NewSettings && NewSettings->bBlockPlayerLook)
	{
		if (APlayerController* PC = GetLocalPlayerController())
		{
			PC->SetIgnoreLookInput(true);
			BlockedController = PC;
			bLookBlocked = true;
		}
	}
}

bool UBendsLookAtComponent::IsHeadBroken(const FBendsLookHeadSettings& Settings, float DeltaTime)
{
	if (Settings.BreakAngle <= 0.f || !bHasLastApplied)
	{
		return false;
	}

	const APlayerController* PC = GetLocalPlayerController();
	if (!PC)
	{
		return false;
	}

	// 前のフレームに置いた向きから、プレイヤーがどれだけ動かしたか
	const FRotator Delta = (PC->GetControlRotation() - LastApplied).GetNormalized();
	BreakAccum = FMath::Max(0.f, BreakAccum - Settings.BreakAngle * DeltaTime) + FMath::Abs(Delta.Yaw) + FMath::Abs(Delta.Pitch);
	return BreakAccum >= Settings.BreakAngle;
}

void UBendsLookAtComponent::ResetHeadState()
{
	bHasLastApplied = false;
	BreakAccum = 0.f;
}

