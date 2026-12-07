// Copyright 2022 wevet works All Rights Reserved.


#include "WvEditorBlueprintFunctionLibrary.h"
#include "EditorReimportHandler.h"
#include "LevelEditorViewport.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetRegistryHelpers.h"

#include "Animation/Skeleton.h"
#include "Animation/BlendProfile.h"
#include "Engine/SkeletalMeshSocket.h"
#include "AnimationBlueprintLibrary.h"
#include "Animation/SmartName.h"
#include "Containers/Array.h"
#include "Misc/PackageName.h"
#include "Animation/AnimTypes.h"
#include "Animation/AnimSequence.h"
#include "EditorFramework/AssetImportData.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "Animation/Skeleton.h"

#include "SkeletonModifier.h"
#include "Engine/SkeletalMesh.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WvEditorBlueprintFunctionLibrary)

namespace WvEditorHelper
{
	// Export されていない UFUNCTION を名前で呼ぶ（引数は宣言順、型は完全一致で渡す）
	template<typename RetT, typename... ArgTs>
	RetT CallUFunc(UObject* Obj, FName FuncName, const ArgTs&... Args)
	{
		UFunction* Func = Obj->FindFunctionChecked(FuncName);
		FStructOnScope Params(Func);
		uint8* Buf = Params.GetStructMemory();

		TArray<FProperty*> InProps;
		FProperty* RetProp = nullptr;
		for (TFieldIterator<FProperty> It(Func); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm)) { RetProp = *It; }
			else { InProps.Add(*It); }
		}
		check(InProps.Num() == sizeof...(ArgTs));

		int32 Index = 0;
		auto SetArg = [&](const auto& Value)
			{
				FProperty* Prop = InProps[Index++];
				check(Prop->GetSize() == sizeof(Value));
				FMemory::Memcpy(Prop->ContainerPtrToValuePtr<void>(Buf), &Value, sizeof(Value));
			};
		(SetArg(Args), ...);

		Obj->ProcessEvent(Func, Buf);

		if constexpr (!std::is_void_v<RetT>)
		{
			check(RetProp && RetProp->GetSize() == sizeof(RetT));
			RetT Out{};
			FMemory::Memcpy(&Out, RetProp->ContainerPtrToValuePtr<void>(Buf), sizeof(RetT));
			return Out;
		}
	}

	FTransform GetBoneTransform(USkeletonModifier* Mod, FName Bone, bool bGlobal)
	{
		return CallUFunc<FTransform>(Mod, TEXT("GetBoneTransform"), Bone, bGlobal);
	}

	bool AddBoneAt(USkeletonModifier* Mod, FName Bone, FName Parent, FName CopyFrom)
	{
		const TArray<FName> Existing = CallUFunc<TArray<FName>>(Mod, TEXT("GetAllBoneNames"));
		if (Existing.Contains(Bone))
		{
			UE_LOG(LogTemp, Log, TEXT("already has bone : %s"), *Bone.ToString());
			return true; // 既にあればスキップ（再実行対策）
		}

		FTransform Local = FTransform::Identity;
		if (!CopyFrom.IsNone())
		{
			const FTransform SrcGlobal = GetBoneTransform(Mod, CopyFrom, true);
			const FTransform ParentGlobal = GetBoneTransform(Mod, Parent, true);
			Local = SrcGlobal.GetRelativeTransform(ParentGlobal);
		}
		return CallUFunc<bool>(Mod, TEXT("AddBone"), Bone, Parent, Local);
	}
}


bool UWvEditorBlueprintFunctionLibrary::RestoreUEFNAnimationImportPathsAndReimport()
{
	const FString GameRoot = TEXT("/Game/Characters/UEFN_Mannequin/Animations");
	const FString ImportRoot = TEXT("D:/Work/UE5/Characters/M_UEFN/Animation/MotionMatching");

	const FName GameRootName(*GameRoot);

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	TArray<FAssetData> AssetList;
	AssetRegistryModule.Get().GetAssetsByPath(
		GameRootName,
		AssetList,
		true,
		false);

	int32 AnimSequenceCount = 0;
	int32 ReimportedCount = 0;
	int32 ErrorCount = 0;

	for (const FAssetData& AssetData : AssetList)
	{
		UAnimSequence* AnimSequence = Cast<UAnimSequence>(AssetData.GetAsset());
		if (!AnimSequence)
		{
			continue;
		}

		++AnimSequenceCount;

		if (!AnimSequence->AssetImportData)
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[RestoreAnimationImportPath] AssetImportData is null: %s"),
				*AnimSequence->GetPathName());

			++ErrorCount;
			continue;
		}

		FString PackagePath = AssetData.PackagePath.ToString();

		if (!PackagePath.StartsWith(GameRoot, ESearchCase::IgnoreCase))
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[RestoreAnimationImportPath] Unexpected package path: %s"),
				*PackagePath);

			++ErrorCount;
			continue;
		}

		FString RelativeDirectory = PackagePath.RightChop(GameRoot.Len());
		RelativeDirectory.RemoveFromStart(TEXT("/"));

		FString SourceFilename;

		if (RelativeDirectory.IsEmpty())
		{
			SourceFilename = FPaths::Combine(
				ImportRoot,
				AnimSequence->GetName() + TEXT(".fbx"));
		}
		else
		{
			SourceFilename = FPaths::Combine(
				ImportRoot,
				RelativeDirectory,
				AnimSequence->GetName() + TEXT(".fbx"));
		}

		FPaths::NormalizeFilename(SourceFilename);

		if (!FPaths::FileExists(SourceFilename))
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[RestoreAnimationImportPath] FBX not found: Asset=%s, ExpectedFBX=%s"),
				*AnimSequence->GetPathName(),
				*SourceFilename);

			++ErrorCount;
			continue;
		}

		AnimSequence->Modify();
		AnimSequence->AssetImportData->Modify();

		AnimSequence->AssetImportData->UpdateFilenameOnly(SourceFilename);

		AnimSequence->MarkPackageDirty();

		UE_LOG(
			LogTemp,
			Log,
			TEXT("[RestoreAnimationImportPath] Assigned: %s -> %s"),
			*AnimSequence->GetPathName(),
			*SourceFilename);

		const bool bReimported =
			FReimportManager::Instance()->Reimport(
				AnimSequence,
				false);

		if (!bReimported)
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[RestoreAnimationImportPath] Reimport failed: Asset=%s, FBX=%s"),
				*AnimSequence->GetPathName(),
				*SourceFilename);

			++ErrorCount;
			continue;
		}

		++ReimportedCount;

		UE_LOG(
			LogTemp,
			Verbose,
			TEXT("[RestoreAnimationImportPath] Reimport OK: %s"),
			*AnimSequence->GetPathName());
	}

	if (AnimSequenceCount == 0)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[RestoreAnimationImportPath] No AnimSequence found under: %s"),
			*GameRoot);

		return false;
	}

	if (ErrorCount > 0)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[RestoreAnimationImportPath] Finished. AnimSequences=%d, Reimported=%d, Errors=%d"),
			AnimSequenceCount,
			ReimportedCount,
			ErrorCount);

		return false;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[RestoreAnimationImportPath] Finished successfully. AnimSequences=%d, Reimported=%d"),
		AnimSequenceCount,
		ReimportedCount);

	return true;
}


