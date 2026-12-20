// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "World/BendsEnvironmentTypes.h"
#include "BendsEnvironmentSubsystem.generated.h"

class UBendsEpisodeDefinition;
class UBendsEpisodeRule;

DECLARE_MULTICAST_DELEGATE_TwoParams(FBendsEnvironmentChanged, const FBendsEnvironmentState& /*State*/, float /*TransitionTime*/);

/**
 * 今の環境（天気と、環境の表の値）。空は OnEnvironmentChanged を受けて合わせる（Velours の ASkyActor）。
 * - 進行の表の行に入ったら、環境の表のその行を重ねる（ドライバーが ApplyBeat を呼ぶ）
 * - エピソードが始まったら、進行（保存）の環境に合わせる（死んでやり直したとき・続きから始めたときに戻すため）
 * - 終わっても戻さない
 */
UCLASS()
class BENDSCORE_API UBendsEnvironmentSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBendsEnvironmentSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FBendsEnvironmentState& GetState() const { return State; }

	// 進行の表の行に入った。環境の表にその行があれば重ねる
	void ApplyBeat(const UBendsEpisodeDefinition* Definition, FName Beat);

	// 状態をまるごと当てる。同じなら何もしない
	void SetState(const FBendsEnvironmentState& NewState, float TransitionTime);

	FBendsEnvironmentChanged& OnEnvironmentChanged() { return EnvironmentChanged; }

private:
	void HandleEpisodeStarted(UBendsEpisodeRule* Rule);
	void Commit(float TransitionTime);

	FBendsEnvironmentState State;
	FBendsEnvironmentChanged EnvironmentChanged;
	FDelegateHandle StartedHandle;
};

