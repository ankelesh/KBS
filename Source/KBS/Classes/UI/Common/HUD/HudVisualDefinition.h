#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Misc/DataValidation.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "UI/Common/Widgets/TurnQueueTypes.h"
#include "UI/Common/Widgets/ActionHistoryTypes.h"
#include "HudVisualDefinition.generated.h"

class UTacticalHudTheme;

USTRUCT(BlueprintType)
struct FCombatLogConfig
{
	GENERATED_BODY()

	// The player toggles the log with its button
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bCollapsedByDefault = false;

	// Toggle captions: shown while the log is expanded / collapsed
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText CollapseCaption = NSLOCTEXT("KBS", "CombatLogCollapse", "Collapse ^");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText ExpandCaption = NSLOCTEXT("KBS", "CombatLogExpand", "Combat log v");
};

USTRUCT(BlueprintType)
struct FAbilityTipConfig
{
	GENERATED_BODY()

	// The player can still toggle the card with its button
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bCollapsedByDefault = false;
};

USTRUCT(BlueprintType)
struct FTeamPanelConfig
{
	GENERATED_BODY()

	// Toggle captions for the player's / the opposing team
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText AllyTeamName = NSLOCTEXT("KBS", "TeamPanelAllies", "Allies");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText EnemyTeamName = NSLOCTEXT("KBS", "TeamPanelEnemies", "Enemies");
};

// HUD behaviour, display rules and texts; the look lives in the referenced theme.
UCLASS(BlueprintType)
class KBS_API UHudVisualDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UTacticalHudTheme> Theme = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medallion")
	FMedallionConfig MedallionConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	FArmourConfig ArmourConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FWeaponConfig WeaponConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn Queue")
	FTurnQueueConfig TurnQueueConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action History")
	FActionHistoryConfig ActionHistoryConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team Panel")
	FTeamPanelConfig TeamPanelConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Log")
	FCombatLogConfig CombatLogConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Tip")
	FAbilityTipConfig AbilityTipConfig;

	// Theme is set; every action has a name here and an icon in the theme
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
};
