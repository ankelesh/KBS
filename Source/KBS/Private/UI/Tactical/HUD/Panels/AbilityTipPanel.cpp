#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Common/Widgets/HudTextStyle.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void UAbilityTipPanel::SetStyle(const FSlateBrush& CardBrush, const FHudTextStyle& TextStyle)
{
	TipRoot->SetBrush(CardBrush);
	for (UTextBlock* Text : {AbilityNameText.Get(), MinimizeGlyph.Get(), DescriptionText.Get(), TargetingText.Get()})
	{
		TextStyle.ApplyTo(*Text);
	}
}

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

	AbilityNameText->SetText(Ability->GetName());
	DescriptionText->SetText(Ability->GetDescription());
	TargetingText->SetText(Ability->GetTargetingInfo());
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
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	SetMinimized(!bMinimized);
}

void UAbilityTipPanel::ApplyMinimized()
{
	BodyContainer->SetVisibility(bMinimized ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	BP_OnMinimizedChanged(bMinimized);
}
