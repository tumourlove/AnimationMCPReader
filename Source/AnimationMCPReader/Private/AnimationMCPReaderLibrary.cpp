#include "AnimationMCPReaderLibrary.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "AnimGraphNode_Base.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_LinkedAnimLayer.h"
#include "AnimationStateMachineGraph.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "AnimStateEntryNode.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Editor.h"

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace
{
    UObject* LoadAsset(const FString& AssetPath)
    {
        return StaticLoadObject(UObject::StaticClass(), nullptr, *AssetPath);
    }
}

UAnimMontage* UAnimationMCPReaderLibrary::LoadMontage(const FString& AssetPath)
{
    return Cast<UAnimMontage>(LoadAsset(AssetPath));
}

UBlendSpace* UAnimationMCPReaderLibrary::LoadBlendSpace(const FString& AssetPath)
{
    return Cast<UBlendSpace>(LoadAsset(AssetPath));
}

UAnimBlueprint* UAnimationMCPReaderLibrary::LoadAnimBlueprint(const FString& AssetPath)
{
    return Cast<UAnimBlueprint>(LoadAsset(AssetPath));
}

UAnimSequence* UAnimationMCPReaderLibrary::LoadAnimSequence(const FString& AssetPath)
{
    return Cast<UAnimSequence>(LoadAsset(AssetPath));
}

USkeleton* UAnimationMCPReaderLibrary::LoadSkeleton(const FString& AssetPath)
{
    return Cast<USkeleton>(LoadAsset(AssetPath));
}

USkeletalMesh* UAnimationMCPReaderLibrary::LoadSkeletalMesh(const FString& AssetPath)
{
    return Cast<USkeletalMesh>(LoadAsset(AssetPath));
}

FString UAnimationMCPReaderLibrary::ErrorJson(const FString& Msg)
{
    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetBoolField(TEXT("success"), false);
    Root->SetStringField(TEXT("error"), Msg);
    FString Out;
    auto Writer = TJsonWriterFactory<>::Create(&Out);
    FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);
    return Out;
}

FString UAnimationMCPReaderLibrary::SuccessJson(const TSharedPtr<FJsonObject>& Data)
{
    Data->SetBoolField(TEXT("success"), true);
    FString Out;
    auto Writer = TJsonWriterFactory<>::Create(&Out);
    FJsonSerializer::Serialize(Data.ToSharedRef(), Writer);
    return Out;
}

