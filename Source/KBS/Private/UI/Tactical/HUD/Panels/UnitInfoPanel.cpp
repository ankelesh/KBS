#include "UI/Tactical/HUD/Panels/UnitInfoPanel.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Combat/Weapon.h"
#include "GameMechanics/Units/Combat/CombatDescriptor.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/UnitActState.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Tactical/HUD/Widgets/MedallionWidget.h"
#include "UI/Common/Widgets/ArmourRowWidget.h"
#include "UI/Common/Widgets/StatlineWidget.h"
#include "UI/Common/Widgets/WeaponBadgeWidget.h"
#include "UI/Tactical/Controller/TacticalGameController.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"

namespace
{
	const TArray<EUnitStatus>& DisplayedStatuses()
	{
		static const TArray<EUnitStatus> Statuses = {
			EUnitStatus::Defending, EUnitStatus::Fleeing, EUnitStatus::Pinned,
			EUnitStatus::Silenced, EUnitStatus::Disoriented
		};
		return Statuses;
	}
}

template <typename TWidget>
TWidget* UUnitInfoPanel::EnsureSlot(UUserWidget* Owner, TSubclassOf<TWidget> WidgetClass, UHorizontalBox* Container,
	TArray<TObjectPtr<TWidget>>& Pool, const int32 Index)
{
	checkf(WidgetClass, TEXT("UUnitInfoPanel: widget class is not set in the Blueprint"));
	while (Pool.Num() <= Index)
	{
		TWidget* NewSlot = CreateWidget<TWidget>(Owner, WidgetClass);
		Container->AddChild(NewSlot);
		Pool.Add(NewSlot);
	}
	return Pool[Index];
}

void UUnitInfoPanel::NativeConstruct()
{
	Super::NativeConstruct();

	const ATacticalGameController* Controller = Cast<ATacticalGameController>(GetOwningPlayer());
	checkf(Controller, TEXT("UUnitInfoPanel: owner is not a TacticalGameController"));
	OwningHUD = Controller->GetTacticalHUD();
	checkf(OwningHUD, TEXT("UUnitInfoPanel: TacticalHUD is null"));
	HudVisual = OwningHUD->GetHudVisual();

	UWorld* World = GetWorld();
	TurnSubsystem = World->GetSubsystem<UTacTurnSubsystem>();
	GridSubsystem = World->GetSubsystem<UTacGridSubsystem>();
	checkf(TurnSubsystem && GridSubsystem, TEXT("UUnitInfoPanel: tactical subsystems missing"));

	InfoCard->SetBrushColor(HudVisual->PanelBackground);
	Medallion->SetStyle(HudVisual->Medallion);
	ArmourRow->SetStyle(HudVisual->Armour);
	Statline->SetStyle(HudVisual->Statline);

	TurnSubsystem->OnTurnStart.AddDynamic(this, &UUnitInfoPanel::OnTurnStartedInternal);
	TurnSubsystem->OnTurnEnd.AddDynamic(this, &UUnitInfoPanel::OnTurnEndedInternal);
	DetailsButton->OnClicked.AddDynamic(this, &UUnitInfoPanel::OnDetailsClicked);

	Clear();
}

void UUnitInfoPanel::NativeDestruct()
{
	Unbind();
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UUnitInfoPanel::OnTurnStartedInternal);
	TurnSubsystem->OnTurnEnd.RemoveDynamic(this, &UUnitInfoPanel::OnTurnEndedInternal);
	DetailsButton->OnClicked.RemoveDynamic(this, &UUnitInfoPanel::OnDetailsClicked);
	Super::NativeDestruct();
}

void UUnitInfoPanel::Clear()
{
	Unbind();
	ShownUnit = nullptr;
	SetVisibility(ESlateVisibility::Hidden);
}

void UUnitInfoPanel::SetUnit(AUnit* Unit)
{
	if (!Unit)
	{
		Clear();
		return;
	}

	Unbind();
	ShownUnit = Unit;
	ShownUnit->OnHealthChanged.AddDynamic(this, &UUnitInfoPanel::OnUnitHealthChanged);
	ShownUnit->OnUnitStatusChanged.AddDynamic(this, &UUnitInfoPanel::OnUnitStatusChanged);
	ShownUnit->OnUnitStatsModified.AddDynamic(this, &UUnitInfoPanel::OnUnitStatsModified);
	ShownUnit->EffectManager->OnActiveEffectsChanged.AddDynamic(this, &UUnitInfoPanel::OnEffectsChanged);

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Refresh();
	BP_OnUnitChanged(Unit);
}

void UUnitInfoPanel::Unbind()
{
	if (!ShownUnit)
	{
		return;
	}
	ShownUnit->OnHealthChanged.RemoveDynamic(this, &UUnitInfoPanel::OnUnitHealthChanged);
	ShownUnit->OnUnitStatusChanged.RemoveDynamic(this, &UUnitInfoPanel::OnUnitStatusChanged);
	ShownUnit->OnUnitStatsModified.RemoveDynamic(this, &UUnitInfoPanel::OnUnitStatsModified);
	ShownUnit->EffectManager->OnActiveEffectsChanged.RemoveDynamic(this, &UUnitInfoPanel::OnEffectsChanged);
}

void UUnitInfoPanel::HandleTurnStarted(AUnit* Unit)
{
	if (ShownUnit)
	{
		Refresh();
	}
}

void UUnitInfoPanel::OnTurnStartedInternal(AUnit* Unit) { HandleTurnStarted(Unit); }

void UUnitInfoPanel::OnTurnEndedInternal(AUnit* Unit)
{
	if (ShownUnit)
	{
		Refresh();
	}
}

