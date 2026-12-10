// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Episode/BendsSectionId.h"
#include "BendsPhaseDriver.generated.h"

class UBendsEpisodeRule;

/**
 * 1 つのセクションの「終わり方」を決める部品の基底。
 *
 * ルール（UBendsEpisodeRule）は、セクションの並びとチェックポイントだけを持ち、
 * 「何が起きたらそのセクションが終わるか」はドライバーに任せる。
 *
 * ライフサイクル:
 *   セクションに入る → Begin → OnBegin
 *   毎フレーム       → Tick  → OnTick（bTickEnabled のときだけ）
 *   セクションを出る → End   → OnEnd
 *
 * 結果の伝え方:
 *   Finish() … 完了。次のセクションへ（NextSection を指定すると、そのセクションへ飛ぶ）
 *   Fail()   … 失敗。ルールの OnSectionFailed へ（既定はチェックポイントからやり直し）
 *   結果は 1 回の Begin につき 1 回だけ受け付ける。
 *
 * 生成はルールの BuildSections で AddSection<T> を使う。Outer はルールになる。
 *   AddSection<UBendsPhaseDriver>(FBendsSectionId::MakeStart());
 */
UCLASS()
class BENDSCORE_API UBendsPhaseDriver : public UObject
{
	GENERATED_BODY()

public:
	// ルールから呼ぶ
	void Begin();
	void End();
	void Tick(float DeltaTime);

	// 完了。NextSection を指定すると飛ぶ。無効なら並び順の次へ（最後ならエピソードの完了）
	void Finish(const FBendsSectionId& NextSection = FBendsSectionId());

	// 失敗。ルールのOnSectionFailedに渡る
	void Fail();

	bool IsActive() const { return bActive; }
	bool WantsTick() const { return bActive && bTickEnabled && !bPaused; }

	virtual UWorld* GetWorld() const override;

	// ルールが止まったとき（サブが始まったとき）と、戻ったとき
	void Pause();
	void Resume();
	bool IsPaused() const { return bPaused; }

	// 今実行している行（進行の表のドライバーだけが返す）。本筋を止めるときのチェックポイントに使う
	virtual FName GetCurrentBeat() const { return NAME_None; }

protected:
	// 派生クラスで上書きする
	virtual void OnBegin() {}
	virtual void OnEnd() {}
	virtual void OnTick(float DeltaTime) {}

	// 止まったとき（台詞を止めるなど）と、戻ったとき（演出をかけ直すなど）
	virtual void OnPause() {}
	virtual void OnResume() {}

	UBendsEpisodeRule* GetRule() const;

	// OnTickを呼ぶか。派生クラスのコンストラクタで設定する
	bool bTickEnabled = false;

private:
	bool bActive = false;
	bool bResultSent = false;
	bool bPaused = false;
};
