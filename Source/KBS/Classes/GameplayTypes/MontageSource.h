#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "MontageSource.generated.h"

class UAnimInstance;
class UAnimMontage;

// One montage to play on one anim instance
struct FMontageTarget
{
	UAnimInstance* AnimInstance = nullptr;
	UAnimMontage* Montage = nullptr;
	// Only a driving target is waited on; without one the action has nothing to wait for
	bool bDrives = false;
};

UINTERFACE(MinimalAPI)
class UMontageSource : public UInterface
{
	GENERATED_BODY()
};

// Implemented by a component of the actor that owns the animated rigs (found with FindComponentByInterface).
// Montage actions carry only the actor and the tag and resolve through this when they execute, so they never
// hold anim instances across a sequence's lifetime. Keeps Presentation reading gameplay types, not the reverse.
class KBS_API IMontageSource
{
	GENERATED_BODY()

public:
	// Empty when nothing matches. At most the first entry drives (bDrives); the rest play fire-and-forget.
	virtual TArray<FMontageTarget> ResolveMontages(FGameplayTag Tag) const = 0;
};
