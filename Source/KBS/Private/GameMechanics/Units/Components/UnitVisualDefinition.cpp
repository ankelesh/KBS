#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"

EDataValidationResult UUnitVisualDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	const bool bCropInside = PortraitCenter.X - PortraitRadius >= 0.0 && PortraitCenter.X + PortraitRadius <= 1.0
		&& PortraitCenter.Y - PortraitRadius >= 0.0 && PortraitCenter.Y + PortraitRadius <= 1.0;
	if (!bCropInside)
	{
		Context.AddError(FText::Format(
			NSLOCTEXT("UnitVisualValidation", "PortraitCropOutside",
				"'{0}': portrait crop circle (center + radius) must lie inside the 0..1 texture space."),
			FText::FromString(GetName())));
		Result = EDataValidationResult::Invalid;
	}

	const FText AssetName = FText::FromString(GetName());
	auto AddError = [&Context, &Result](const FText& Error)
	{
		Context.AddError(Error);
		Result = EDataValidationResult::Invalid;
	};

	TMap<FName, const FUnitRigSlot*> SlotsById;
	for (const FUnitRigSlot& Slot : Rigs)
	{
		const FText RigId = FText::FromName(Slot.RigId);
		if (Slot.RigId.IsNone())
		{
			AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "RigIdNone", "'{0}': every rig slot needs a RigId."), AssetName));
			continue;
		}
		if (SlotsById.Contains(Slot.RigId))
		{
			AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "RigIdDuplicate", "'{0}': RigId '{1}' is used by more than one slot."), AssetName, RigId));
		}
		if (!Slot.Rig)
		{
			AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "RigNotSet", "'{0}': slot '{1}' has no Rig."), AssetName, RigId));
		}
		SlotsById.Add(Slot.RigId, &Slot);
	}

	constexpr int32 MaxRigDepth = 2;
	for (const FUnitRigSlot& Slot : Rigs)
	{
		int32 Depth = 0;
		FName ParentId = Slot.ParentRigId;
		while (!ParentId.IsNone() && Depth <= Rigs.Num())
		{
			const FUnitRigSlot* const* Parent = SlotsById.Find(ParentId);
			if (!Parent)
			{
				AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "ParentMissing", "'{0}': slot '{1}' refers to missing parent rig '{2}'."),
					AssetName, FText::FromName(Slot.RigId), FText::FromName(ParentId)));
				break;
			}
			++Depth;
			ParentId = (*Parent)->ParentRigId;
		}
		if (Depth > Rigs.Num())
		{
			AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "ParentCycle", "'{0}': slot '{1}' is part of a parent cycle."), AssetName, FText::FromName(Slot.RigId)));
		}
		else if (Depth > MaxRigDepth)
		{
			AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "TooDeep", "'{0}': slot '{1}' is nested deeper than {2} levels."),
				AssetName, FText::FromName(Slot.RigId), MaxRigDepth));
		}
	}

	if (!SlotsById.Contains(AnchorRigId))
	{
		AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "AnchorMissing", "'{0}': AnchorRigId '{1}' does not name a rig slot."),
			AssetName, FText::FromName(AnchorRigId)));
	}

	// Rigs' reactions are merged by union (UnitCue::Merge, the runtime rule): two rigs requiring
	// different members of one exclusive group (Visual.Held.Bow vs Visual.Held.Sabre) could never be satisfied together.
	// Every declared cue is checked: a deeper cue tag resolves per rig like its nearest declared ancestor.
	TArray<const UUnitRigDefinition*> RigDefs;
	FGameplayTagContainer DeclaredCues;
	for (const FUnitRigSlot& Slot : Rigs)
	{
		if (!Slot.Rig)
		{
			continue;
		}
		RigDefs.Add(Slot.Rig);
		for (const FUnitCueReaction& Reaction : Slot.Rig->CueReactions)
		{
			DeclaredCues.AddTag(Reaction.Cue);
		}
	}
	for (const FGameplayTag& Cue : DeclaredCues)
	{
		const FGameplayTagContainer Requires = UnitCue::Merge(RigDefs, Cue).Requires;
		for (const FGameplayTag& Tag : Requires)
		{
			const FGameplayTag Group = Tag.RequestDirectParent();
			for (const FGameplayTag& Other : Requires)
			{
				if (Other != Tag && Group.IsValid() && Other.MatchesTag(Group))
				{
					AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "ReactionConflict",
						"'{0}': cue '{1}' requires both '{2}' and '{3}' across rigs, which exclude each other."),
						AssetName, FText::FromName(Cue.GetTagName()), FText::FromName(Tag.GetTagName()), FText::FromName(Other.GetTagName())));
				}
			}
		}
	}

	// Rigs match transition montages by exact tag, so one state must map to the same tag in every rig that defines it
	TMap<FGameplayTag, FGameplayTag> TransitionByState;
	for (const UUnitRigDefinition* RigDef : RigDefs)
	{
		for (const TPair<FGameplayTag, FGameplayTag>& Transition : RigDef->StateTransitions)
		{
			const FGameplayTag& Existing = TransitionByState.FindOrAdd(Transition.Key, Transition.Value);
			if (Existing != Transition.Value)
			{
				AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "TransitionConflict",
					"'{0}': rigs map state '{1}' to different transition tags ('{2}' and '{3}')."),
					AssetName, FText::FromName(Transition.Key.GetTagName()), FText::FromName(Existing.GetTagName()), FText::FromName(Transition.Value.GetTagName())));
			}
		}
	}

	// The anchor's montage drives every cue; without one the action waits on nothing and other rigs only react
	if (const FUnitRigSlot* AnchorSlot = SlotsById.FindRef(AnchorRigId); AnchorSlot && AnchorSlot->Rig)
	{
		const UUnitAnimationSet* AnchorSet = AnchorSlot->Rig->AnimationSet;
		for (const FUnitRigSlot& Slot : Rigs)
		{
			if (!Slot.Rig)
			{
				continue;
			}
			for (const FUnitCueReaction& Reaction : Slot.Rig->CueReactions)
			{
				bool bAnchorCovers = false;
				for (FGameplayTag Current = Reaction.Cue; AnchorSet && Current.IsValid() && !bAnchorCovers; Current = Current.RequestDirectParent())
				{
					bAnchorCovers = AnchorSet->Montages.Contains(Current);
				}
				if (bAnchorCovers)
				{
					continue;
				}
				const FText Message = FText::Format(NSLOCTEXT("UnitVisualValidation", "CueNoAnchorMontage",
					"'{0}': anchor animation set has no montage for cue '{1}' (or a parent tag), so the anchor cannot drive it."),
					AssetName, FText::FromName(Reaction.Cue.GetTagName()));
				if (Reaction.Requires.IsEmpty())
				{
					Context.AddWarning(Message);
				}
				else
				{
					Context.AddError(Message);
					Result = EDataValidationResult::Invalid;
				}
			}
		}
	}

	// Default state is applied as is, so exclusive siblings (Visual.<Group>.*) in it would show both
	for (const FGameplayTag& Tag : DefaultVisualTags)
	{
		const FGameplayTag Group = Tag.RequestDirectParent();
		for (const FGameplayTag& Other : DefaultVisualTags)
		{
			if (Other != Tag && Group.IsValid() && Other.RequestDirectParent() == Group)
			{
				AddError(FText::Format(NSLOCTEXT("UnitVisualValidation", "DefaultTagConflict",
					"'{0}': default visual tags '{1}' and '{2}' exclude each other."),
					AssetName, FText::FromName(Tag.GetTagName()), FText::FromName(Other.GetTagName())));
			}
		}
	}

	FGameplayTagContainer StateTags;
	for (const FUnitRigSlot& Slot : Rigs)
	{
		if (!Slot.Rig)
		{
			continue;
		}
		for (const FUnitMeshDescriptor& Descriptor : Slot.Rig->Meshes)
		{
			StateTags.AppendTags(Descriptor.VisibleWhen);
		}
		for (const FUnitCueReaction& Reaction : Slot.Rig->CueReactions)
		{
			StateTags.AppendTags(Reaction.Requires);
			StateTags.AppendTags(Reaction.Result.Add);
		}
	}
	for (const FGameplayTag& Tag : DefaultVisualTags)
	{
		if (!StateTags.HasTagExact(Tag))
		{
			Context.AddWarning(FText::Format(NSLOCTEXT("UnitVisualValidation", "DefaultTagUnused", "'{0}': default visual tag '{1}' is not used by any rig mesh or reaction."),
				AssetName, FText::FromName(Tag.GetTagName())));
		}
	}
	return Result;
}
