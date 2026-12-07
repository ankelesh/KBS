#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "Components/Image.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"

void UPassiveAbilitySlot::NativeDestruct()
{
	Clear();
	Super::NativeDestruct();
}

void UPassiveAbilitySlot::SetupFromAbility(UUnitAbility* Ability, bool bBindToEvents)
{
	// Clear previous state
	Clear();

	if (!Ability)
	{
		return;
	}

	BoundAbility = Ability;
	bIsListeningToEvents = bBindToEvents;

	// Bind to events if requested
	if (bIsListeningToEvents && BoundAbility)
	{
		BoundAbility->OnAbilityUsed.AddDynamic(this, &UPassiveAbilitySlot::OnAbilityTriggered);
	}

	// Get and apply display data
	FAbilityDisplayData DisplayData = BoundAbility->GetAbilityDisplayData();

	// Set icon texture
	if (AbilityIcon && DisplayData.Icon)
	{
		AbilityIcon->SetBrushFromTexture(DisplayData.Icon);
	}
	SetToolTipText(FText::FromString(FString::Printf(TEXT("%s\n%s"), *DisplayData.AbilityName, *DisplayData.Description)));
	SetVisibility(ESlateVisibility::Visible);
}

void UPassiveAbilitySlot::Clear()
{
	// Unbind from current ability
	if (BoundAbility && bIsListeningToEvents)
	{
		BoundAbility->OnAbilityUsed.RemoveDynamic(this, &UPassiveAbilitySlot::OnAbilityTriggered);
	}

	BoundAbility = nullptr;
	bIsListeningToEvents = false;
	SetToolTipText(FText::GetEmpty());

	SetVisibility(ESlateVisibility::Collapsed);
}

void UPassiveAbilitySlot::OnAbilityTriggered(int32 UsesLeft, bool bAvailable)
{
	// Only process if we're listening to events
	if (!bIsListeningToEvents || !BoundAbility)
	{
		return;
	}

	// Call Blueprint hook for flash VFX
	BP_OnAbilityTriggered(BoundAbility);
}
