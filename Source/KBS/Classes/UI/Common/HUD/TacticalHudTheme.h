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
#include "TacticalHudTheme.generated.h"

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush FrameBrush;
};

USTRUCT(BlueprintType)
struct FAbilityTipStyle
{
	GENERATED_BODY()

	// The player can still toggle the card with its button
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bCollapsedByDefault = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush CardBrush;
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush FrameBrush;

	// Enemy / ally tab buttons; hovered and pressed states reuse these
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush TabBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush TabCheckedBrush;
};

// HUD look: colours, brushes, textures, materials and sizes. Referenced by UHudVisualDefinition.
UCLASS(BlueprintType)
class KBS_API UTacticalHudTheme : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Text of panels and cards (log, tips, charges, history, team panel)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Text")
	FHudTextStyle PanelText;

	// Unit names in info cards, team lists and the details popup
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Text")
	FHudTextStyle UnitNameText;

	// Background of the unit info cards (current / hovered unit)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Cards")
	FSlateBrush InfoCardBrush;

	// Background of the unit details popup
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Cards")
	FSlateBrush DetailsCardBrush;

	// Background of the small mechanic cards (charges, action history) shown over the current unit's medallion
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Cards")
	FSlateBrush MechanicCardBrush;

	// Background of the modal popups (spellbook, battle result)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Cards")
	FSlateBrush PopupCardBrush;

	// Square crop of the portrait used by team and turn queue slots (same params as the medallion material: "Portrait", "Center" (RG), "Radius")
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Portrait")
	TObjectPtr<UMaterialInterface> SquarePortraitMaterial = nullptr;

	// Act state colours of medallions, team slots and the turn queue
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Units")
	FActStateColors ActStateColors;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Units")
	FStatusIndicatorStyle StatusIndicators;

	// Damage source colours of armour shields and weapon badges
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shared|Damage")
	FDamageSourceColors DamageSources;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medallion")
	FMedallionStyle Medallion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armour")
	FArmourStyle Armour;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FWeaponBadgeStyle Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statline")
	FStatlineStyle Statline;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team Panel")
	FTeamPanelStyle TeamPanel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team Panel")
	FHealthOverlayStyle HealthOverlay;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Team Panel")
	FEffectSemaphoreStyle EffectSemaphore;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turn Queue")
	FTurnQueueStyle TurnQueue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action History")
	FActionHistoryStyle ActionHistory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Log")
	FCombatLogStyle CombatLog;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability Tip")
	FAbilityTipStyle AbilityTip;
};
