#include "KbsAudioDataValidator.h"
#include "Audio/KbsSoundSet.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "UObject/UObjectHash.h"
#include "UObject/UObjectGlobals.h"

#define LOCTEXT_NAMESPACE "KbsAudioDataValidator"

namespace
{
	const TCHAR* GameRoot = TEXT("/Game/_KBS/");
	const TCHAR* AudioRoot = TEXT("/Game/_KBS/Audio/");
	const TCHAR* TemplateRoot = TEXT("/Game/_KBS/Audio/Templates/");
	const TCHAR* UIRoot = TEXT("/Game/_KBS/Audio/UI/");
	const TCHAR* ImportedSourceRoots[] = {
		TEXT("/Game/_KBS/UI/"), TEXT("/Game/Environment/Tactical/"), TEXT("/Game/Characters/Units/"),
		TEXT("/Game/Characters/Shared/"), TEXT("/Game/Fab/")};

	// Folders whose sounds are played at a location in the world.
	const TCHAR* WorldRoots[] = {TEXT("/Game/_KBS/Audio/Combat/"), TEXT("/Game/_KBS/Audio/Units/")};
	const TCHAR* StreamedRoots[] = {TEXT("/Game/_KBS/Audio/Music/"), TEXT("/Game/_KBS/Audio/Ambience/")};

	bool IsUnderAny(const FString& PackageName, TConstArrayView<const TCHAR*> Roots)
	{
		return Roots.ContainsByPredicate([&PackageName](const TCHAR* Root) { return PackageName.StartsWith(Root); });
	}
}

bool UKbsAudioDataValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject,
                                                             FDataValidationContext& InContext) const
{
	return InObject && InAssetData.PackageName.ToString().StartsWith(GameRoot);
}

EDataValidationResult UKbsAudioDataValidator::ValidateLoadedAsset_Implementation(
	const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	Current = InAsset;
	const FString PackageName = InAssetData.PackageName.ToString();

	if (const USoundBase* Sound = Cast<USoundBase>(InAsset))
	{
		if (PackageName.StartsWith(AudioRoot) && !PackageName.StartsWith(TemplateRoot))
		{
			ValidateWrapper(PackageName, *Sound);
		}
	}
	if (const UKbsSoundSet* Set = Cast<UKbsSoundSet>(InAsset))
	{
		ValidateSegments(*Set);
	}
	ValidateSoundReferences(*InAsset);

	Current = nullptr;
	if (GetValidationResult() != EDataValidationResult::Invalid)
	{
		AssetPasses(InAsset);
	}
	return GetValidationResult();
}

void UKbsAudioDataValidator::ValidateWrapper(const FString& PackageName, const USoundBase& Sound)
{
	// The engine's default class counts as no class: it routes to no channel.
	const USoundClass* SoundClass = Sound.GetSoundClass();
	const bool bOwnClass = SoundClass && SoundClass->GetPackage()->GetName().StartsWith(AudioRoot);
	if (!bOwnClass)
	{
		AssetFails(Current, LOCTEXT("NoSoundClass", "Sound wrapper has no sound class from /Game/_KBS/Audio/"));
	}
	if (!Sound.bOverrideConcurrency && Sound.ConcurrencySet.IsEmpty())
	{
		AssetFails(Current, LOCTEXT("NoConcurrency", "Sound wrapper has no concurrency"));
	}
	if (IsUnderAny(PackageName, WorldRoots) && !Sound.GetAttenuationSettingsToApply())
	{
		AssetFails(Current, LOCTEXT("NoAttenuation", "World sound wrapper has no attenuation"));
	}
	if (PackageName.StartsWith(UIRoot) && !(bOwnClass && SoundClass->Properties.bIsUISound))
	{
		AssetFails(Current, LOCTEXT("NotUIClass", "Sound under Audio/UI/ is not in the UI sound class"));
	}
}

void UKbsAudioDataValidator::ValidateStreaming(const USoundWave& Wave)
{
	if (!Wave.IsStreaming(nullptr))
	{
		AssetFails(Current, FText::Format(
			           LOCTEXT("NotStreaming", "Music or ambience wave is not streaming: {0}"),
			           FText::FromString(Wave.GetPathName())));
	}
}

void UKbsAudioDataValidator::ValidateSoundReferences(const UObject& Asset)
{
	// Read from the loaded objects: the asset registry may not have caught up with an unsaved edit.
	TArray<UObject*> Objects;
	GetObjectsWithPackage(Asset.GetPackage(), Objects);

	TArray<UObject*> References;
	FReferenceFinder Finder(References, nullptr, false, true, false);
	for (UObject* Object : Objects)
	{
		Finder.FindReferences(Object);
	}

	TSet<const USoundBase*> Reported;
	const FString AssetPackage = Asset.GetPackage()->GetName();
	const bool bIsWrapper = Cast<USoundBase>(&Asset) && AssetPackage.StartsWith(AudioRoot);
	const bool bIsStreamedWrapper = bIsWrapper && IsUnderAny(AssetPackage, StreamedRoots);
	for (const UObject* Reference : References)
	{
		const USoundBase* Sound = Cast<USoundBase>(Reference);
		if (!Sound || Reported.Contains(Sound) || Sound->GetPackage()->GetName().StartsWith(AudioRoot))
		{
			continue;
		}
		if (const USoundWave* Wave = Cast<USoundWave>(Sound);
			Wave && bIsWrapper && IsUnderAny(Sound->GetPackage()->GetName(), ImportedSourceRoots))
		{
			Reported.Add(Sound);
			if (bIsStreamedWrapper)
			{
				ValidateStreaming(*Wave);
			}
			continue;
		}
		Reported.Add(Sound);
		AssetFails(Current, FText::Format(
			           LOCTEXT("ForeignSound", "References a sound outside /Game/_KBS/Audio/: {0}"),
			           FText::FromString(Sound->GetPathName())));
	}
}

void UKbsAudioDataValidator::ValidateSegments(const UKbsSoundSet& Set)
{
	TMap<FGameplayTag, const UKbsSoundSegment*> Owners;
	for (const UKbsSoundSegment* Segment : Set.Segments)
	{
		if (!Segment)
		{
			AssetFails(Current, LOCTEXT("EmptySegment", "Sound set has an empty segment slot"));
			continue;
		}
		for (const TPair<FGameplayTag, TObjectPtr<USoundBase>>& Entry : Segment->Sounds)
		{
			if (!Entry.Value)
			{
				continue;
			}
			if (const UKbsSoundSegment* const* First = Owners.Find(Entry.Key))
			{
				AssetFails(Current, FText::Format(
					           LOCTEXT("DuplicateKey", "{0} is in two segments: {1} and {2}"),
					           FText::FromString(Entry.Key.ToString()), FText::FromString((*First)->GetName()),
					           FText::FromString(Segment->GetName())));
				continue;
			}
			Owners.Add(Entry.Key, Segment);
		}
	}
}

#undef LOCTEXT_NAMESPACE
