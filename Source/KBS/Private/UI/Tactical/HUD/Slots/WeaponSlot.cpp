#include "UI/Tactical/HUD/Slots/WeaponSlot.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"

void UWeaponSlot::ApplySetup(const FWeaponDetailsView& Weapon)
{
	checkf(EffectSlotClass, TEXT("UWeaponSlot: EffectSlotClass is not set in the Blueprint"));

	WeaponNameText->SetText(Weapon.Name);
	DamageText->SetText(FText::AsNumber(Weapon.Damage));
	DamageTypesText->SetText(FText::FromString(Weapon.DamageTypes));
	TargetTypeText->SetText(FText::FromString(Weapon.TargetType));

	EffectIconList->ClearChildren();
	CreatedEffectSlots.Empty();
	for (const FEffectBadgeSetup& Effect : Weapon.Effects)
	{
		UBattleEffectSlotSnapshot* EffectSlot = CreateWidget<UBattleEffectSlotSnapshot>(this, EffectSlotClass);
		EffectSlot->SetupFromBadge(Effect);
		EffectIconList->AddChild(EffectSlot);
		CreatedEffectSlots.Add(EffectSlot);
	}

	SetToolTipText(Weapon.Tooltip);
	SetVisibility(ESlateVisibility::Visible);
}

void UWeaponSlot::Clear()
{
	if (WeaponNameText)
	{
		WeaponNameText->SetText(FText::GetEmpty());
	}

	if (DamageText)
	{
		DamageText->SetText(FText::GetEmpty());
	}

	if (DamageTypesText)
	{
		DamageTypesText->SetText(FText::GetEmpty());
	}

	if (TargetTypeText)
	{
		TargetTypeText->SetText(FText::GetEmpty());
	}

	if (EffectIconList)
	{
		EffectIconList->ClearChildren();
	}

	CreatedEffectSlots.Empty();
	SetToolTipText(FText::GetEmpty());
	SetVisibility(ESlateVisibility::Collapsed);
}