bool UWvEditorBlueprintFunctionLibrary::ValidateUEFNMannequinAnimationImportPaths()
{
	const FString TargetPackagePathString = TEXT("/Game/Characters/UEFN_Mannequin/Animations");
	const FName TargetPackagePath(*TargetPackagePathString);

	const FString ExpectedImportRoot = TEXT("D:/Work/UE5/Characters/M_UEFN/Animation");

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[ValidateAnimationImportPath] Before Search: String=%s, FName=%s, IsNone=%s"),
		*TargetPackagePathString,
		*TargetPackagePath.ToString(),
		TargetPackagePath.IsNone() ? TEXT("true") : TEXT("false"));

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	TArray<FAssetData> AssetList;

	const bool bFound = AssetRegistryModule.Get().GetAssetsByPath(
		TargetPackagePath,
		AssetList,
		true,
		false);

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[ValidateAnimationImportPath] PackagePath=%s, GetAssetsByPath=%s, FoundAssets=%d"),
		*TargetPackagePath.ToString(),
		bFound ? TEXT("true") : TEXT("false"),
		AssetList.Num());

	FString NormalizedExpectedRoot = ExpectedImportRoot;
	FPaths::NormalizeFilename(NormalizedExpectedRoot);
	NormalizedExpectedRoot.RemoveFromEnd(TEXT("/"));
	NormalizedExpectedRoot += TEXT("/");

	int32 AnimSequenceCount = 0;
	int32 ValidCount = 0;
	int32 ErrorCount = 0;

	for (const FAssetData& AssetData : AssetList)
	{
		UAnimSequence* AnimSequence = Cast<UAnimSequence>(AssetData.GetAsset());
		if (!AnimSequence)
		{
			continue;
		}

		++AnimSequenceCount;

		if (!AnimSequence->AssetImportData)
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[ValidateAnimationImportPath] AssetImportData is null: %s"),
				*AnimSequence->GetPathName());

			++ErrorCount;
			continue;
		}

		FString ImportFilename = AnimSequence->AssetImportData->GetFirstFilename();

		if (ImportFilename.IsEmpty())
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[ValidateAnimationImportPath] Import path is empty: %s"),
				*AnimSequence->GetPathName());

			++ErrorCount;
			continue;
		}

		FPaths::NormalizeFilename(ImportFilename);

		if (!ImportFilename.StartsWith(NormalizedExpectedRoot, ESearchCase::IgnoreCase))
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("[ValidateAnimationImportPath] Invalid import path: Asset=%s, Import=%s, ExpectedRoot=%s"),
				*AnimSequence->GetPathName(),
				*ImportFilename,
				*NormalizedExpectedRoot);

			++ErrorCount;
			continue;
		}

		UE_LOG(
			LogTemp,
			Verbose,
			TEXT("[ValidateAnimationImportPath] OK: %s -> %s"),
			*AnimSequence->GetPathName(),
			*ImportFilename);

		++ValidCount;
	}

	if (AssetList.IsEmpty())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[ValidateAnimationImportPath] No assets found under: %s"),
			*TargetPackagePath.ToString());

		return false;
	}

	if (AnimSequenceCount == 0)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[ValidateAnimationImportPath] Assets found, but no AnimSequence found. Assets=%d, Path=%s"),
			AssetList.Num(),
			*TargetPackagePath.ToString());

		return false;
	}

	if (ErrorCount > 0)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[ValidateAnimationImportPath] Finished. Assets=%d, AnimSequences=%d, Valid=%d, Errors=%d"),
			AssetList.Num(),
			AnimSequenceCount,
			ValidCount,
			ErrorCount);

		return false;
	}

	UE_LOG(
		LogTemp,
		Verbose,
		TEXT("[ValidateAnimationImportPath] Finished. All animations are valid. AnimSequences=%d"),
		AnimSequenceCount);

	return true;
}

