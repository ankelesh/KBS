#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FName IconTextureParam(TEXT("InputTexture"));
	const FName IconGrayScaleParam(TEXT("GrayScale"));
}

void UActiveAbilitySlot::NativeConstruct()
{
	Super::NativeConstruct();

	SlotButton->OnClicked.AddDynamic(this, &UActiveAbilitySlot::OnSlotButtonClicked);
	SlotButton->OnHovered.AddDynamic(this, &UActiveAbilitySlot::OnSlotButtonHovered);
	SlotButton->OnUnhovered.AddDynamic(this, &UActiveAbilitySlot::OnSlotButtonUnhovered);

	// Sync visuals with initial logical state (Hidden)
	ApplyHiddenVisuals();
}

void UActiveAbilitySlot::NativeDestruct()
{
	// Spellbook slots are re-parented on every popup open, which reruns NativeConstruct; the popup sets the ability again
	SlotButton->OnClicked.RemoveDynamic(this, &UActiveAbilitySlot::OnSlotButtonClicked);
	SlotButton->OnHovered.RemoveDynamic(this, &UActiveAbilitySlot::OnSlotButtonHovered);
	SlotButton->OnUnhovered.RemoveDynamic(this, &UActiveAbilitySlot::OnSlotButtonUnhovered);
	Bindings.Reset();
	Super::NativeDestruct();
}

void UActiveAbilitySlot::OnSlotButtonClicked()
{
	if (Ability)
	{
		// TODO audio phase 2: replace this test hook with the shared button sounds.
		UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
		OnClicked.Broadcast(Ability);
	}
}

void UActiveAbilitySlot::OnSlotButtonHovered()
{
	if (Ability)
	{
		OnHoverChanged.Broadcast(Ability);
	}
}

void UActiveAbilitySlot::OnSlotButtonUnhovered()
{
	OnHoverChanged.Broadcast(nullptr);
}

void UActiveAbilitySlot::SetStyle(const FAbilitySlotStyle& Style)
{
	SelectedColor = Style.SelectedColor;
	DefaultColor = Style.DefaultColor;
	bStyled = true;
}

void UActiveAbilitySlot::SetAbility(UAbilityViewModel* NewAbility)
{
	checkf(!NewAbility || bStyled, TEXT("UActiveAbilitySlot: SetStyle must precede SetAbility"));
	Bindings.Reset();
	Ability = NewAbility;

	UMaterialInstanceDynamic* IconMaterial = AbilityIcon->GetDynamicMaterial();
	checkf(IconMaterial, TEXT("UActiveAbilitySlot: AbilityIcon brush must use a material with InputTexture"));
	UTexture2D* Icon = Ability ? Ability->GetIcon() : nullptr;
	IconMaterial->SetTextureParameterValue(IconTextureParam, Icon);
	IconMaterial->SetScalarParameterValue(IconGrayScaleParam, 0.0f);
	AbilityIcon->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	UpdateNameDisplay();

	// The pointer may rest on the slot while its ability changes; listeners would keep showing the old one
	if (SlotButton->IsHovered())
	{
		OnHoverChanged.Broadcast(Ability);
	}

	if (!Ability)
	{
		Charges->SetVisibility(ESlateVisibility::Collapsed);
		ApplyState(EAbilitySlotState::Hidden);
		return;
	}

	Bindings.Bind(Ability, UAbilityViewModel::FFieldNotificationClassDescriptor::bAvailable, this, &ThisClass::HandleStateChanged);
	Bindings.Bind(Ability, UAbilityViewModel::FFieldNotificationClassDescriptor::bEquipped, this, &ThisClass::HandleStateChanged);
	Bindings.Bind(Ability, UAbilityViewModel::FFieldNotificationClassDescriptor::Uses, this, &ThisClass::HandleUsesChanged);
}

void UActiveAbilitySlot::HandleStateChanged()
{
	if (!Ability->IsAvailable())
	{
		ApplyState(EAbilitySlotState::Disabled);
	}
	else
	{
		ApplyState(Ability->IsEquipped() ? EAbilitySlotState::Selected : EAbilitySlotState::Enabled);
	}
}

void UActiveAbilitySlot::HandleUsesChanged()
{
	const FAbilityUsesView& Uses = Ability->GetUses();
	Charges->SetVisibility(Uses.bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Uses.bShown)
	{
		Charges->SetText(FormatAbilityUses(Uses.Remaining, Uses.Maximum));
	}
}

void UActiveAbilitySlot::ApplyState(const EAbilitySlotState NewState)
{
	CurrentState = NewState;
	switch (NewState)
	{
	case EAbilitySlotState::Hidden:   ApplyHiddenVisuals(); break;
	case EAbilitySlotState::Disabled: ApplyDisabledVisuals(); break;
	case EAbilitySlotState::Selected: ApplySelectedVisuals(); break;
	case EAbilitySlotState::Enabled:  ApplyEnabledVisuals(); break;
	}
}

void UActiveAbilitySlot::SetHotkeyLabel(const FText& Label)
{
	if (HotkeyText)
	{
		HotkeyText->SetText(Label);
		HotkeyText->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UActiveAbilitySlot::SetIconSize(float Size)
{
	IconBox->SetWidthOverride(Size);
	IconBox->SetHeightOverride(Size);
}

// Visual state helpers - C++ guarantees essential state, BP hooks add custom styling
void UActiveAbilitySlot::ApplySelectedVisuals()
{
	SizeBox->SetVisibility(ESlateVisibility::Visible);
	SlotButton->SetIsEnabled(true);
	BP_OnApplySelectedVisuals();
}

void UActiveAbilitySlot::ApplyEnabledVisuals()
{
	SizeBox->SetVisibility(ESlateVisibility::Visible);
	SlotButton->SetIsEnabled(true);
	BP_OnApplyEnabledVisuals();
}

void UActiveAbilitySlot::ApplyDisabledVisuals()
{
	SizeBox->SetVisibility(ESlateVisibility::Visible);
	SlotButton->SetIsEnabled(false);
	BP_OnApplyDisabledVisuals();
}

void UActiveAbilitySlot::ApplyHiddenVisuals()
{
	SizeBox->SetVisibility(ESlateVisibility::Collapsed);
	SlotButton->SetIsEnabled(false);
	BP_OnApplyHiddenVisuals();
}

void UActiveAbilitySlot::UpdateNameDisplay()
{
	if (!bExpandedView || !AbilityNameText) return;

	if (Ability)
	{
		AbilityNameText->SetText(Ability->GetName());
		AbilityNameText->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		AbilityNameText->SetVisibility(ESlateVisibility::Collapsed);
	}
}
