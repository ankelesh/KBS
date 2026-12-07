#include "UI/Tactical/HUD/Panels/UnitInfoPanel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Common/Widgets/ArmourRowWidget.h"
#include "UI/Common/Widgets/StatlineWidget.h"
#include "UI/Common/Widgets/WeaponBadgeWidget.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/HUD/Widgets/MedallionWidget.h"
#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"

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
	DetailsButton->OnClicked.AddDynamic(this, &UUnitInfoPanel::OnDetailsClicked);
	SetVisibility(ESlateVisibility::Hidden);
}

void UUnitInfoPanel::NativeDestruct()
{
	UnitBindings.Reset();
	BattleBindings.Reset();
	ShownUnit = nullptr;
	DetailsButton->OnClicked.RemoveDynamic(this, &UUnitInfoPanel::OnDetailsClicked);
	Super::NativeDestruct();
}

void UUnitInfoPanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;
	Battle = Context.ViewModels->GetBattle();

	InfoCard->SetBrushColor(HudVisual->PanelBackground);
	Medallion->SetStyle(HudVisual->Medallion);
	ArmourRow->SetStyle(HudVisual->Armour);
	Statline->SetStyle(HudVisual->Statline);
	for (UWeaponBadgeWidget* Badge : WeaponBadges)
	{
		Badge->SetStyle(HudVisual->Weapon, HudVisual->Armour.SourceColors);
	}

	const FName FieldName = GetShownUnitField().GetName();
	ShownUnitProperty = CastField<FObjectProperty>(UBattleViewModel::StaticClass()->FindPropertyByName(FieldName));
	checkf(ShownUnitProperty && ShownUnitProperty->PropertyClass->IsChildOf<UUnitViewModel>(),
		TEXT("UUnitInfoPanel: Battle field %s is not a unit ViewModel property"), *FieldName.ToString());

	BattleBindings.Reset();
	BattleBindings.Bind(Battle, GetShownUnitField(), this, &ThisClass::HandleShownUnitChanged);
}

void UUnitInfoPanel::HandleShownUnitChanged()
{
	UnitBindings.Reset();
	ShownUnit = Cast<UUnitViewModel>(ShownUnitProperty->GetObjectPropertyValue_InContainer(Battle));
	if (!ShownUnit)
	{
		SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	using FUnitFields = UUnitViewModel::FFieldNotificationClassDescriptor;
	UnitBindings.Bind(ShownUnit, FUnitFields::Name, this, &ThisClass::RefreshName);
	for (const UE::FieldNotification::FFieldId Field : {FUnitFields::Portrait, FUnitFields::Health, FUnitFields::ActState,
		FUnitFields::FlankTurns, FUnitFields::EffectBadges})
	{
		UnitBindings.Bind(ShownUnit, Field, this, &ThisClass::RefreshMedallion);
	}
	UnitBindings.Bind(ShownUnit, FUnitFields::Passives, this, &ThisClass::RefreshPassives);
	UnitBindings.Bind(ShownUnit, FUnitFields::Armour, this, &ThisClass::RefreshArmour);
	UnitBindings.Bind(ShownUnit, FUnitFields::Weapons, this, &ThisClass::RefreshWeapons);
	UnitBindings.Bind(ShownUnit, FUnitFields::Statline, this, &ThisClass::RefreshStatline);
}

void UUnitInfoPanel::OnDetailsClicked()
{
	OnUnitDetailsRequested.Broadcast(ShownUnit);
}

void UUnitInfoPanel::RefreshName()
{
	UnitNameText->SetText(ShownUnit->GetName());
}

void UUnitInfoPanel::RefreshMedallion()
{
	const FUnitPortraitData& Portrait = ShownUnit->GetPortrait();
	const FUnitHealthView& Health = ShownUnit->GetHealth();

	FMedallionSetup Setup;
	Setup.Portrait = Portrait.Portrait;
	Setup.PortraitCenter = Portrait.Center;
	Setup.PortraitRadius = Portrait.Radius;
	Setup.bAlly = ShownUnit->IsAlly();
	Setup.ActState = ShownUnit->GetActState();
	Setup.FlankDelay = ShownUnit->GetFlankTurns();
	Setup.CurrentHealth = Health.Current;
	Setup.MaxHealth = Health.Maximum;

	int32 ListIndex = 0;
	for (const FEffectBadgeSetup& Badge : ShownUnit->GetEffectBadges())
	{
		if (Badge.Polarity == EEffectPolarity::Positive && !Setup.bHasBuff)
		{
			Setup.bHasBuff = true;
			Setup.Buff = Badge;
		}
		else if (Badge.Polarity == EEffectPolarity::Negative && !Setup.bHasDebuff)
		{
			Setup.bHasDebuff = true;
			Setup.Debuff = Badge;
		}
		else
		{
			EnsureSlot(this, BattleEffectSlotSnapshotClass, EffectContainer, EffectSlots, ListIndex)->SetupFromBadge(Badge);
			++ListIndex;
		}
	}
	for (int32 Index = ListIndex; Index < EffectSlots.Num(); ++Index)
	{
		EffectSlots[Index]->Clear();
	}
	EffectContainer->SetVisibility(ListIndex > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	Medallion->ApplySetup(Setup);
}

void UUnitInfoPanel::RefreshPassives()
{
	const TArray<FAbilityBadgeSetup>& Passives = ShownUnit->GetPassives();
	for (int32 Index = 0; Index < Passives.Num(); ++Index)
	{
		EnsureSlot(this, PassiveAbilitySlotClass, PassiveContainer, PassiveSlots, Index)->ApplySetup(Passives[Index]);
	}
	for (int32 Index = Passives.Num(); Index < PassiveSlots.Num(); ++Index)
	{
		PassiveSlots[Index]->Clear();
	}
}

void UUnitInfoPanel::RefreshArmour()
{
	ArmourRow->ApplySetup(ArmourSetup::Arrange(ShownUnit->GetArmour(), HudVisual->Armour));
}

void UUnitInfoPanel::RefreshWeapons()
{
	const TArray<FWeaponBadgeSetup>& Weapons = ShownUnit->GetWeapons();
	for (int32 Index = 0; Index < Weapons.Num(); ++Index)
	{
		const bool bNewBadge = WeaponBadges.Num() <= Index;
		UWeaponBadgeWidget* Badge = EnsureSlot(this, WeaponBadgeClass, WeaponContainer, WeaponBadges, Index);
		if (bNewBadge)
		{
			Badge->SetStyle(HudVisual->Weapon, HudVisual->Armour.SourceColors);
		}
		Badge->SetVisibility(ESlateVisibility::Visible);
		Badge->ApplySetup(Weapons[Index]);
	}
	for (int32 Index = Weapons.Num(); Index < WeaponBadges.Num(); ++Index)
	{
		WeaponBadges[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UUnitInfoPanel::RefreshStatline()
{
	Statline->ApplySetup(ShownUnit->GetStatline());
}