int32 UWvEditorBlueprintFunctionLibrary::ReplaceAnimationSourcePathAndReimport(
	const FName PackagePath,
	const FString& OldSourceRoot,
	const FString& NewSourceRoot,
	const bool bReimport)
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	TArray<FAssetData> Assets;
	AssetRegistryModule.Get().GetAssetsByPath(PackagePath, Assets, true, true);

	FString NormalizedOldRoot = OldSourceRoot;
	FString NormalizedNewRoot = NewSourceRoot;
	FPaths::NormalizeFilename(NormalizedOldRoot);
	FPaths::NormalizeFilename(NormalizedNewRoot);
	NormalizedOldRoot.RemoveFromStart(TEXT("/"));
	NormalizedOldRoot.RemoveFromEnd(TEXT("/"));
	NormalizedNewRoot.RemoveFromEnd(TEXT("/"));

	int32 AnimCount = 0;
	int32 EmptyCount = 0;
	int32 RootNotFoundCount = 0;
	int32 MissingFileCount = 0;
	int32 ReimportFailedCount = 0;
	int32 UpdatedCount = 0;

	for (const FAssetData& AssetData : Assets)
	{
		UAnimSequence* AnimSequence = Cast<UAnimSequence>(AssetData.GetAsset());
		if (!AnimSequence)
		{
			continue;
		}

		++AnimCount;

		UAssetImportData* ImportData = AnimSequence->AssetImportData;
		if (!ImportData)
		{
			++EmptyCount;
			UE_LOG(LogTemp, Warning, TEXT("[ReplaceAnimSource] AssetImportData is null: %s"), *AnimSequence->GetPathName());
			continue;
		}

		const FAssetImportInfo& SourceData = ImportData->GetSourceData();
		if (SourceData.SourceFiles.IsEmpty())
		{
			++EmptyCount;
			UE_LOG(LogTemp, Warning, TEXT("[ReplaceAnimSource] Source path is empty: %s"), *AnimSequence->GetPathName());
			continue;
		}

		FString StoredFilename = SourceData.SourceFiles[0].RelativeFilename;
		FPaths::NormalizeFilename(StoredFilename);

		if (StoredFilename.IsEmpty())
		{
			++EmptyCount;
			UE_LOG(LogTemp, Warning, TEXT("[ReplaceAnimSource] Stored source path is empty: %s"), *AnimSequence->GetPathName());
			continue;
		}

		const int32 RootIndex = StoredFilename.Find(
			NormalizedOldRoot,
			ESearchCase::IgnoreCase,
			ESearchDir::FromStart);

		if (RootIndex == INDEX_NONE)
		{
			++RootNotFoundCount;
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("[ReplaceAnimSource] Root not found:\nAsset: %s\nStored: %s\nResolved: %s\nOldRoot: %s"),
				*AnimSequence->GetPathName(),
				*StoredFilename,
				*ImportData->GetFirstFilename(),
				*NormalizedOldRoot);
			continue;
		}

		FString RelativePath = StoredFilename.Mid(RootIndex + NormalizedOldRoot.Len());
		RelativePath.RemoveFromStart(TEXT("/"));

		// 元FBXソースにだけ存在する "FBX" ディレクトリを除去
		TArray<FString> PathParts;
		RelativePath.ParseIntoArray(PathParts, TEXT("/"), true);
		PathParts.RemoveAll([](const FString& Part)
			{
				return Part.Equals(TEXT("FBX"), ESearchCase::IgnoreCase);
			});

		RelativePath = FString::Join(PathParts, TEXT("/"));

		FString NewFilename = FPaths::Combine(NormalizedNewRoot, RelativePath);
		FPaths::NormalizeFilename(NewFilename);

		if (!FPaths::FileExists(NewFilename))
		{
			++MissingFileCount;
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("[ReplaceAnimSource] Missing:\nAsset: %s\nStored: %s\nNew: %s"),
				*AnimSequence->GetPathName(),
				*StoredFilename,
				*NewFilename);
			continue;
		}

		const FString ResolvedBefore = ImportData->GetFirstFilename();

		AnimSequence->Modify();
		ImportData->Modify();

		// SourceFiles[0] のパスを更新
		ImportData->UpdateFilenameOnly(NewFilename, 0);

		AnimSequence->MarkPackageDirty();
		ImportData->MarkPackageDirty();

		// 更新後の保存値を確認
		const FAssetImportInfo& UpdatedSourceData = ImportData->GetSourceData();

		FString StoredAfter;
		if (!UpdatedSourceData.SourceFiles.IsEmpty())
		{
			StoredAfter = UpdatedSourceData.SourceFiles[0].RelativeFilename;
			FPaths::NormalizeFilename(StoredAfter);
		}

		const FString ResolvedAfter = ImportData->GetFirstFilename();

		UE_LOG(
			LogTemp,
			Display,
			TEXT(
				"[ReplaceAnimSource] Updated:\n"
				"Asset: %s\n"
				"Stored Before: %s\n"
				"Stored After : %s\n"
				"Resolved Before: %s\n"
				"Resolved After : %s"),
			*AnimSequence->GetPathName(),
			*StoredFilename,
			*StoredAfter,
			*ResolvedBefore,
			*ResolvedAfter);

		if (bReimport)
		{
			const bool bReimportResult = FReimportManager::Instance()->Reimport(
				AnimSequence,
				false,
				false,
				NewFilename,
				nullptr,
				0,
				false,
				true,
				false);

			if (!bReimportResult)
			{
				++ReimportFailedCount;
				UE_LOG(
					LogTemp,
					Error,
					TEXT("[ReplaceAnimSource] Reimport failed:\nAsset: %s\nSource: %s"),
					*AnimSequence->GetPathName(),
					*NewFilename);

				continue;
			}
		}

		++UpdatedCount;
	}

	UE_LOG(
		LogTemp,
		Display,
		TEXT(
			"[ReplaceAnimSource] Finished. "
			"Scanned=%d AnimSequence=%d Empty=%d RootNotFound=%d "
			"MissingFile=%d ReimportFailed=%d Updated=%d"),
		Assets.Num(),
		AnimCount,
		EmptyCount,
		RootNotFoundCount,
		MissingFileCount,
		ReimportFailedCount,
		UpdatedCount);

	return UpdatedCount;
}

