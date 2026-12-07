#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UAbilityTipPanel::NativeConstruct()
{
	Super::NativeConstruct();

	MinimizeButton->OnClicked.AddDynamic(this, &UAbilityTipPanel::OnMinimizeClicked);
	ApplyMinimized();
	Clear();
}

void UAbilityTipPanel::NativeDestruct()
{
	MinimizeButton->OnClicked.RemoveDynamic(this, &UAbilityTipPanel::OnMinimizeClicked);
	Super::NativeDestruct();
}

void UAbilityTipPanel::ShowAbility(const UUnitAbility* Ability)
{
	checkf(Ability, TEXT("UAbilityTipPanel::ShowAbility - Ability is null"));

	const FAbilityDisplayData Data = Ability->GetAbilityDisplayData();
	AbilityNameText->SetText(FText::FromString(Data.AbilityName));
	DescriptionText->SetText(FText::FromString(Data.Description));
	TargetingText->SetText(FText::FromString(Data.TargetingInfo));
	TargetingText->SetVisibility(Data.TargetingInfo.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UAbilityTipPanel::Clear()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void UAbilityTipPanel::SetMinimized(bool bInMinimized)
{
	bMinimized = bInMinimized;
	ApplyMinimized();
}

void UAbilityTipPanel::OnMinimizeClicked()
{
	SetMinimized(!bMinimized);
}

void UAbilityTipPanel::ApplyMinimized()
{
	BodyContainer->SetVisibility(bMinimized ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	BP_OnMinimizedChanged(bMinimized);
}