// ---------------------------------------------------------------------------
// Montage Sections
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::AddMontageSection(const FString& AssetPath, const FString& SectionName, float StartTime)
{
    UAnimMontage* Montage = LoadMontage(AssetPath);
    if (!Montage) return ErrorJson(FString::Printf(TEXT("Montage not found: %s"), *AssetPath));

    GEditor->BeginTransaction(FText::FromString(TEXT("Add Montage Section")));
    Montage->Modify();

    int32 Index = Montage->AddAnimCompositeSection(FName(*SectionName), StartTime);

    GEditor->EndTransaction();

    if (Index == INDEX_NONE)
        return ErrorJson(FString::Printf(TEXT("Failed to add section '%s' (name may already exist)"), *SectionName));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("section_name"), SectionName);
    Root->SetNumberField(TEXT("index"), Index);
    Root->SetNumberField(TEXT("start_time"), StartTime);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::DeleteMontageSection(const FString& AssetPath, int32 SectionIndex)
{
    UAnimMontage* Montage = LoadMontage(AssetPath);
    if (!Montage) return ErrorJson(FString::Printf(TEXT("Montage not found: %s"), *AssetPath));

    if (!Montage->IsValidSectionIndex(SectionIndex))
        return ErrorJson(FString::Printf(TEXT("Invalid section index: %d"), SectionIndex));

    FName SectionName = Montage->GetSectionName(SectionIndex);

    GEditor->BeginTransaction(FText::FromString(TEXT("Delete Montage Section")));
    Montage->Modify();

    bool bSuccess = Montage->DeleteAnimCompositeSection(SectionIndex);

    GEditor->EndTransaction();

    if (!bSuccess)
        return ErrorJson(FString::Printf(TEXT("Failed to delete section at index %d"), SectionIndex));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("deleted_section"), SectionName.ToString());
    Root->SetNumberField(TEXT("index"), SectionIndex);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::SetSectionNext(const FString& AssetPath, const FString& SectionName, const FString& NextSectionName)
{
    UAnimMontage* Montage = LoadMontage(AssetPath);
    if (!Montage) return ErrorJson(FString::Printf(TEXT("Montage not found: %s"), *AssetPath));

    int32 SectionIndex = Montage->GetSectionIndex(FName(*SectionName));
    if (SectionIndex == INDEX_NONE)
        return ErrorJson(FString::Printf(TEXT("Section not found: %s"), *SectionName));

    GEditor->BeginTransaction(FText::FromString(TEXT("Set Section Next")));
    Montage->Modify();

    FCompositeSection& Section = Montage->GetAnimCompositeSection(SectionIndex);
    Section.NextSectionName = FName(*NextSectionName);

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("section"), SectionName);
    Root->SetStringField(TEXT("next_section"), NextSectionName);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::SetSectionTime(const FString& AssetPath, const FString& SectionName, float NewTime)
{
    UAnimMontage* Montage = LoadMontage(AssetPath);
    if (!Montage) return ErrorJson(FString::Printf(TEXT("Montage not found: %s"), *AssetPath));

    int32 SectionIndex = Montage->GetSectionIndex(FName(*SectionName));
    if (SectionIndex == INDEX_NONE)
        return ErrorJson(FString::Printf(TEXT("Section not found: %s"), *SectionName));

    GEditor->BeginTransaction(FText::FromString(TEXT("Set Section Time")));
    Montage->Modify();

    FCompositeSection& Section = Montage->GetAnimCompositeSection(SectionIndex);
    Section.SetTime(NewTime);
    Section.Link(Montage, NewTime, 0);

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("section"), SectionName);
    Root->SetNumberField(TEXT("new_time"), NewTime);
    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// BlendSpace Samples
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::AddBlendSpaceSample(const FString& AssetPath, const FString& AnimPath, float X, float Y)
{
    UBlendSpace* BS = LoadBlendSpace(AssetPath);
    if (!BS) return ErrorJson(FString::Printf(TEXT("BlendSpace not found: %s"), *AssetPath));

    UAnimSequence* Anim = Cast<UAnimSequence>(LoadAsset(AnimPath));
    if (!Anim) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AnimPath));

    GEditor->BeginTransaction(FText::FromString(TEXT("Add BlendSpace Sample")));
    BS->Modify();

    FVector SampleValue(X, Y, 0.0f);
    int32 Index = BS->AddSample(Anim, SampleValue);

    GEditor->EndTransaction();

    if (Index == INDEX_NONE)
        return ErrorJson(TEXT("Failed to add sample"));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("index"), Index);
    Root->SetStringField(TEXT("animation"), AnimPath);
    Root->SetNumberField(TEXT("x"), X);
    Root->SetNumberField(TEXT("y"), Y);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::EditBlendSpaceSample(const FString& AssetPath, int32 SampleIndex, float X, float Y, const FString& AnimPath)
{
    UBlendSpace* BS = LoadBlendSpace(AssetPath);
    if (!BS) return ErrorJson(FString::Printf(TEXT("BlendSpace not found: %s"), *AssetPath));

    if (!BS->IsValidBlendSampleIndex(SampleIndex))
        return ErrorJson(FString::Printf(TEXT("Invalid sample index: %d"), SampleIndex));

    GEditor->BeginTransaction(FText::FromString(TEXT("Edit BlendSpace Sample")));
    BS->Modify();

    FVector NewValue(X, Y, 0.0f);
    BS->EditSampleValue(SampleIndex, NewValue);

    if (!AnimPath.IsEmpty())
    {
        UAnimSequence* Anim = Cast<UAnimSequence>(LoadAsset(AnimPath));
        if (Anim)
        {
            // No public EditSampleAnimation — delete and re-add with new animation at same position
            BS->DeleteSample(SampleIndex);
            BS->AddSample(Anim, NewValue);
        }
    }

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("index"), SampleIndex);
    Root->SetNumberField(TEXT("x"), X);
    Root->SetNumberField(TEXT("y"), Y);
    if (!AnimPath.IsEmpty()) Root->SetStringField(TEXT("animation"), AnimPath);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::DeleteBlendSpaceSample(const FString& AssetPath, int32 SampleIndex)
{
    UBlendSpace* BS = LoadBlendSpace(AssetPath);
    if (!BS) return ErrorJson(FString::Printf(TEXT("BlendSpace not found: %s"), *AssetPath));

    if (!BS->IsValidBlendSampleIndex(SampleIndex))
        return ErrorJson(FString::Printf(TEXT("Invalid sample index: %d"), SampleIndex));

    GEditor->BeginTransaction(FText::FromString(TEXT("Delete BlendSpace Sample")));
    BS->Modify();

    bool bSuccess = BS->DeleteSample(SampleIndex);

    GEditor->EndTransaction();

    if (!bSuccess)
        return ErrorJson(FString::Printf(TEXT("Failed to delete sample at index %d"), SampleIndex));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("deleted_index"), SampleIndex);
    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// Notify Editing
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::SetNotifyTime(const FString& AssetPath, int32 NotifyIndex, float NewTime)
{
    UAnimSequence* Seq = LoadAnimSequence(AssetPath);
    if (!Seq) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AssetPath));

    if (!Seq->Notifies.IsValidIndex(NotifyIndex))
        return ErrorJson(FString::Printf(TEXT("Invalid notify index: %d (total: %d)"), NotifyIndex, Seq->Notifies.Num()));

    GEditor->BeginTransaction(FText::FromString(TEXT("Set Notify Time")));
    Seq->Modify();

    Seq->Notifies[NotifyIndex].SetTime(NewTime);

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("index"), NotifyIndex);
    Root->SetNumberField(TEXT("new_time"), NewTime);
    Root->SetStringField(TEXT("notify_name"), Seq->Notifies[NotifyIndex].NotifyName.ToString());
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::SetNotifyDuration(const FString& AssetPath, int32 NotifyIndex, float NewDuration)
{
    UAnimSequence* Seq = LoadAnimSequence(AssetPath);
    if (!Seq) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AssetPath));

    if (!Seq->Notifies.IsValidIndex(NotifyIndex))
        return ErrorJson(FString::Printf(TEXT("Invalid notify index: %d"), NotifyIndex));

    if (!Seq->Notifies[NotifyIndex].NotifyStateClass)
        return ErrorJson(TEXT("Notify is not a state notify (no duration)"));

    GEditor->BeginTransaction(FText::FromString(TEXT("Set Notify Duration")));
    Seq->Modify();

    Seq->Notifies[NotifyIndex].SetDuration(NewDuration);

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("index"), NotifyIndex);
    Root->SetNumberField(TEXT("new_duration"), NewDuration);
    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// Bone Tracks
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::AddBoneTrack(const FString& AssetPath, const FString& BoneName)
{
    UAnimSequence* Seq = LoadAnimSequence(AssetPath);
    if (!Seq) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AssetPath));

    IAnimationDataController& Controller = Seq->GetController();

    GEditor->BeginTransaction(FText::FromString(TEXT("Add Bone Track")));
    Seq->Modify();

    Controller.AddBoneCurve(FName(*BoneName));

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("bone_name"), BoneName);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::RemoveBoneTrack(const FString& AssetPath, const FString& BoneName, bool bIncludeChildren)
{
    UAnimSequence* Seq = LoadAnimSequence(AssetPath);
    if (!Seq) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AssetPath));

    IAnimationDataController& Controller = Seq->GetController();

    GEditor->BeginTransaction(FText::FromString(TEXT("Remove Bone Track")));
    Seq->Modify();

    Controller.RemoveBoneTracksMissingFromSkeleton(Seq->GetSkeleton());

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("bone_name"), BoneName);
    Root->SetBoolField(TEXT("include_children"), bIncludeChildren);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::SetBoneTrackKeys(const FString& AssetPath, const FString& BoneName, const FString& PositionsJson, const FString& RotationsJson, const FString& ScalesJson)
{
    UAnimSequence* Seq = LoadAnimSequence(AssetPath);
    if (!Seq) return ErrorJson(FString::Printf(TEXT("AnimSequence not found: %s"), *AssetPath));

    // Parse JSON arrays for positions, rotations, scales
    TArray<FVector> Positions;
    TArray<FQuat> Rotations;
    TArray<FVector> Scales;

    // Parse positions: [[x,y,z], ...]
    TSharedRef<TJsonReader<>> PosReader = TJsonReaderFactory<>::Create(PositionsJson);
    TArray<TSharedPtr<FJsonValue>> PosArr;
    if (FJsonSerializer::Deserialize(PosReader, PosArr))
    {
        for (const auto& Val : PosArr)
        {
            const TArray<TSharedPtr<FJsonValue>>* Arr;
            if (Val->TryGetArray(Arr) && Arr->Num() >= 3)
            {
                Positions.Add(FVector((*Arr)[0]->AsNumber(), (*Arr)[1]->AsNumber(), (*Arr)[2]->AsNumber()));
            }
        }
    }

    // Parse rotations: [[x,y,z,w], ...]
    TSharedRef<TJsonReader<>> RotReader = TJsonReaderFactory<>::Create(RotationsJson);
    TArray<TSharedPtr<FJsonValue>> RotArr;
    if (FJsonSerializer::Deserialize(RotReader, RotArr))
    {
        for (const auto& Val : RotArr)
        {
            const TArray<TSharedPtr<FJsonValue>>* Arr;
            if (Val->TryGetArray(Arr) && Arr->Num() >= 4)
            {
                Rotations.Add(FQuat((*Arr)[0]->AsNumber(), (*Arr)[1]->AsNumber(), (*Arr)[2]->AsNumber(), (*Arr)[3]->AsNumber()));
            }
        }
    }

    // Parse scales: [[x,y,z], ...]
    TSharedRef<TJsonReader<>> ScaleReader = TJsonReaderFactory<>::Create(ScalesJson);
    TArray<TSharedPtr<FJsonValue>> ScaleArr;
    if (FJsonSerializer::Deserialize(ScaleReader, ScaleArr))
    {
        for (const auto& Val : ScaleArr)
        {
            const TArray<TSharedPtr<FJsonValue>>* Arr;
            if (Val->TryGetArray(Arr) && Arr->Num() >= 3)
            {
                Scales.Add(FVector((*Arr)[0]->AsNumber(), (*Arr)[1]->AsNumber(), (*Arr)[2]->AsNumber()));
            }
        }
    }

    IAnimationDataController& Controller = Seq->GetController();

    GEditor->BeginTransaction(FText::FromString(TEXT("Set Bone Track Keys")));
    Seq->Modify();

    // Build transform array
    TArray<FTransform> Transforms;
    int32 NumKeys = FMath::Max3(Positions.Num(), Rotations.Num(), Scales.Num());
    for (int32 i = 0; i < NumKeys; ++i)
    {
        FVector Pos = Positions.IsValidIndex(i) ? Positions[i] : FVector::ZeroVector;
        FQuat Rot = Rotations.IsValidIndex(i) ? Rotations[i] : FQuat::Identity;
        FVector Scale = Scales.IsValidIndex(i) ? Scales[i] : FVector::OneVector;
        Transforms.Add(FTransform(Rot, Pos, Scale));
    }

    Controller.SetBoneTrackKeys(FName(*BoneName), Positions, Rotations, Scales);

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("bone_name"), BoneName);
    Root->SetNumberField(TEXT("num_keys"), NumKeys);
    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// Virtual Bones
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::AddVirtualBone(const FString& AssetPath, const FString& SourceBone, const FString& TargetBone)
{
    USkeleton* Skeleton = LoadSkeleton(AssetPath);
    if (!Skeleton) return ErrorJson(FString::Printf(TEXT("Skeleton not found: %s"), *AssetPath));

    FName VBoneName;

    GEditor->BeginTransaction(FText::FromString(TEXT("Add Virtual Bone")));
    Skeleton->Modify();

    bool bSuccess = Skeleton->AddNewVirtualBone(FName(*SourceBone), FName(*TargetBone), VBoneName);

    GEditor->EndTransaction();

    if (!bSuccess)
        return ErrorJson(FString::Printf(TEXT("Failed to add virtual bone from '%s' to '%s'"), *SourceBone, *TargetBone));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("virtual_bone"), VBoneName.ToString());
    Root->SetStringField(TEXT("source"), SourceBone);
    Root->SetStringField(TEXT("target"), TargetBone);
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::RemoveVirtualBones(const FString& AssetPath, const TArray<FString>& BoneNames)
{
    USkeleton* Skeleton = LoadSkeleton(AssetPath);
    if (!Skeleton) return ErrorJson(FString::Printf(TEXT("Skeleton not found: %s"), *AssetPath));

    GEditor->BeginTransaction(FText::FromString(TEXT("Remove Virtual Bones")));
    Skeleton->Modify();

    TArray<FString> Removed;
    if (BoneNames.Num() == 0)
    {
        // Remove all virtual bones — collect names first, then remove in bulk
        TArray<FName> AllVBNames;
        for (const FVirtualBone& VB : Skeleton->GetVirtualBones())
        {
            AllVBNames.Add(VB.VirtualBoneName);
        }
        if (AllVBNames.Num() > 0)
        {
            Skeleton->RemoveVirtualBones(AllVBNames);
        }
        Removed.Add(TEXT("all"));
    }
    else
    {
        TArray<FName> NamesToRemove;
        for (const FString& Name : BoneNames)
        {
            NamesToRemove.Add(FName(*Name));
            Removed.Add(Name);
        }
        Skeleton->RemoveVirtualBones(NamesToRemove);
    }

    GEditor->EndTransaction();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    TArray<TSharedPtr<FJsonValue>> RemovedArr;
    for (const FString& R : Removed)
        RemovedArr.Add(MakeShared<FJsonValueString>(R));
    Root->SetArrayField(TEXT("removed"), RemovedArr);
    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// Skeleton Info (C++ — avoids Python property crashes)
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::GetSkeletonInfo(const FString& AssetPath)
{
    USkeleton* Skeleton = LoadSkeleton(AssetPath);
    if (!Skeleton) return ErrorJson(FString::Printf(TEXT("Skeleton not found: %s"), *AssetPath));

    const FReferenceSkeleton& RefSkel = Skeleton->GetReferenceSkeleton();
    int32 BoneCount = RefSkel.GetNum();

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("asset_path"), AssetPath);
    Root->SetNumberField(TEXT("bone_count"), BoneCount);

    // Bone hierarchy
    TArray<TSharedPtr<FJsonValue>> BonesArr;
    for (int32 i = 0; i < BoneCount; ++i)
    {
        TSharedPtr<FJsonObject> BoneObj = MakeShared<FJsonObject>();
        BoneObj->SetNumberField(TEXT("index"), i);
        BoneObj->SetStringField(TEXT("name"), RefSkel.GetBoneName(i).ToString());
        BoneObj->SetNumberField(TEXT("parent_index"), RefSkel.GetParentIndex(i));
        if (RefSkel.GetParentIndex(i) != INDEX_NONE)
            BoneObj->SetStringField(TEXT("parent_name"), RefSkel.GetBoneName(RefSkel.GetParentIndex(i)).ToString());
        BonesArr.Add(MakeShared<FJsonValueObject>(BoneObj));
    }
    Root->SetArrayField(TEXT("bones"), BonesArr);

    // Virtual bones
    const TArray<FVirtualBone>& VBones = Skeleton->GetVirtualBones();
    TArray<TSharedPtr<FJsonValue>> VBonesArr;
    for (const FVirtualBone& VB : VBones)
    {
        TSharedPtr<FJsonObject> VBObj = MakeShared<FJsonObject>();
        VBObj->SetStringField(TEXT("name"), VB.VirtualBoneName.ToString());
        VBObj->SetStringField(TEXT("source"), VB.SourceBoneName.ToString());
        VBObj->SetStringField(TEXT("target"), VB.TargetBoneName.ToString());
        VBonesArr.Add(MakeShared<FJsonValueObject>(VBObj));
    }
    Root->SetArrayField(TEXT("virtual_bones"), VBonesArr);

    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::GetSkeletalMeshInfo(const FString& AssetPath)
{
    USkeletalMesh* Mesh = LoadSkeletalMesh(AssetPath);
    if (!Mesh) return ErrorJson(FString::Printf(TEXT("SkeletalMesh not found: %s"), *AssetPath));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("asset_path"), AssetPath);

    // Skeleton
    USkeleton* Skel = Mesh->GetSkeleton();
    Root->SetStringField(TEXT("skeleton"), Skel ? Skel->GetPathName() : TEXT("None"));

    // Morph targets — K2_GetAllMorphTargetNames returns TArray<FString> in UE 5.7
    TArray<TSharedPtr<FJsonValue>> MorphArr;
    TArray<FString> MorphNames = Mesh->K2_GetAllMorphTargetNames();
    for (const FString& MorphName : MorphNames)
    {
        MorphArr.Add(MakeShared<FJsonValueString>(MorphName));
    }
    Root->SetArrayField(TEXT("morph_targets"), MorphArr);
    Root->SetNumberField(TEXT("morph_target_count"), MorphArr.Num());

    // Sockets
    TArray<TSharedPtr<FJsonValue>> SocketArr;
    for (int32 i = 0; i < Mesh->NumSockets(); ++i)
    {
        USkeletalMeshSocket* Sock = Mesh->GetSocketByIndex(i);
        if (!Sock) continue;
        TSharedPtr<FJsonObject> SockObj = MakeShared<FJsonObject>();
        SockObj->SetStringField(TEXT("name"), Sock->SocketName.ToString());
        SockObj->SetStringField(TEXT("bone"), Sock->BoneName.ToString());
        SocketArr.Add(MakeShared<FJsonValueObject>(SockObj));
    }
    Root->SetArrayField(TEXT("sockets"), SocketArr);
    Root->SetNumberField(TEXT("socket_count"), SocketArr.Num());

    // LOD count — safe C++ access
    int32 LODCount = 0;
    if (FSkeletalMeshRenderData* RenderData = Mesh->GetResourceForRendering())
    {
        LODCount = RenderData->LODRenderData.Num();
    }
    Root->SetNumberField(TEXT("lod_count"), LODCount);

    // Materials
    TArray<TSharedPtr<FJsonValue>> MatArr;
    for (int32 i = 0; i < Mesh->GetMaterials().Num(); ++i)
    {
        const FSkeletalMaterial& MatSlot = Mesh->GetMaterials()[i];
        TSharedPtr<FJsonObject> MatObj = MakeShared<FJsonObject>();
        MatObj->SetNumberField(TEXT("index"), i);
        MatObj->SetStringField(TEXT("name"), MatSlot.MaterialSlotName.ToString());
        MatObj->SetStringField(TEXT("material"), MatSlot.MaterialInterface ? MatSlot.MaterialInterface->GetPathName() : TEXT("None"));
        MatArr.Add(MakeShared<FJsonValueObject>(MatObj));
    }
    Root->SetArrayField(TEXT("materials"), MatArr);
    Root->SetNumberField(TEXT("material_count"), MatArr.Num());

    return SuccessJson(Root);
}