void UWvEditorBlueprintFunctionLibrary::ReImportAnimation(const TArray<FName> PackagePaths)
{

	TArray<UAnimSequenceBase*> OutAnimations;
	UWvEditorBlueprintFunctionLibrary::LoadAssetsByAnimation(PackagePaths, OutAnimations);

	for (UAnimSequenceBase* Anim : OutAnimations)
	{
		UWvEditorBlueprintFunctionLibrary::Reimport(Anim);
	}
}

bool UWvEditorBlueprintFunctionLibrary::Reimport(UObject* InAsset)
{
	if (!InAsset)
	{
		return false;
	}
	return FReimportManager::Instance()->Reimport(InAsset, true);
}

void UWvEditorBlueprintFunctionLibrary::LoadAssetsByAnimation(const TArray<FName> PackagePaths, TArray<UAnimSequenceBase*>& OutAnimations)
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(FName("AssetRegistry"));

	for (FName PackagePath : PackagePaths)
	{
		TArray<FAssetData> OutAssetList;
		AssetRegistryModule.Get().GetAssetsByPath(PackagePath, OutAssetList, true, true);

		for (FAssetData Asset : OutAssetList)
		{
			if (!Asset.GetAsset())
			{
				continue;
			}

			UAnimSequenceBase* AnimInstance = Cast<UAnimSequenceBase>(Asset.GetAsset());
			if (!AnimInstance)
			{
				continue;
			}
			UE_LOG(LogTemp, Log, TEXT("AnimAssetName => %s"), *AnimInstance->GetName());
			OutAnimations.Add(AnimInstance);
		}
	}

	OutAnimations.RemoveAll([](UAnimSequenceBase* AnimSequence)
		{
			return AnimSequence == nullptr;
		});
}



void UWvEditorBlueprintFunctionLibrary::CopyBlendProfiles(USkeleton* SourceSkeleton, TArray<USkeleton*> TargetSkeletons)
{
	if (!SourceSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr source skeleton"));
		return;
	}

	for (USkeleton* TargetSkeleton : TargetSkeletons)
	{
		if (!IsValid(TargetSkeleton))
		{
			continue;
		}

		// TargetSkeleton を編集可能な状態にする
		TargetSkeleton->Modify();
		TargetSkeleton->MarkPackageDirty();

		TMap<FName, TArray<const UBlendProfile*>> UniqueBlendProfiles;

		for (const TObjectPtr<UBlendProfile>& BlendProfile : SourceSkeleton->BlendProfiles)
		{
			UniqueBlendProfiles.FindOrAdd(BlendProfile->GetFName()).Add(BlendProfile.Get());
		}

		for (const TPair<FName, TArray<const UBlendProfile*>>& BlendProfilesPair : UniqueBlendProfiles)
		{
			const FName BlendProfileName = BlendProfilesPair.Key;
			const TArray<const UBlendProfile*>& BlendProfiles = BlendProfilesPair.Value;

			// 既存の BlendProfile を削除（あれば）
			if (UBlendProfile* ExistingProfile = TargetSkeleton->GetBlendProfile(BlendProfileName))
			{
				UE_LOG(LogTemp, Warning, TEXT("Existing Blend Profile %s found. Deleting..."), *BlendProfileName.ToString());
				TargetSkeleton->BlendProfiles.Remove(ExistingProfile);
			}

			UBlendProfile* MergedBlendProfile = TargetSkeleton->CreateNewBlendProfile(BlendProfilesPair.Key);

			UE_LOG(LogTemp, Log, TEXT("Copying Blend Profile: %s"), *BlendProfileName.ToString());

			const FReferenceSkeleton& TargetRefSkeleton = TargetSkeleton->GetReferenceSkeleton();

			for (int32 ProfileIndex = 0; ProfileIndex < BlendProfiles.Num(); ++ProfileIndex)
			{
				const UBlendProfile* Profile = BlendProfiles[ProfileIndex];
				MergedBlendProfile->Mode = ProfileIndex == 0 ? Profile->Mode : MergedBlendProfile->Mode;

				// Mismatch in terms of blend profile type
				ensure(MergedBlendProfile->Mode == Profile->Mode);

				for (const FBlendProfileBoneEntry& Entry : Profile->ProfileEntries)
				{
					const FName BoneName = Entry.BoneReference.BoneName;
					float SourceBlendScale = Entry.BlendScale;

					// Bone が TargetSkeleton に存在しない場合はスキップ
					if (TargetRefSkeleton.FindBoneIndex(BoneName) == INDEX_NONE)
					{
						UE_LOG(LogTemp, Warning, TEXT("Skipping Bone: %s, not found in TargetSkeleton"), *BoneName.ToString());
						continue;
					}

					// Overlapping bone entries
					ensure(!MergedBlendProfile->ProfileEntries.ContainsByPredicate([Entry](const FBlendProfileBoneEntry& InEntry)
						{
							return InEntry.BoneReference.BoneName == Entry.BoneReference.BoneName;
						}));

					MergedBlendProfile->SetBoneBlendScale(Entry.BoneReference.BoneName, Entry.BlendScale, false, true);

					const float TargetBlendScale = MergedBlendProfile->GetBoneBlendScale(BoneName);
					UE_LOG(LogTemp, Log, TEXT("Bone: %s, Source Blend Scale: %f, Target Blend Scale: %f"), *BoneName.ToString(), SourceBlendScale, TargetBlendScale);
				}
			}
		}

		// Skeleton を保存
		TargetSkeleton->MarkPackageDirty();
		TargetSkeleton->Modify();
	}

	UE_LOG(LogTemp, Log, TEXT("Blend Profile Copy Completed"));
}

