#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PickerGameMode.generated.h"

class UAudioSceneDefinition;

UCLASS()
class KBS_API APickerGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	APickerGameMode();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TObjectPtr<UAudioSceneDefinition> AudioScene;
};
