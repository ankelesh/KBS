#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"

FUnitCueReaction UnitCue::Merge(TConstArrayView<const UUnitRigDefinition*> RigDefs, FGameplayTag Cue)
{
	FUnitCueReaction Merged;
	Merged.Cue = Cue;
	for (const UUnitRigDefinition* Rig : RigDefs)
	{
		for (FGameplayTag Level = Cue; Level.IsValid(); Level = Level.RequestDirectParent())
		{
			bool bFound = false;
			for (const FUnitCueReaction& Reaction : Rig->CueReactions)
			{
				if (Reaction.Cue != Level)
				{
					continue;
				}
				bFound = true;
				Merged.Requires.AppendTags(Reaction.Requires);
				Merged.Result.Add.AppendTags(Reaction.Result.Add);
				Merged.Result.Remove.AppendTags(Reaction.Result.Remove);
			}
			if (bFound)
			{
				break;
			}
		}
	}
	return Merged;
}