void UWvEditorBlueprintFunctionLibrary::CopySkeletalSockets(USkeleton* SourceSkeleton, TArray<USkeleton*> TargetSkeletons)
{
	if (!SourceSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr source skeleton"));
		return;
	}


	for (USkeleton* TargetSkeleton : TargetSkeletons)
	{

		// TargetSkeleton を編集可能な状態にする
		TargetSkeleton->Modify();
		TargetSkeleton->MarkPackageDirty();

		// 既存のソケットをハッシュ化してマップを作成
		TSet<uint32> ExistingSocketHashes;
		for (const TObjectPtr<USkeletalMeshSocket>& ExistingSocket : TargetSkeleton->Sockets)
		{
			const uint32 Hash = HashCombine(GetTypeHash(ExistingSocket->SocketName), GetTypeHash(ExistingSocket->BoneName));
			ExistingSocketHashes.Add(Hash);
		}

		// コピー対象のソケットをハッシュ化してマップを作成
		TMap<uint32, TObjectPtr<USkeletalMeshSocket>> HashToSockets;
		for (const TObjectPtr<USkeletalMeshSocket>& Socket : SourceSkeleton->Sockets)
		{
			const uint32 Hash = HashCombine(GetTypeHash(Socket->SocketName), GetTypeHash(Socket->BoneName));
			HashToSockets.Add(Hash, Socket);
		}

		TArray<TObjectPtr<USkeletalMeshSocket>> Sockets;
		HashToSockets.GenerateValueArray(Sockets);

		int32 CopiedSockets = 0;
		int32 SkippedSockets = 0;


		for (const TObjectPtr<USkeletalMeshSocket>& MergeSocket : Sockets)
		{
			const uint32 Hash = HashCombine(GetTypeHash(MergeSocket->SocketName), GetTypeHash(MergeSocket->BoneName));

			// 既存のソケットがある場合はスキップ
			if (ExistingSocketHashes.Contains(Hash))
			{
				UE_LOG(LogTemp, Warning, TEXT("Skipping existing socket: %s (Bone: %s)"), *MergeSocket->SocketName.ToString(), *MergeSocket->BoneName.ToString());
				SkippedSockets++;

				continue;
			}

			USkeletalMeshSocket* NewSocket = NewObject<USkeletalMeshSocket>(TargetSkeleton);
			if (NewSocket != nullptr)
			{
				TargetSkeleton->Sockets.Add(NewSocket);

				// Copy over all socket information
				NewSocket->SocketName = MergeSocket->SocketName;
				NewSocket->BoneName = MergeSocket->BoneName;
				NewSocket->RelativeLocation = MergeSocket->RelativeLocation;
				NewSocket->RelativeRotation = MergeSocket->RelativeRotation;
				NewSocket->RelativeScale = MergeSocket->RelativeScale;
				NewSocket->bForceAlwaysAnimated = MergeSocket->bForceAlwaysAnimated;

				UE_LOG(LogTemp, Log, TEXT("Copied socket: %s (Bone: %s)"), *NewSocket->SocketName.ToString(), *NewSocket->BoneName.ToString());
				CopiedSockets++;
			}
		}

		// Skeleton を保存
		TargetSkeleton->MarkPackageDirty();
		TargetSkeleton->Modify();

		UE_LOG(LogTemp, Log, TEXT("Socket Copy Completed for TargetSkeleton: %s | Copied: %d | Skipped: %d"), *TargetSkeleton->GetName(), CopiedSockets, SkippedSockets);
	}

	UE_LOG(LogTemp, Log, TEXT("Socket Copy Completed"));
}

