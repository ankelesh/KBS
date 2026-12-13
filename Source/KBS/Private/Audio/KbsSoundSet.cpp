#include "Audio/KbsSoundSet.h"
#include "Sound/SoundBase.h"

namespace
{
	void AddMissing(FKbsSoundMap& Into, const TMap<FGameplayTag, TObjectPtr<USoundBase>>& From)
	{
		for (const TPair<FGameplayTag, TObjectPtr<USoundBase>>& Entry : From)
		{
			// An empty entry must not hide a later set's sound.
			if (Entry.Value && !Into.Sounds.Contains(Entry.Key))
			{
				Into.Sounds.Add(Entry.Key, Entry.Value);
			}
		}
	}
}

FKbsSoundMap KbsAudio::Merge(const UKbsSoundSet& Set)
{
	FKbsSoundMap Merged;
	AddMissing(Merged, Set.Sounds);
	for (const UKbsSoundSegment* Segment : Set.Segments)
	{
		checkf(Segment, TEXT("%s has an empty segment slot"), *Set.GetName());
		AddMissing(Merged, Segment->Sounds);
	}
	return Merged;
}

USoundBase* KbsAudio::Resolve(TConstArrayView<const FKbsSoundMap*> Chain, FGameplayTag Tag)
{
	for (; Tag.IsValid(); Tag = Tag.RequestDirectParent())
	{
		for (const FKbsSoundMap* Map : Chain)
		{
			if (const TObjectPtr<USoundBase>* Sound = Map->Sounds.Find(Tag))
			{
				return *Sound;
			}
		}
	}
	return nullptr;
}
