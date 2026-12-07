#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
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

void UAbilityTipPanel::ShowAbility(const UAbilityViewModel* Ability)
{
	checkf(Ability, TEXT("UAbilityTipPanel::ShowAbility - Ability is null"));

	AbilityNameText->SetText(FText::FromString(Ability->GetName()));
	DescriptionText->SetText(FText::FromString(Ability->GetDescription()));
	TargetingText->SetText(FText::FromString(Ability->GetTargetingInfo()));
	TargetingText->SetVisibility(Ability->GetTargetingInfo().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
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