void UWvEditorBlueprintFunctionLibrary::CopySkeletalSlots(USkeleton* SourceSkeleton, TArray<USkeleton*> TargetSkeletons)
{
	if (!SourceSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr source skeleton"));
		return;
	}

	for (USkeleton* TargetSkeleton : TargetSkeletons)
	{
		if (!TargetSkeleton)
		{
			UE_LOG(LogTemp, Error, TEXT("nullptr target skeleton"));
			continue;
		}

		// TargetSkeleton を編集可能な状態にする
		TargetSkeleton->Modify();
		TargetSkeleton->MarkPackageDirty();

		// 既存のスロットを取得
		TMap<FName, TSet<FName>> ExistingSlots;
		for (const FAnimSlotGroup& SlotGroup : TargetSkeleton->GetSlotGroups())
		{
			ExistingSlots.FindOrAdd(SlotGroup.GroupName).Append(SlotGroup.SlotNames);
		}

		// ソーススケルトンのスロットを取得
		TMap<FName, TSet<FName>> GroupToSlotNames;
		const TArray<FAnimSlotGroup>& SlotGroups = SourceSkeleton->GetSlotGroups();
		for (const FAnimSlotGroup& AnimSlotGroup : SlotGroups)
		{
			GroupToSlotNames.FindOrAdd(AnimSlotGroup.GroupName).Append(AnimSlotGroup.SlotNames);
		}

		int32 CopiedSlots = 0;
		int32 SkippedSlots = 0;

		// スロットをコピー
		for (const TPair<FName, TSet<FName>>& SlotGroupNamePair : GroupToSlotNames)
		{
			const FName GroupName = SlotGroupNamePair.Key;
			const TSet<FName>& SlotNames = SlotGroupNamePair.Value;

			// グループを追加
			TargetSkeleton->AddSlotGroupName(GroupName);

			for (const FName& SlotName : SlotNames)
			{
				// 既存のスロットならスキップ
				if (ExistingSlots.Contains(GroupName) && ExistingSlots[GroupName].Contains(SlotName))
				{
					UE_LOG(LogTemp, Warning, TEXT("Skipping existing slot: %s (Group: %s)"), *SlotName.ToString(), *GroupName.ToString());
					SkippedSlots++;
					continue;
				}

				// 新規スロットを追加
				TargetSkeleton->SetSlotGroupName(SlotName, GroupName);
				UE_LOG(LogTemp, Log, TEXT("Copied slot: %s (Group: %s)"), *SlotName.ToString(), *GroupName.ToString());
				CopiedSlots++;
			}
		}

		// Skeleton を保存
		TargetSkeleton->MarkPackageDirty();
		TargetSkeleton->Modify();

		UE_LOG(LogTemp, Log, TEXT("Slot Copy Completed for TargetSkeleton: %s | Copied: %d | Skipped: %d"), *TargetSkeleton->GetName(), CopiedSlots, SkippedSlots);
	}

	UE_LOG(LogTemp, Log, TEXT("Slots Copy Completed"));
}


void UWvEditorBlueprintFunctionLibrary::CopySkeletalVirtualBones(USkeleton* SourceSkeleton, const TArray<USkeleton*>& TargetSkeletons)
{
#if WITH_EDITOR
	if (!SourceSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("nullptr source skeleton"));
		return;
	}

	// 参照ではなくコピー（Source==Target のケースでも安全に）
	const TArray<FVirtualBone> SourceVBones = SourceSkeleton->GetVirtualBones();

	for (USkeleton* TargetSkeleton : TargetSkeletons)
	{
		if (!TargetSkeleton || TargetSkeleton == SourceSkeleton)
		{
			continue;
		}

		FScopedTransaction Transaction(NSLOCTEXT("WvEditor", "CopyVirtualBones", "Copy Virtual Bones"));
		TargetSkeleton->Modify();

		auto FindTargetVB = [TargetSkeleton](FName Name) -> const FVirtualBone*
			{
				return TargetSkeleton->GetVirtualBones().FindByPredicate(
					[Name](const FVirtualBone& VB) { return VB.VirtualBoneName == Name; });
			};

		// 実ボーン or 既存VB として存在するか
		auto BoneExists = [TargetSkeleton, &FindTargetVB](FName Name)
			{
				return TargetSkeleton->GetReferenceSkeleton().FindRawBoneIndex(Name) != INDEX_NONE
					|| FindTargetVB(Name) != nullptr;
			};

		TArray<const FVirtualBone*> Pending;
		for (const FVirtualBone& VB : SourceVBones)
		{
			Pending.Add(&VB);
		}

		int32 Copied = 0, Skipped = 0;
		bool bProgress = true;

		// 親VBが先に作られるよう、進展がなくなるまで繰り返す
		while (Pending.Num() > 0 && bProgress)
		{
			bProgress = false;

			for (int32 i = 0; i < Pending.Num();)
			{
				const FVirtualBone& SrcVB = *Pending[i];

				// 同名が既にある
				if (const FVirtualBone* Existing = FindTargetVB(SrcVB.VirtualBoneName))
				{
					if (Existing->SourceBoneName != SrcVB.SourceBoneName || Existing->TargetBoneName != SrcVB.TargetBoneName)
					{
						UE_LOG(LogTemp, Warning, TEXT("[%s] Name conflict: %s (existing Src:%s Tgt:%s / source Src:%s Tgt:%s)"),
							*TargetSkeleton->GetName(), *SrcVB.VirtualBoneName.ToString(),
							*Existing->SourceBoneName.ToString(), *Existing->TargetBoneName.ToString(),
							*SrcVB.SourceBoneName.ToString(), *SrcVB.TargetBoneName.ToString());
					}
					Skipped++;
					Pending.RemoveAt(i);
					bProgress = true;
					continue;
				}

				// 親（Source）/ Target がまだ無い → 後回し
				if (!BoneExists(SrcVB.SourceBoneName) || !BoneExists(SrcVB.TargetBoneName))
				{
					++i;
					continue;
				}

				FName GeneratedName;
				if (TargetSkeleton->AddNewVirtualBone(SrcVB.SourceBoneName, SrcVB.TargetBoneName, GeneratedName))
				{
					if (GeneratedName != SrcVB.VirtualBoneName)
					{
						TargetSkeleton->RenameVirtualBone(GeneratedName, SrcVB.VirtualBoneName);
					}
					UE_LOG(LogTemp, Log, TEXT("[%s] Copied: %s (Src:%s, Tgt:%s)"),
						*TargetSkeleton->GetName(), *SrcVB.VirtualBoneName.ToString(),
						*SrcVB.SourceBoneName.ToString(), *SrcVB.TargetBoneName.ToString());
					Copied++;
				}
				else
				{
					// 同じ Source/Target の組み合わせが別名で既に存在する等
					UE_LOG(LogTemp, Warning, TEXT("[%s] AddNewVirtualBone failed: %s (Src:%s, Tgt:%s)"),
						*TargetSkeleton->GetName(), *SrcVB.VirtualBoneName.ToString(),
						*SrcVB.SourceBoneName.ToString(), *SrcVB.TargetBoneName.ToString());
					Skipped++;
				}

				Pending.RemoveAt(i);
				bProgress = true;
			}
		}

		// 最後まで親が見つからなかったもの
		for (const FVirtualBone* VB : Pending)
		{
			UE_LOG(LogTemp, Error, TEXT("[%s] Missing bone, not copied: %s (Src:%s, Tgt:%s)"),
				*TargetSkeleton->GetName(), *VB->VirtualBoneName.ToString(),
				*VB->SourceBoneName.ToString(), *VB->TargetBoneName.ToString());
			Skipped++;
		}

		TargetSkeleton->MarkPackageDirty();
		UE_LOG(LogTemp, Log, TEXT("Virtual Bone Copy Completed for '%s' | Copied: %d | Skipped: %d"),
			*TargetSkeleton->GetName(), Copied, Skipped);
	}