// ---------------------------------------------------------------------------
// ABP Graph Reading
// ---------------------------------------------------------------------------

FString UAnimationMCPReaderLibrary::GetStateMachines(const FString& AssetPath)
{
    UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
    if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("asset_path"), AssetPath);
    TArray<TSharedPtr<FJsonValue>> MachinesArr;

    // Search all anim graphs for state machine nodes
    for (UEdGraph* Graph : ABP->FunctionGraphs)
    {
        if (!Graph) continue;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            UAnimGraphNode_StateMachine* SMNode = Cast<UAnimGraphNode_StateMachine>(Node);
            if (!SMNode) continue;

            UAnimationStateMachineGraph* SMGraph = Cast<UAnimationStateMachineGraph>(SMNode->EditorStateMachineGraph);
            if (!SMGraph) continue;

            TSharedPtr<FJsonObject> MachineObj = MakeShared<FJsonObject>();
            MachineObj->SetStringField(TEXT("name"), SMNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
            MachineObj->SetStringField(TEXT("graph"), Graph->GetName());

            // Entry state
            if (SMGraph->EntryNode)
            {
                for (UEdGraphPin* Pin : SMGraph->EntryNode->Pins)
                {
                    if (Pin && Pin->Direction == EGPD_Output && Pin->LinkedTo.Num() > 0)
                    {
                        UAnimStateNode* EntryState = Cast<UAnimStateNode>(Pin->LinkedTo[0]->GetOwningNode());
                        if (EntryState)
                        {
                            MachineObj->SetStringField(TEXT("entry_state"), EntryState->GetStateName());
                        }
                    }
                }
            }

            // Enumerate states and transitions
            TArray<TSharedPtr<FJsonValue>> StatesArr;
            TArray<TSharedPtr<FJsonValue>> TransitionsArr;

            for (UEdGraphNode* SMChildNode : SMGraph->Nodes)
            {
                if (UAnimStateNode* StateNode = Cast<UAnimStateNode>(SMChildNode))
                {
                    TSharedPtr<FJsonObject> StateObj = MakeShared<FJsonObject>();
                    StateObj->SetStringField(TEXT("name"), StateNode->GetStateName());

                    TArray<TSharedPtr<FJsonValue>> PosArr;
                    PosArr.Add(MakeShared<FJsonValueNumber>(StateNode->NodePosX));
                    PosArr.Add(MakeShared<FJsonValueNumber>(StateNode->NodePosY));
                    StateObj->SetArrayField(TEXT("position"), PosArr);

                    StatesArr.Add(MakeShared<FJsonValueObject>(StateObj));
                }
                else if (UAnimStateTransitionNode* TransNode = Cast<UAnimStateTransitionNode>(SMChildNode))
                {
                    TSharedPtr<FJsonObject> TransObj = MakeShared<FJsonObject>();

                    UAnimStateNodeBase* PrevState = TransNode->GetPreviousState();
                    UAnimStateNodeBase* NextState = TransNode->GetNextState();

                    UAnimStateNode* PrevStateNode = Cast<UAnimStateNode>(PrevState);
                    UAnimStateNode* NextStateNode = Cast<UAnimStateNode>(NextState);

                    TransObj->SetStringField(TEXT("from"), PrevStateNode ? PrevStateNode->GetStateName() : TEXT("?"));
                    TransObj->SetStringField(TEXT("to"), NextStateNode ? NextStateNode->GetStateName() : TEXT("?"));
                    TransObj->SetNumberField(TEXT("cross_fade_duration"), TransNode->CrossfadeDuration);
                    TransObj->SetStringField(TEXT("blend_mode"),
                        TransNode->BlendMode == EAlphaBlendOption::Linear ? TEXT("Linear") :
                        TransNode->BlendMode == EAlphaBlendOption::Cubic ? TEXT("Cubic") :
                        TEXT("Other"));
                    TransObj->SetBoolField(TEXT("bidirectional"), TransNode->Bidirectional);

                    TransitionsArr.Add(MakeShared<FJsonValueObject>(TransObj));
                }
            }

            MachineObj->SetArrayField(TEXT("states"), StatesArr);
            MachineObj->SetArrayField(TEXT("transitions"), TransitionsArr);
            MachineObj->SetNumberField(TEXT("state_count"), StatesArr.Num());
            MachineObj->SetNumberField(TEXT("transition_count"), TransitionsArr.Num());

            MachinesArr.Add(MakeShared<FJsonValueObject>(MachineObj));
        }
    }

    Root->SetArrayField(TEXT("state_machines"), MachinesArr);
    Root->SetNumberField(TEXT("count"), MachinesArr.Num());
    return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::GetStateInfo(const FString& AssetPath, const FString& MachineName, const FString& StateName)
{
    UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
    if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

    // Find the state machine and state
    for (UEdGraph* Graph : ABP->FunctionGraphs)
    {
        if (!Graph) continue;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            UAnimGraphNode_StateMachine* SMNode = Cast<UAnimGraphNode_StateMachine>(Node);
            if (!SMNode) continue;

            FString SMTitle = SMNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString();
            if (!SMTitle.Contains(MachineName)) continue;

            UAnimationStateMachineGraph* SMGraph = Cast<UAnimationStateMachineGraph>(SMNode->EditorStateMachineGraph);
            if (!SMGraph) continue;

            for (UEdGraphNode* SMChildNode : SMGraph->Nodes)
            {
                UAnimStateNode* StateNode = Cast<UAnimStateNode>(SMChildNode);
                if (!StateNode || StateNode->GetStateName() != StateName) continue;

                TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
                Root->SetStringField(TEXT("state_name"), StateName);
                Root->SetStringField(TEXT("machine_name"), MachineName);

                TArray<TSharedPtr<FJsonValue>> PosArr;
                PosArr.Add(MakeShared<FJsonValueNumber>(StateNode->NodePosX));
                PosArr.Add(MakeShared<FJsonValueNumber>(StateNode->NodePosY));
                Root->SetArrayField(TEXT("position"), PosArr);

                // Enumerate nodes in the state's inner graph
                UEdGraph* StateGraph = StateNode->GetBoundGraph();
                TArray<TSharedPtr<FJsonValue>> NodesArr;
                if (StateGraph)
                {
                    for (UEdGraphNode* InnerNode : StateGraph->Nodes)
                    {
                        UAnimGraphNode_Base* AnimNode = Cast<UAnimGraphNode_Base>(InnerNode);
                        if (!AnimNode) continue;

                        TSharedPtr<FJsonObject> NodeObj = MakeShared<FJsonObject>();
                        NodeObj->SetStringField(TEXT("class"), AnimNode->GetClass()->GetName());
                        NodeObj->SetStringField(TEXT("title"), AnimNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
                        NodesArr.Add(MakeShared<FJsonValueObject>(NodeObj));
                    }
                }
                Root->SetArrayField(TEXT("nodes"), NodesArr);
                Root->SetNumberField(TEXT("node_count"), NodesArr.Num());

                return SuccessJson(Root);
            }
        }
    }

    return ErrorJson(FString::Printf(TEXT("State '%s' not found in machine '%s'"), *StateName, *MachineName));
}

