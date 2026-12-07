// Copyright 2022 wevet works All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/VFirstPersonVisual.h"
#include "VMetaHumanVisualActor.generated.h"

class USkeletalMeshComponent;
class UPrimitiveComponent;

/**
* The base class for child actors that define the appearance of a MetaHuman. Set this as the parent class for MetaHuman Blueprints (e.g., BP_Kellan).
* In first-person view, hide the head (Face) and its child components (hair, eyebrows, eyelashes, beard) from the first-person perspective,
* but keep them visible in shadows and reflections (FirstPersonPrimitiveType = WorldSpaceRepresentation).
* Attach the camera to a socket created on the body’s (Body) skeleton.
* Parts are searched for by name during BeginPlay. The names default to MetaHuman’s standard names (Body, Face).
*/
UCLASS()
class VELOURS_API AVMetaHumanVisualActor : public AActor, public IVFirstPersonVisual
{
	GENERATED_BODY()

public:
	AVMetaHumanVisualActor();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// IVFirstPersonVisual
	virtual void SetFirstPersonView(bool bIsFirstPerson) override;
	virtual bool GetFirstPersonCameraAttachment(USceneComponent*& OutParent, FName& OutSocket) const override;

	bool IsFirstPersonView() const { return bFirstPersonView; }

	UFUNCTION(BlueprintCallable)
	USkeletalMeshComponent* GetMainMesh() const { return BodyMesh; }

	UFUNCTION(BlueprintCallable)
	bool IsHeadHidden() const;

	void SetRagdollTick(const bool bEnable);

protected:
	virtual void BeginPlay() override;

	// 部位のコンポーネントの名前
	UPROPERTY(EditDefaultsOnly, Category = "FirstPerson")
	FName BodyComponentName = TEXT("Body");

	UPROPERTY(EditDefaultsOnly, Category = "FirstPerson")
	FName HeadComponentName = TEXT("Face");

	// 体の骨格に作るカメラのソケット（headの子、目より少し前）
	UPROPERTY(EditDefaultsOnly, Category = "FirstPerson")
	FName CameraSocketName = TEXT("FPCamera");

	// 頭と一緒に消したいもの（帽子など）に付けるタグ。頭の子でなくても消える
	UPROPERTY(EditDefaultsOnly, Category = "FirstPerson")
	FName ExtraHiddenTag = TEXT("FPHidden");

	UPROPERTY(EditDefaultsOnly, Category = "FirstPerson")
	bool bIsHeadHidden{false};


private:
	void CacheComponents();
	void ApplyHeadVisibility();

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	UPROPERTY()
	TArray<TObjectPtr<UPrimitiveComponent>> HeadPrimitives;

	bool bFirstPersonView = false;

	UPROPERTY()
	TArray<USkeletalMeshComponent*> VisualMeshes;
};

