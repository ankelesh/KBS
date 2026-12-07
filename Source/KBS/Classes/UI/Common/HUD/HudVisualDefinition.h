#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "UI/Common/Widgets/StatlineTypes.h"
#include "UI/Common/Widgets/UnitIndicatorTypes.h"
#include "UI/Common/Widgets/TurnQueueTypes.h"
#include "UI/Common/Widgets/ActionHistoryTypes.h"
#include "HudVisualDefinition.generated.h"

class UMaterialInterface;

USTRUCT(BlueprintType)
struct FCombatLogStyle
{
	GENERATED_BODY()

	// Font size of the log text and the toggle caption
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 FontSize = 10;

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
struct FAbilityTipStyle
{
	GENERATED_BODY()

	// The player can still toggle the card with its button
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bCollapsedByDefault = false;
};

USTRUCT(BlueprintType)
struct FTeamPanelStyle
{
	GENERATED_BODY()

	// Toggle captions for the player's / the opposing team
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText AllyTeamName = NSLOCTEXT("KBS", "TeamPanelAllies", "Allies");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText EnemyTeamName = NSLOCTEXT("KBS", "TeamPanelEnemies", "Enemies");
};

// HUD look: shared values in the body, per-panel values in their own structs.
// HUD pushes the relevant sub-struct into each brick via SetStyle.
UCLASS(BlueprintType)
class KBS_API UHudVisualDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Background of the unit info cards
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FLinearColor PanelBackground = FLinearColor(0.4f, 0.4f, 0.43f, 0.95f);

	// Square crop of the portrait used by team and turn queue slots (same params as the medallion material: "Portrait", "Center" (RG), "Radius")
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	TObjectPtr<UMaterialInterface> SquarePortraitMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medallion")
	FMedallionStyle Medallion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	FArmourStyle Armour;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FWeaponBadgeStyle Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statline")
	FStatlineStyle Statline;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit Indicators")
	FHealthOverlayStyle HealthOverlay;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit Indicators")
	FEffectSemaphoreStyle EffectSemaphore;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit Indicators")
	FStatusIndicatorStyle StatusIndicators;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn Queue")
	FTurnQueueStyle TurnQueue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action History")
	FActionHistoryStyle ActionHistory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team Panel")
	FTeamPanelStyle TeamPanel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Log")
	FCombatLogStyle CombatLog;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Tip")
	FAbilityTipStyle AbilityTip;
};