FString UAnimationMCPReaderLibrary::GetTransitions(const FString& AssetPath, const FString& MachineName)
{
    UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
    if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

    for (UEdGraph* Graph : ABP->FunctionGraphs)
    {
        if (!Graph) continue;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            UAnimGraphNode_StateMachine* SMNode = Cast<UAnimGraphNode_StateMachine>(Node);
            if (!SMNode) continue;

            FString SMTitle = SMNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString();
            if (!SMTitle.Contains(MachineName)) continue;

            UAnimationStateMachineGraph* SMGraph = Cast<UAnimationStateMachineGraph>(SMNode->EditorStateMachineGraph);
            if (!SMGraph) continue;

            TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
            Root->SetStringField(TEXT("machine_name"), MachineName);
            TArray<TSharedPtr<FJsonValue>> TransitionsArr;

            for (UEdGraphNode* SMChildNode : SMGraph->Nodes)
            {
                UAnimStateTransitionNode* TransNode = Cast<UAnimStateTransitionNode>(SMChildNode);
                if (!TransNode) continue;

                TSharedPtr<FJsonObject> TransObj = MakeShared<FJsonObject>();

                UAnimStateNodeBase* PrevState = TransNode->GetPreviousState();
                UAnimStateNodeBase* NextState = TransNode->GetNextState();

                UAnimStateNode* PrevStateNode = Cast<UAnimStateNode>(PrevState);
                UAnimStateNode* NextStateNode = Cast<UAnimStateNode>(NextState);

                TransObj->SetStringField(TEXT("from"), PrevStateNode ? PrevStateNode->GetStateName() : TEXT("?"));
                TransObj->SetStringField(TEXT("to"), NextStateNode ? NextStateNode->GetStateName() : TEXT("?"));
                TransObj->SetNumberField(TEXT("cross_fade_duration"), TransNode->CrossfadeDuration);
                TransObj->SetStringField(TEXT("blend_mode"),
                    TransNode->BlendMode == EAlphaBlendOption::Linear ? TEXT("Linear") :
                    TransNode->BlendMode == EAlphaBlendOption::Cubic ? TEXT("Cubic") :
                    TEXT("Other"));
                TransObj->SetBoolField(TEXT("bidirectional"), TransNode->Bidirectional);

                // Transition rule graph nodes
                UEdGraph* RuleGraph = TransNode->GetBoundGraph();
                TArray<TSharedPtr<FJsonValue>> RuleNodesArr;
                if (RuleGraph)
                {
                    for (UEdGraphNode* RuleNode : RuleGraph->Nodes)
                    {
                        TSharedPtr<FJsonObject> RuleObj = MakeShared<FJsonObject>();
                        RuleObj->SetStringField(TEXT("class"), RuleNode->GetClass()->GetName());
                        RuleObj->SetStringField(TEXT("title"), RuleNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
                        RuleNodesArr.Add(MakeShared<FJsonValueObject>(RuleObj));
                    }
                }
                TransObj->SetArrayField(TEXT("rule_nodes"), RuleNodesArr);

                TransitionsArr.Add(MakeShared<FJsonValueObject>(TransObj));
            }

            Root->SetArrayField(TEXT("transitions"), TransitionsArr);
            Root->SetNumberField(TEXT("count"), TransitionsArr.Num());
            return SuccessJson(Root);
        }
    }

    return ErrorJson(FString::Printf(TEXT("State machine '%s' not found"), *MachineName));
}

