#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"
#include "GameMechanics/Units/Components/UnitAnimInstance.h"
#include "GameplayTypes/Tags/Visual/UnitVisualTags.h"
#include "Engine/SkeletalMesh.h"

#define LOCTEXT_NAMESPACE "UnitRigValidation"

EDataValidationResult UUnitRigDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	const FText AssetName = FText::FromString(GetName());
	auto AddError = [&Context, &Result](const FText& Error)
	{
		Context.AddError(Error);
		Result = EDataValidationResult::Invalid;
	};

	int32 PrimaryCount = 0;
	// Followers are compared with the primary mesh's skeleton, whatever their order in Meshes
	const USkeleton* PrimarySkeleton = nullptr;
	for (const FUnitMeshDescriptor& Descriptor : Meshes)
	{
		if (Descriptor.bIsPrimaryMesh && Descriptor.MeshType == EUnitMeshType::Skeletal)
		{
			const USkeletalMesh* PrimaryMesh = Descriptor.SkeletalMesh.LoadSynchronous();
			PrimarySkeleton = PrimaryMesh ? PrimaryMesh->GetSkeleton() : nullptr;
			break;
		}
	}
	for (int32 Index = 0; Index < Meshes.Num(); ++Index)
	{
		const FUnitMeshDescriptor& Descriptor = Meshes[Index];
		const bool bSkeletal = Descriptor.MeshType == EUnitMeshType::Skeletal;
		const bool bMeshSet = bSkeletal ? !Descriptor.SkeletalMesh.IsNull() : !Descriptor.StaticMesh.IsNull();
		if (!bMeshSet)
		{
			AddError(FText::Format(LOCTEXT("MeshNotSet", "'{0}': mesh {1} has no asset set."), AssetName, Index));
			continue;
		}
		if (Descriptor.bIsPrimaryMesh)
		{
			++PrimaryCount;
			if (!Descriptor.VisibleWhen.IsEmpty())
			{
				AddError(FText::Format(LOCTEXT("PrimaryConditional", "'{0}': primary mesh {1} must always be visible (VisibleWhen is set)."), AssetName, Index));
			}
			if (!bSkeletal)
			{
				AddError(FText::Format(LOCTEXT("PrimaryNotSkeletal", "'{0}': primary mesh {1} must be a skeletal mesh."), AssetName, Index));
			}
		}
		if (!bSkeletal)
		{
			continue;
		}
		const USkeletalMesh* Mesh = Descriptor.SkeletalMesh.LoadSynchronous();
		const USkeleton* Skeleton = Mesh ? Mesh->GetSkeleton() : nullptr;
		if (PrimarySkeleton && Skeleton != PrimarySkeleton)
		{
			// Leader pose maps bones by name, so a foreign-skeleton follower can still work (e.g. a borrowed cloak)
			Context.AddWarning(FText::Format(LOCTEXT("SkeletonMismatch",
				"'{0}': skeletal mesh {1} uses a different skeleton; it follows the primary by bone name only."), AssetName, Index));
		}
	}
	if (PrimaryCount != 1)
	{
		AddError(FText::Format(LOCTEXT("PrimaryCount", "'{0}': exactly one primary skeletal mesh is required (found {1})."), AssetName, PrimaryCount));
	}
	if (!AnimationClass)
	{
		AddError(FText::Format(LOCTEXT("NoAnimClass", "'{0}': AnimationClass is not set."), AssetName));
	}

	FGameplayTagContainer MeshStateTags;
	for (const FUnitMeshDescriptor& Descriptor : Meshes)
	{
		MeshStateTags.AppendTags(Descriptor.VisibleWhen);
	}
	for (int32 Index = 0; Index < CueReactions.Num(); ++Index)
	{
		const FUnitCueReaction& Reaction = CueReactions[Index];
		if (!Reaction.Cue.IsValid())
		{
			AddError(FText::Format(LOCTEXT("ReactionNoCue", "'{0}': cue reaction {1} has no cue tag."), AssetName, Index));
		}
		// Only attack cues run through the cue pipeline; hit, death and flourish montages play ungated
		for (const FGameplayTag& Ungated : {TAG_ANIM_HIT_REACTION.GetTag(), TAG_ANIM_DEATH.GetTag(), TAG_ANIM_FLOURISH.GetTag()})
		{
			if (Reaction.Cue.MatchesTag(Ungated))
			{
				AddError(FText::Format(LOCTEXT("ReactionUngatedCue",
					"'{0}': cue reaction {1} on '{2}' would be ignored: reactions apply to attack cues only."),
					AssetName, Index, FText::FromName(Reaction.Cue.GetTagName())));
			}
		}
		if (Reaction.Requires.IsEmpty() && Reaction.Result.Add.IsEmpty() && Reaction.Result.Remove.IsEmpty())
		{
			Context.AddWarning(FText::Format(LOCTEXT("ReactionEmpty", "'{0}': cue reaction {1} requires and changes nothing."), AssetName, Index));
		}
		// Sibling states (Held.Bow vs Held.Sabre) are derived from the tag's parent group, which must sit under Visual
		FGameplayTagContainer Grouped = Reaction.Requires;
		Grouped.AppendTags(Reaction.Result.Add);
		for (const FGameplayTag& Tag : Grouped)
		{
			const FGameplayTag Group = Tag.RequestDirectParent();
			if (!Group.IsValid() || !Group.RequestDirectParent().IsValid())
			{
				AddError(FText::Format(LOCTEXT("ReactionTagNesting",
					"'{0}': cue reaction {1} uses state tag '{2}', which must be nested as Visual.<Group>.<State>."),
					AssetName, Index, FText::FromName(Tag.GetTagName())));
			}
		}
		FGameplayTagContainer Touched = Reaction.Result.Add;
		Touched.AppendTags(Reaction.Result.Remove);
		Touched.AppendTags(Reaction.Requires);
		for (const FGameplayTag& Tag : Touched)
		{
			if (!MeshStateTags.HasTagExact(Tag))
			{
				// A state tag may legitimately drive another rig's mesh or a transition montage
				Context.AddWarning(FText::Format(LOCTEXT("ReactionTagUnused",
					"'{0}': cue reaction {1} uses tag '{2}' that no mesh of this rig shows on."), AssetName, Index, FText::FromName(Tag.GetTagName())));
			}
		}
	}
	for (const TPair<FGameplayTag, FGameplayTag>& Transition : StateTransitions)
	{
		if (!Transition.Value.IsValid() || (AnimationSet && !AnimationSet->Montages.Contains(Transition.Value)))
		{
			Context.AddWarning(FText::Format(LOCTEXT("TransitionNoMontage",
				"'{0}': state '{1}' transition '{2}' has no montage in this rig's animation set."),
				AssetName, FText::FromName(Transition.Key.GetTagName()), FText::FromName(Transition.Value.GetTagName())));
		}
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
