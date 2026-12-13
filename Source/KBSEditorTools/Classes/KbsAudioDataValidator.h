#pragma once
#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "KbsAudioDataValidator.generated.h"

class UKbsSoundSet;
class USoundBase;
class USoundWave;

// Enforces the audio wrapper rules on the assets under /Game/_KBS/.
UCLASS()
class UKbsAudioDataValidator : public UEditorValidatorBase
{
	GENERATED_BODY()

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject,
	                                             FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset,
	                                                                 FDataValidationContext& Context) override;

private:
	void ValidateWrapper(const FString& PackageName, const USoundBase& Sound);
	void ValidateStreaming(const FString& PackageName, const USoundWave& Wave);
	void ValidateSoundReferences(const UObject& Asset);
	void ValidateSegments(const UKbsSoundSet& Set);

	// The asset under validation, for failure reports.
	const UObject* Current = nullptr;
};