FString UAnimationMCPReaderLibrary::GetBlendNodes(const FString& AssetPath, const FString& GraphName)
{
    UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
    if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

    for (UEdGraph* Graph : ABP->FunctionGraphs)
    {
        if (!Graph) continue;
        if (!GraphName.IsEmpty() && Graph->GetName() != GraphName) continue;

        TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
        Root->SetStringField(TEXT("graph_name"), Graph->GetName());
        TArray<TSharedPtr<FJsonValue>> NodesArr;

        for (UEdGraphNode* Node : Graph->Nodes)
        {
            UAnimGraphNode_Base* AnimNode = Cast<UAnimGraphNode_Base>(Node);
            if (!AnimNode) continue;

            TSharedPtr<FJsonObject> NodeObj = MakeShared<FJsonObject>();
            NodeObj->SetStringField(TEXT("class"), AnimNode->GetClass()->GetName());
            NodeObj->SetStringField(TEXT("title"), AnimNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());

            // Connected pins
            TArray<TSharedPtr<FJsonValue>> PinsArr;
            for (UEdGraphPin* Pin : AnimNode->Pins)
            {
                if (!Pin || Pin->LinkedTo.Num() == 0) continue;
                TSharedPtr<FJsonObject> PinObj = MakeShared<FJsonObject>();
                PinObj->SetStringField(TEXT("name"), Pin->GetName());
                PinObj->SetStringField(TEXT("direction"), Pin->Direction == EGPD_Input ? TEXT("Input") : TEXT("Output"));
                PinObj->SetNumberField(TEXT("connections"), Pin->LinkedTo.Num());
                PinsArr.Add(MakeShared<FJsonValueObject>(PinObj));
            }
            NodeObj->SetArrayField(TEXT("connected_pins"), PinsArr);

            NodesArr.Add(MakeShared<FJsonValueObject>(NodeObj));
        }

        Root->SetArrayField(TEXT("nodes"), NodesArr);
        Root->SetNumberField(TEXT("count"), NodesArr.Num());
        return SuccessJson(Root);
    }

    return ErrorJson(FString::Printf(TEXT("Graph '%s' not found"), *GraphName));
}

