#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AnimationMCPReaderLibrary.generated.h"

UCLASS()
class UAnimationMCPReaderLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // --- Montage Sections ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Montage")
    static FString AddMontageSection(const FString& AssetPath, const FString& SectionName, float StartTime);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Montage")
    static FString DeleteMontageSection(const FString& AssetPath, int32 SectionIndex);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Montage")
    static FString SetSectionNext(const FString& AssetPath, const FString& SectionName, const FString& NextSectionName);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Montage")
    static FString SetSectionTime(const FString& AssetPath, const FString& SectionName, float NewTime);

    // --- BlendSpace Samples ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BlendSpace")
    static FString AddBlendSpaceSample(const FString& AssetPath, const FString& AnimPath, float X, float Y);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BlendSpace")
    static FString EditBlendSpaceSample(const FString& AssetPath, int32 SampleIndex, float X, float Y, const FString& AnimPath);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BlendSpace")
    static FString DeleteBlendSpaceSample(const FString& AssetPath, int32 SampleIndex);

    // --- ABP Graph Reading ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetStateMachines(const FString& AssetPath);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetStateInfo(const FString& AssetPath, const FString& MachineName, const FString& StateName);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetTransitions(const FString& AssetPath, const FString& MachineName);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetBlendNodes(const FString& AssetPath, const FString& GraphName);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetLinkedLayers(const FString& AssetPath);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetGraphs(const FString& AssetPath);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|ABP")
    static FString GetNodes(const FString& AssetPath, const FString& NodeClassFilter);

    // --- Notify Editing ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Notify")
    static FString SetNotifyTime(const FString& AssetPath, int32 NotifyIndex, float NewTime);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Notify")
    static FString SetNotifyDuration(const FString& AssetPath, int32 NotifyIndex, float NewDuration);

    // --- Virtual Bones ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|VirtualBone")
    static FString AddVirtualBone(const FString& AssetPath, const FString& SourceBone, const FString& TargetBone);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|VirtualBone")
    static FString RemoveVirtualBones(const FString& AssetPath, const TArray<FString>& BoneNames);

    // --- Skeleton Info ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Skeleton")
    static FString GetSkeletonInfo(const FString& AssetPath);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|Skeleton")
    static FString GetSkeletalMeshInfo(const FString& AssetPath);

    // --- Bone Tracks ---
    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BoneTrack")
    static FString SetBoneTrackKeys(const FString& AssetPath, const FString& BoneName, const FString& PositionsJson, const FString& RotationsJson, const FString& ScalesJson);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BoneTrack")
    static FString AddBoneTrack(const FString& AssetPath, const FString& BoneName);

    UFUNCTION(BlueprintCallable, Category = "AnimationMCPReader|BoneTrack")
    static FString RemoveBoneTrack(const FString& AssetPath, const FString& BoneName, bool bIncludeChildren);

private:
    // Internal helpers
    static UAnimMontage* LoadMontage(const FString& AssetPath);
    static UBlendSpace* LoadBlendSpace(const FString& AssetPath);
    static UAnimBlueprint* LoadAnimBlueprint(const FString& AssetPath);
    static UAnimSequence* LoadAnimSequence(const FString& AssetPath);
    static USkeleton* LoadSkeleton(const FString& AssetPath);
    static USkeletalMesh* LoadSkeletalMesh(const FString& AssetPath);
    static FString ErrorJson(const FString& Msg);
    static FString SuccessJson(const TSharedPtr<FJsonObject>& Data);
};