void UUnitInfoPanel::OnUnitHealthChanged(AUnit* Unit, int32 NewHealth) { Refresh(); }
void UUnitInfoPanel::OnUnitStatusChanged(AUnit* Unit, EUnitStatus Status) { Refresh(); }
void UUnitInfoPanel::OnUnitStatsModified(AUnit* Unit, FUnitCoreStats& Stats) { Refresh(); }
void UUnitInfoPanel::OnEffectsChanged() { Refresh(); }

void UUnitInfoPanel::OnDetailsClicked()
{
	OwningHUD->ShowUnitDetailsPopup(ShownUnit);
}

void UUnitInfoPanel::Refresh()
{
	const FUnitCoreStats& Stats = ShownUnit->GetStats();
	const FUnitStatusContainer& Status = Stats.Status;
	const UUnitVisualDefinition* Visual = ShownUnit->GetActiveVisualDefinition();
	checkf(Visual, TEXT("UUnitInfoPanel: unit has no visual definition"));

	UnitNameText->SetText(FText::FromString(ShownUnit->GetUnitDefinition()->UnitName));

	FMedallionSetup MedallionSetup;
	MedallionSetup.Portrait = Visual->Portrait;
	MedallionSetup.PortraitCenter = Visual->PortraitCenter;
	MedallionSetup.PortraitRadius = Visual->PortraitRadius;
	MedallionSetup.bAlly = ShownUnit->GetTeamSide() == GridSubsystem->GetPlayerTeam()->GetTeamSide();
	MedallionSetup.ActState = UnitActState::Resolve(ShownUnit, TurnSubsystem->GetTurnState(ShownUnit));
	MedallionSetup.FlankDelay = Status.FlankTurnsLeft();
	MedallionSetup.CurrentHealth = Stats.Health.GetCurrent();
	MedallionSetup.MaxHealth = Stats.Health.GetMaximum();
	RefreshEffects(MedallionSetup);
	Medallion->ApplySetup(MedallionSetup);

	RefreshPassives();
	RefreshWeapons();

	ArmourRow->ApplySetup(ArmourSetup::FromDefense(Stats.Defense, HudVisual->Armour));

	FStatlineSetup StatlineSetup;
	StatlineSetup.Initiative = Stats.Initiative.GetValue();
	StatlineSetup.AccuracyPercent = Stats.Accuracy.GetValue();
	StatlineSetup.DamageResistancePercent = Stats.Defense.DamageReduction.GetValue();
	for (const EUnitStatus DisplayedStatus : DisplayedStatuses())
	{
		if (Status.IsStatusActive(DisplayedStatus))
		{
			StatlineSetup.Statuses.Add(DisplayedStatus);
		}
	}
	Statline->ApplySetup(StatlineSetup);
}

// First positive and first negative effect go into the medallion, the rest into the effect list
void UUnitInfoPanel::RefreshEffects(FMedallionSetup& MedallionSetup)
{
	int32 ListIndex = 0;
	for (UBattleEffect* Effect : ShownUnit->EffectManager->GetActiveEffects())
	{
		const EEffectPolarity Polarity = Effect->GetPolarity();
		if (Polarity == EEffectPolarity::Positive && !MedallionSetup.bHasBuff)
		{
			MedallionSetup.bHasBuff = true;
			MedallionSetup.Buff = UBattleEffectSlotSnapshot::MakeBadge(Effect);
		}
		else if (Polarity == EEffectPolarity::Negative && !MedallionSetup.bHasDebuff)
		{
			MedallionSetup.bHasDebuff = true;
			MedallionSetup.Debuff = UBattleEffectSlotSnapshot::MakeBadge(Effect);
		}
		else
		{
			EnsureSlot(this, BattleEffectSlotSnapshotClass, EffectContainer, EffectSlots, ListIndex)->SetupFromEffect(Effect);
			++ListIndex;
		}
	}

	for (int32 Index = ListIndex; Index < EffectSlots.Num(); ++Index)
	{
		EffectSlots[Index]->Clear();
	}
	EffectContainer->SetVisibility(ListIndex > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UUnitInfoPanel::RefreshPassives()
{
	const TArray<UUnitAbility*> Passives = ShownUnit->GetAbilityInventory()->GetPassiveAbilities();
	for (int32 Index = 0; Index < Passives.Num(); ++Index)
	{
		EnsureSlot(this, PassiveAbilitySlotClass, PassiveContainer, PassiveSlots, Index)
			->SetupFromAbility(Passives[Index], bBindPassiveEvents);
	}
	for (int32 Index = Passives.Num(); Index < PassiveSlots.Num(); ++Index)
	{
		PassiveSlots[Index]->Clear();
	}
}

void UUnitInfoPanel::RefreshWeapons()
{
	const TArray<TObjectPtr<UWeapon>>& Weapons = ShownUnit->GetWeapons();
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const FCombatDescriptorStats& Stats = Weapons[Index]->GetDescriptor()->GetStats();
		FWeaponBadgeSetup Setup;
		Setup.Sources = Stats.DamageSources.GetValue().Array();
		Setup.Damage = Stats.BaseMagnitude.GetValue();
		Setup.Reach = Stats.TargetReach;

		const bool bNewBadge = WeaponBadges.Num() <= Index;
		UWeaponBadgeWidget* Badge = EnsureSlot(this, WeaponBadgeClass, WeaponContainer, WeaponBadges, Index);
		if (bNewBadge)
		{
			Badge->SetStyle(HudVisual->Weapon, HudVisual->Armour.SourceColors);
		}
		Badge->SetVisibility(ESlateVisibility::Visible);
		Badge->ApplySetup(Setup);
	}
	for (int32 Index = Weapons.Num(); Index < WeaponBadges.Num(); ++Index)
	{
		WeaponBadges[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}
