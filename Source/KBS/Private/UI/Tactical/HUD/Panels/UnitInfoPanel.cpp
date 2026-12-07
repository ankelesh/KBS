#include "UI/Tactical/HUD/Panels/UnitInfoPanel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Common/Widgets/ArmourRowWidget.h"
#include "UI/Common/Widgets/StatlineWidget.h"
#include "UI/Common/Widgets/WeaponBadgeWidget.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/HUD/Widgets/MedallionWidget.h"
#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/ViewModels/PassiveAbilityViewModel.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"

void UUnitInfoPanel::NativeConstruct()
{
	Super::NativeConstruct();
	DetailsButton->OnClicked.AddDynamic(this, &UUnitInfoPanel::OnDetailsClicked);
	PassiveSlots.Init(*this, PassiveAbilitySlotClass, *PassiveContainer);
	EffectSlots.Init(*this, BattleEffectSlotSnapshotClass, *EffectContainer);
	// Slots are created on refresh, after Init set HudVisual
	WeaponBadges.Init(*this, WeaponBadgeClass, *WeaponContainer, [this](UUserWidget& Badge, int32)
	{
		CastChecked<UWeaponBadgeWidget>(&Badge)->SetStyle(HudVisual->Weapon, HudVisual->Armour.SourceColors);
	});
	SetVisibility(ESlateVisibility::Hidden);
}

void UUnitInfoPanel::NativeDestruct()
{
	UnitBindings.Reset();
	BattleBindings.Reset();
	ShownUnit = nullptr;
	bMedallionDirty = false;
	PassiveSlots.Release();
	EffectSlots.Release();
	WeaponBadges.Release();
	DetailsButton->OnClicked.RemoveDynamic(this, &UUnitInfoPanel::OnDetailsClicked);
	Super::NativeDestruct();
}

void UUnitInfoPanel::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (bMedallionDirty)
	{
		RefreshMedallion();
	}
}

void UUnitInfoPanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;
	Battle = Context.ViewModels->GetBattle();

	InfoCard->SetBrushColor(HudVisual->PanelBackground);
	Medallion->SetStyle(HudVisual->Medallion);
	ArmourRow->SetStyle(HudVisual->Armour);
	Statline->SetStyle(HudVisual->Statline);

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
	bMedallionDirty = false;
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
		UnitBindings.Bind(ShownUnit, Field, this, &ThisClass::MarkMedallionDirty);
	}
	UnitBindings.Bind(ShownUnit, FUnitFields::Passives, this, &ThisClass::RefreshPassives);
	UnitBindings.Bind(ShownUnit, FUnitFields::Armour, this, &ThisClass::RefreshArmour);
	UnitBindings.Bind(ShownUnit, FUnitFields::Weapons, this, &ThisClass::RefreshWeapons);
	UnitBindings.Bind(ShownUnit, FUnitFields::Statline, this, &ThisClass::RefreshStatline);
	RefreshMedallion();
}

void UUnitInfoPanel::OnDetailsClicked()
{
	OnUnitDetailsRequested.Broadcast(ShownUnit);
}

void UUnitInfoPanel::RefreshName()
{
	UnitNameText->SetText(ShownUnit->GetName());
}

void UUnitInfoPanel::MarkMedallionDirty()
{
	bMedallionDirty = true;
}

void UUnitInfoPanel::RefreshMedallion()
{
	bMedallionDirty = false;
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

	EffectSlots.HideAll();
	bool bHasListedEffects = false;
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
			EffectSlots.Acquire<UBattleEffectSlotSnapshot>().SetupFromBadge(Badge);
			bHasListedEffects = true;
		}
	}
	EffectContainer->SetVisibility(bHasListedEffects ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	Medallion->ApplySetup(Setup);
}

void UUnitInfoPanel::RefreshPassives()
{
	PassiveSlots.HideAll();
	for (UPassiveAbilityViewModel* Passive : ShownUnit->GetPassives())
	{
		PassiveSlots.Acquire<UPassiveAbilitySlot>().Follow(*Passive);
	}
}

void UUnitInfoPanel::RefreshArmour()
{
	ArmourRow->ApplySetup(ArmourSetup::Arrange(ShownUnit->GetArmour(), HudVisual->Armour));
}

void UUnitInfoPanel::RefreshWeapons()
{
	WeaponBadges.HideAll();
	for (const FWeaponBadgeSetup& Weapon : ShownUnit->GetWeapons())
	{
		WeaponBadges.Acquire<UWeaponBadgeWidget>().ApplySetup(Weapon);
	}
}

void UUnitInfoPanel::RefreshStatline()
{
	Statline->ApplySetup(ShownUnit->GetStatline());
}