#endif
}



void UWvEditorBlueprintFunctionLibrary::CopySkeletonCurves(USkeleton* SourceSkeleton, const TArray<USkeleton*>& TargetSkeletons)
{
	if (!SourceSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("CopySkeletonCurves: SourceSkeleton is null"));
		return;
	}

	TArray<FName> CurveNames;
	SourceSkeleton->GetCurveMetaDataNames(CurveNames);

	for (USkeleton* TargetSkeleton : TargetSkeletons)
	{
		if (!TargetSkeleton)
		{
			UE_LOG(LogTemp, Error, TEXT("CopySkeletonCurves: Skipping null TargetSkeleton"));
			continue;
		}

		TargetSkeleton->Modify();
		TargetSkeleton->MarkPackageDirty();

		int32 Added = 0, Skipped = 0;
		for (const FName& Name : CurveNames)
		{
			if (TargetSkeleton->GetCurveMetaData(Name) != nullptr)
			{
				Skipped++;
				continue;
			}

			const FCurveMetaData* Meta = SourceSkeleton->GetCurveMetaData(Name);
			if (TargetSkeleton->AddCurveMetaData(Name, /*bTransact=*/true))
			{
				TargetSkeleton->AccumulateCurveMetaData(Name, false, false);
				Added++;
				UE_LOG(LogTemp, Log, TEXT("Copied curve '%s' to '%s'"), *Name.ToString(), *TargetSkeleton->GetName());
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Failed to add curve '%s' to '%s'"), *Name.ToString(), *TargetSkeleton->GetName());
			}
			UE_LOG(LogTemp, Log, TEXT("curve '%s' to '%s'"), *Name.ToString(), *TargetSkeleton->GetName());
		}
		UE_LOG(LogTemp, Warning, TEXT("CopySkeletonCurves for '%s' completed: Added=%d, Skipped=%d"), *TargetSkeleton->GetName(), Added, Skipped);
	}
}

bool UWvEditorBlueprintFunctionLibrary::AddMannequinIKBones(USkeletalMesh* Mesh)
{
	if (!Mesh) return false;

	USkeletonModifier* Mod = NewObject<USkeletonModifier>();
	if (!WvEditorHelper::CallUFunc<bool>(Mod, TEXT("SetSkeletalMesh"), Mesh))
	{
		return false;
	}

	using namespace WvEditorHelper;
	AddBoneAt(Mod, TEXT("ik_foot_root"), TEXT("root"), NAME_None);
	AddBoneAt(Mod, TEXT("ik_foot_l"), TEXT("ik_foot_root"), TEXT("foot_l"));
	AddBoneAt(Mod, TEXT("ik_foot_r"), TEXT("ik_foot_root"), TEXT("foot_r"));

	AddBoneAt(Mod, TEXT("ik_hand_root"), TEXT("root"), NAME_None);
	AddBoneAt(Mod, TEXT("ik_hand_gun"), TEXT("ik_hand_root"), TEXT("hand_r"));
	AddBoneAt(Mod, TEXT("ik_hand_l"), TEXT("ik_hand_gun"), TEXT("hand_l"));
	AddBoneAt(Mod, TEXT("ik_hand_r"), TEXT("ik_hand_gun"), TEXT("hand_r"));

	AddBoneAt(Mod, TEXT("interaction"), TEXT("root"), NAME_None);
	AddBoneAt(Mod, TEXT("center_of_mass"), TEXT("root"), NAME_None);
	AddBoneAt(Mod, TEXT("attach"), TEXT("root"), NAME_None);

	const bool bOk = WvEditorHelper::CallUFunc<bool>(Mod, TEXT("CommitSkeletonToSkeletalMesh"));
	if (bOk)
	{
		Mesh->MarkPackageDirty();
	}

	return bOk;
}