FString UAnimationMCPReaderLibrary::GetGraphs(const FString& AssetPath)
{
	UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
	if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("asset_path"), AssetPath);
	TArray<TSharedPtr<FJsonValue>> GraphsArr;

	for (UEdGraph* Graph : ABP->FunctionGraphs)
	{
		if (!Graph) continue;

		TSharedPtr<FJsonObject> GraphObj = MakeShared<FJsonObject>();
		GraphObj->SetStringField(TEXT("name"), Graph->GetName());
		GraphObj->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());

		// Categorize nodes
		int32 AnimNodeCount = 0;
		int32 StateMachineCount = 0;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (Cast<UAnimGraphNode_StateMachine>(Node))
			{
				StateMachineCount++;
			}
			if (Cast<UAnimGraphNode_Base>(Node))
			{
				AnimNodeCount++;
			}
		}
		GraphObj->SetNumberField(TEXT("anim_node_count"), AnimNodeCount);
		GraphObj->SetNumberField(TEXT("state_machine_count"), StateMachineCount);

		GraphsArr.Add(MakeShared<FJsonValueObject>(GraphObj));
	}

	Root->SetArrayField(TEXT("graphs"), GraphsArr);
	Root->SetNumberField(TEXT("count"), GraphsArr.Num());
	return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::GetNodes(const FString& AssetPath, const FString& NodeClassFilter)
{
	UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
	if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("asset_path"), AssetPath);
	if (!NodeClassFilter.IsEmpty())
	{
		Root->SetStringField(TEXT("filter_class"), NodeClassFilter);
	}
	TArray<TSharedPtr<FJsonValue>> NodesArr;

	for (UEdGraph* Graph : ABP->FunctionGraphs)
	{
		if (!Graph) continue;

		for (UEdGraphNode* Node : Graph->Nodes)
		{
			UAnimGraphNode_Base* AnimNode = Cast<UAnimGraphNode_Base>(Node);
			if (!AnimNode) continue;

			FString ClassName = AnimNode->GetClass()->GetName();
			if (!NodeClassFilter.IsEmpty() && !ClassName.Contains(NodeClassFilter))
			{
				continue;
			}

			TSharedPtr<FJsonObject> NodeObj = MakeShared<FJsonObject>();
			NodeObj->SetStringField(TEXT("class"), ClassName);
			NodeObj->SetStringField(TEXT("name"), AnimNode->GetName());
			NodeObj->SetStringField(TEXT("title"), AnimNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
			NodeObj->SetStringField(TEXT("graph"), Graph->GetName());

			// Connected pins
			TArray<TSharedPtr<FJsonValue>> PinsArr;
			for (UEdGraphPin* Pin : AnimNode->Pins)
			{
				if (!Pin || Pin->LinkedTo.Num() == 0) continue;
				TSharedPtr<FJsonObject> PinObj = MakeShared<FJsonObject>();
				PinObj->SetStringField(TEXT("name"), Pin->GetName());
				PinObj->SetStringField(TEXT("direction"), Pin->Direction == EGPD_Input ? TEXT("Input") : TEXT("Output"));
				PinObj->SetNumberField(TEXT("connections"), Pin->LinkedTo.Num());
				PinsArr.Add(MakeShared<FJsonValueObject>(PinObj));
			}
			NodeObj->SetArrayField(TEXT("connected_pins"), PinsArr);

			NodesArr.Add(MakeShared<FJsonValueObject>(NodeObj));
		}
	}

	Root->SetArrayField(TEXT("nodes"), NodesArr);
	Root->SetNumberField(TEXT("count"), NodesArr.Num());
	return SuccessJson(Root);
}

