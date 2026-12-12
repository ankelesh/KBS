#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Styling/SlateBrush.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "UI/Common/Widgets/StatlineTypes.h"
#include "UI/Common/Widgets/UnitIndicatorTypes.h"
#include "UI/Common/Widgets/TurnQueueTypes.h"
#include "UI/Common/Widgets/ActionHistoryTypes.h"
#include "UI/Common/Widgets/HudTextStyle.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "HudVisualDefinition.generated.h"

class UMaterialInterface;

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

// HUD look: shared values in the body, per-panel values in their own structs.
// HUD pushes the relevant sub-struct into each brick via SetStyle.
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

	// Background of the unit info cards (current / hovered unit)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FSlateBrush InfoCardBrush;

	// Background of the unit details popup
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FSlateBrush DetailsCardBrush;

	// Background of the small mechanic cards (charges, action history) shown over the current unit's medallion
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FSlateBrush MechanicCardBrush;

	// Background of the modal popups (spellbook, battle result)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FSlateBrush PopupCardBrush;

	// Square crop of the portrait used by team and turn queue slots (same params as the medallion material: "Portrait", "Center" (RG), "Radius")
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	TObjectPtr<UMaterialInterface> SquarePortraitMaterial = nullptr;

	// Text of panels and cards (log, tips, charges, history, team panel)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FHudTextStyle PanelText;

	// Unit names in info cards, team lists and the details popup
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FHudTextStyle UnitNameText;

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