void UWvEditorBlueprintFunctionLibrary::AddIKBonesToAllMeshesOf(USkeleton* Skeleton)
{
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	FARFilter Filter;
	Filter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;
	Filter.TagsAndValues.Add(TEXT("Skeleton"), FAssetData(Skeleton).GetExportTextName());

	TArray<FAssetData> Assets;
	AR.GetAssets(Filter, Assets);

	for (const FAssetData& Data : Assets)
	{
		if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(Data.GetAsset()))
		{
			const bool bOk = AddMannequinIKBones(Mesh);
			UE_LOG(LogTemp, Log, TEXT("%s : %s"), *Mesh->GetName(), bOk ? TEXT("OK") : TEXT("Failed"));
		}
	}
}


void UWvEditorBlueprintFunctionLibrary::DumpVirtualBones(USkeleton* Skeleton)
{
	if (!Skeleton)
	{
		return;
	}

	UE_LOG(LogTemp, Display, TEXT("=== Virtual Bones: %s ==="), *Skeleton->GetName());
	for (const FVirtualBone& VB : Skeleton->GetVirtualBones())
	{
		UE_LOG(LogTemp, Display, TEXT("%-28s  Source: %-20s  Target: %s"),
			*VB.VirtualBoneName.ToString(),
			*VB.SourceBoneName.ToString(),
			*VB.TargetBoneName.ToString());
	}
}

int32 UWvEditorBlueprintFunctionLibrary::CompareVirtualBones(USkeleton* Reference, USkeleton* Target)
{
	if (!Reference || !Target)
	{
		return INDEX_NONE;
	}

	TMap<FName, const FVirtualBone*> TargetMap;
	for (const FVirtualBone& VB : Target->GetVirtualBones())
	{
		TargetMap.Add(VB.VirtualBoneName, &VB);
	}

	int32 NumIssues = 0;
	for (const FVirtualBone& Ref : Reference->GetVirtualBones())
	{
		const FVirtualBone* const* Found = TargetMap.Find(Ref.VirtualBoneName);
		if (!Found)
		{
			UE_LOG(LogTemp, Warning, TEXT("[MISSING ] %s (Source: %s, Target: %s)"),
				*Ref.VirtualBoneName.ToString(), *Ref.SourceBoneName.ToString(), *Ref.TargetBoneName.ToString());
			++NumIssues;
			continue;
		}

		const FVirtualBone& Tgt = **Found;
		const bool bSameSource = Ref.SourceBoneName == Tgt.SourceBoneName;
		const bool bSameTarget = Ref.TargetBoneName == Tgt.TargetBoneName;

		if (bSameSource && bSameTarget)
		{
			UE_LOG(LogTemp, Display, TEXT("[OK      ] %s"), *Ref.VirtualBoneName.ToString());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[MISMATCH] %s  Source: %s -> %s  Target: %s -> %s"),
				*Ref.VirtualBoneName.ToString(),
				*Ref.SourceBoneName.ToString(), *Tgt.SourceBoneName.ToString(),
				*Ref.TargetBoneName.ToString(), *Tgt.TargetBoneName.ToString());
			++NumIssues;
		}
		TargetMap.Remove(Ref.VirtualBoneName);
	}

	for (const TPair<FName, const FVirtualBone*>& Extra : TargetMap)
	{
		UE_LOG(LogTemp, Display, TEXT("[EXTRA   ] %s (Target only)"), *Extra.Key.ToString());
	}

	UE_LOG(LogTemp, Display, TEXT("Compare done: %d issue(s)"), NumIssues);
	return NumIssues;
}

int32 UWvEditorBlueprintFunctionLibrary::SyncVirtualBones(USkeleton* Reference, USkeleton* Target, bool bOverwriteMismatched)
{
	if (!Reference || !Target)
	{
		return INDEX_NONE;
	}

	const FReferenceSkeleton& TgtRef = Target->GetReferenceSkeleton();
	int32 NumChanged = 0;

	// 先に不一致を削除
	if (bOverwriteMismatched)
	{
		TArray<FName> ToRemove;
		for (const FVirtualBone& Ref : Reference->GetVirtualBones())
		{
			for (const FVirtualBone& Tgt : Target->GetVirtualBones())
			{
				if (Tgt.VirtualBoneName == Ref.VirtualBoneName &&
					(Tgt.SourceBoneName != Ref.SourceBoneName || Tgt.TargetBoneName != Ref.TargetBoneName))
				{
					ToRemove.Add(Tgt.VirtualBoneName);
				}
			}
		}
		if (ToRemove.Num() > 0)
		{
			Target->RemoveVirtualBones(ToRemove);
			NumChanged += ToRemove.Num();
		}
	}

	// 追加（VBがVBをSourceにするケースがあるので、Reference側の順序のまま処理）
	for (const FVirtualBone& Ref : Reference->GetVirtualBones())
	{
		const bool bExists = Target->GetVirtualBones().ContainsByPredicate(
			[&](const FVirtualBone& V) { return V.VirtualBoneName == Ref.VirtualBoneName; });
		if (bExists) continue;

		FName NewName;
		if (!Target->AddNewVirtualBone(Ref.SourceBoneName, Ref.TargetBoneName, NewName))
		{
			UE_LOG(LogTemp, Warning, TEXT("Add failed: %s (Source: %s, Target: %s)"),
				*Ref.VirtualBoneName.ToString(), *Ref.SourceBoneName.ToString(), *Ref.TargetBoneName.ToString());
			continue;
		}
		if (NewName != Ref.VirtualBoneName)
		{
			Target->RenameVirtualBone(NewName, Ref.VirtualBoneName);
		}
		++NumChanged;
	}

	if (NumChanged > 0)
	{
		Target->MarkPackageDirty();
	}
	UE_LOG(LogTemp, Display, TEXT("Sync done: %d change(s)"), NumChanged);
	return NumChanged;
}