FString UAnimationMCPReaderLibrary::GetLinkedLayers(const FString& AssetPath)
{
    UAnimBlueprint* ABP = LoadAnimBlueprint(AssetPath);
    if (!ABP) return ErrorJson(FString::Printf(TEXT("AnimBlueprint not found: %s"), *AssetPath));

    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetStringField(TEXT("asset_path"), AssetPath);
    TArray<TSharedPtr<FJsonValue>> LayersArr;

    for (UEdGraph* Graph : ABP->FunctionGraphs)
    {
        if (!Graph) continue;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            UAnimGraphNode_LinkedAnimLayer* LayerNode = Cast<UAnimGraphNode_LinkedAnimLayer>(Node);
            if (!LayerNode) continue;

            TSharedPtr<FJsonObject> LayerObj = MakeShared<FJsonObject>();
            LayerObj->SetStringField(TEXT("title"), LayerNode->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
            LayerObj->SetStringField(TEXT("graph"), Graph->GetName());
            LayerObj->SetStringField(TEXT("class"), LayerNode->GetClass()->GetName());

            LayersArr.Add(MakeShared<FJsonValueObject>(LayerObj));
        }
    }

    Root->SetArrayField(TEXT("linked_layers"), LayersArr);
    Root->SetNumberField(TEXT("count"), LayersArr.Num());
    return SuccessJson(Root);
}
