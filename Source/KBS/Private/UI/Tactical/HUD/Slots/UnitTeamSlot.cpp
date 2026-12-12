#include "UI/Tactical/HUD/Slots/UnitTeamSlot.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

#define LOCTEXT_NAMESPACE "UnitTeamSlot"

#define LOCTEXT_NAMESPACE "UnitTeamSlot"

void UUnitTeamSlot::NativeConstruct()
{
	Super::NativeConstruct();
	DotOverlay->SetVisibility(ESlateVisibility::Collapsed);
}

void UUnitTeamSlot::NativeDestruct()
{
	Bindings.Reset();
	Super::NativeDestruct();
}

void UUnitTeamSlot::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UUnitTeamSlot: HUD visual definition is null"));
	HudVisual = InHudVisual;

	const FStatusIndicatorStyle& Status = HudVisual->StatusIndicators;
	const FEffectSemaphoreStyle& Semaphore = HudVisual->EffectSemaphore;
	checkf(Semaphore.PositiveIcon && Semaphore.NegativeIcon && Semaphore.MixedIcon
			&& Status.DefendingIcon && Status.WaitingIcon,
		TEXT("UUnitTeamSlot: indicator icons are not set in the HUD visual definition"));

	HudVisual->UnitNameText.ApplyTo(*Name);
	PortraitMaterial = UnitPortrait::Bind(Portrait, HudVisual, this);
	DefendingIcon->SetBrushFromTexture(Status.DefendingIcon);
	DefendingIcon->SetColorAndOpacity(Status.IconColor);
	WaitingIcon->SetBrushFromTexture(Status.WaitingIcon);
	WaitingIcon->SetColorAndOpacity(Status.IconColor);
	WardDot->SetColorAndOpacity(Status.WardColor);
	FlankDelayText->SetColorAndOpacity(FSlateColor(Status.FlankDelayColor));

	DefendingIcon->SetToolTipText(LOCTEXT("DefendingTooltip", "Defending"));
	WaitingIcon->SetToolTipText(LOCTEXT("WaitingTooltip", "Waited this turn"));
	WardDot->SetToolTipText(LOCTEXT("WardTooltip", "Protected by wards"));
	FlankDelayText->SetToolTipText(LOCTEXT("FlankDelayTooltip", "Turns until the flanking unit arrives"));
}

void UUnitTeamSlot::SetViewModel(UUnitViewModel* InUnit)
{
	checkf(InUnit, TEXT("UUnitTeamSlot: unit ViewModel is null"));
	checkf(HudVisual, TEXT("UUnitTeamSlot: SetStyle must precede SetViewModel"));

	Bindings.Reset();
	Unit = InUnit;

	using FFields = UUnitViewModel::FFieldNotificationClassDescriptor;
	Bindings.Bind(Unit, FFields::Name, this, &ThisClass::HandleNameChanged);
	Bindings.Bind(Unit, FFields::Portrait, this, &ThisClass::HandlePortraitChanged);
	Bindings.Bind(Unit, FFields::ActState, this, &ThisClass::HandleActStateChanged);
	Bindings.Bind(Unit, FFields::Health, this, &ThisClass::HandleHealthChanged);
	Bindings.Bind(Unit, FFields::Effects, this, &ThisClass::HandleEffectsChanged);
	Bindings.Bind(Unit, FFields::bDefending, this, &ThisClass::HandleDefendingChanged);
	Bindings.Bind(Unit, FFields::bWaited, this, &ThisClass::HandleWaitedChanged);
	Bindings.Bind(Unit, FFields::bHasWards, this, &ThisClass::HandleWardsChanged);
	Bindings.Bind(Unit, FFields::FlankTurns, this, &ThisClass::HandleFlankChanged);
}

FReply UUnitTeamSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		OnDetailsRequested.Broadcast(Unit);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitTeamSlot::HandleNameChanged()
{
	Name->SetText(Unit->GetName());
}

void UUnitTeamSlot::HandlePortraitChanged()
{
	UnitPortrait::Apply(Portrait, PortraitMaterial, Unit->GetPortrait());
}

void UUnitTeamSlot::HandleActStateChanged()
{
	Frame->SetColorAndOpacity(HudVisual->Medallion.ActColor(Unit->GetActState()));
}

void UUnitTeamSlot::HandleHealthChanged()
{
	const FUnitHealthView& Health = Unit->GetHealth();
	const FHealthOverlayStyle& Style = HudVisual->HealthOverlay;

	// Lost health grows the overlay from the bottom up
	float OverlayFill = 1.0f;
	FLinearColor OverlayColor = Style.DeadColor;
	if (!Health.bDead)
	{
		const float HealthRatio = static_cast<float>(Health.Current) / FMath::Max(1, Health.Maximum);
		OverlayFill = 1.0f - FMath::Clamp(HealthRatio, 0.0f, 1.0f);
		OverlayColor = Style.AliveColor;
	}

	FWidgetTransform Transform;
	Transform.Scale = FVector2D(1.0f, OverlayFill);
	HPOverlay->SetRenderTransform(Transform);
	HPOverlay->SetRenderTransformPivot(FVector2D(0.5f, 1.0f));
	HPOverlay->SetColorAndOpacity(OverlayColor);
}

void UUnitTeamSlot::HandleEffectsChanged()
{
	const FUnitEffectSummary& Effects = Unit->GetEffects();
	UTexture2D* Icon = HudVisual->EffectSemaphore.IconFor(Effects.bPositive, Effects.bNegative);
	if (Icon)
	{
		EffectSemaphore->SetBrushFromTexture(Icon);
		EffectSemaphore->SetToolTipText(EffectsTooltip(Effects));
	}
	ShowIcon(EffectSemaphore, Icon != nullptr);
}

void UUnitTeamSlot::HandleDefendingChanged()
{
	ShowIcon(DefendingIcon, Unit->IsDefending());
}

void UUnitTeamSlot::HandleWaitedChanged()
{
	ShowIcon(WaitingIcon, Unit->HasWaited());
}

void UUnitTeamSlot::HandleWardsChanged()
{
	ShowIcon(WardDot, Unit->HasWards());
}

void UUnitTeamSlot::HandleFlankChanged()
{
	const int32 FlankTurns = Unit->GetFlankTurns();
	FlankDelayText->SetText(FText::AsNumber(FlankTurns));
	FlankDelayText->SetVisibility(FlankTurns > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

// Icons must be hit-testable to show their tooltips
void UUnitTeamSlot::ShowIcon(UImage* Icon, const bool bVisible)
{
	Icon->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

FText UUnitTeamSlot::EffectsTooltip(const FUnitEffectSummary& Effects)
{
	if (Effects.bPositive && Effects.bNegative)
	{
		return LOCTEXT("MixedEffectsTooltip", "Beneficial and harmful effects");
	}
	return Effects.bPositive ? LOCTEXT("PositiveEffectsTooltip", "Beneficial effects")
	                         : LOCTEXT("NegativeEffectsTooltip", "Harmful effects");
}

#undef LOCTEXT_NAMESPACE
