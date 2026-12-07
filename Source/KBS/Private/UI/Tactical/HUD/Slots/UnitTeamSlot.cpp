#include "UI/Tactical/HUD/Slots/UnitTeamSlot.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Tactical/Controller/TacticalGameController.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/UnitActState.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UUnitTeamSlot::NativeConstruct()
{
	Super::NativeConstruct();
	DotOverlay->SetVisibility(ESlateVisibility::Collapsed);
}

void UUnitTeamSlot::NativeDestruct()
{
	Clear();
	Super::NativeDestruct();
}

void UUnitTeamSlot::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UUnitTeamSlot: HUD visual definition is null"));
	HudVisual = InHudVisual;

	const FStatusIndicatorStyle& Status = HudVisual->StatusIndicators;
	checkf(HudVisual->EffectSemaphore.Icon && Status.DefendingIcon && Status.WaitingIcon,
		TEXT("UUnitTeamSlot: indicator icons are not set in the HUD visual definition"));

	PortraitMaterial = UnitPortrait::Bind(Portrait, HudVisual, this);
	EffectSemaphore->SetBrushFromTexture(HudVisual->EffectSemaphore.Icon);
	DefendingIcon->SetBrushFromTexture(Status.DefendingIcon);
	DefendingIcon->SetColorAndOpacity(Status.IconColor);
	WaitingIcon->SetBrushFromTexture(Status.WaitingIcon);
	WaitingIcon->SetColorAndOpacity(Status.IconColor);
	FlankDelayText->SetColorAndOpacity(FSlateColor(Status.FlankDelayColor));
}

void UUnitTeamSlot::SetupUnit(AUnit* InUnit)
{
	check(InUnit);
	checkf(HudVisual, TEXT("UUnitTeamSlot: SetStyle must precede SetupUnit"));

	Unbind();

	BoundUnit = InUnit;
	TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	GridSubsystem = GetWorld()->GetSubsystem<UTacGridSubsystem>();
	checkf(TurnSubsystem && GridSubsystem, TEXT("UUnitTeamSlot: tactical subsystems not found"));

	InUnit->OnHealthChanged.AddDynamic(this, &UUnitTeamSlot::OnUnitHealthChange);
	InUnit->OnUnitDied.AddDynamic(this, &UUnitTeamSlot::OnUnitDied);
	InUnit->OnUnitStatusChanged.AddDynamic(this, &UUnitTeamSlot::OnUnitStatusChanged);
	InUnit->OnUnitStatsModified.AddDynamic(this, &UUnitTeamSlot::OnUnitStatsModified);
	InUnit->EffectManager->OnActiveEffectsChanged.AddDynamic(this, &UUnitTeamSlot::OnEffectsChanged);
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UUnitTeamSlot::OnTurnEvent);
	TurnSubsystem->OnTurnEnd.AddDynamic(this, &UUnitTeamSlot::OnTurnEvent);

	Refresh();
	SetVisibility(ESlateVisibility::Visible);
}

void UUnitTeamSlot::Unbind()
{
	AUnit* Unit = BoundUnit.Get();
	if (!Unit)
	{
		return;
	}
	Unit->OnHealthChanged.RemoveDynamic(this, &UUnitTeamSlot::OnUnitHealthChange);
	Unit->OnUnitDied.RemoveDynamic(this, &UUnitTeamSlot::OnUnitDied);
	Unit->OnUnitStatusChanged.RemoveDynamic(this, &UUnitTeamSlot::OnUnitStatusChanged);
	Unit->OnUnitStatsModified.RemoveDynamic(this, &UUnitTeamSlot::OnUnitStatsModified);
	Unit->EffectManager->OnActiveEffectsChanged.RemoveDynamic(this, &UUnitTeamSlot::OnEffectsChanged);
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UUnitTeamSlot::OnTurnEvent);
	TurnSubsystem->OnTurnEnd.RemoveDynamic(this, &UUnitTeamSlot::OnTurnEvent);
}

void UUnitTeamSlot::Clear()
{
	Unbind();
	BoundUnit = nullptr;
	SetVisibility(ESlateVisibility::Collapsed);
}

FReply UUnitTeamSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		if (AUnit* Unit = BoundUnit.Get())
		{
			UTacticalHUD* TacticalHUD = GetTacticalHUD();
			check(TacticalHUD);
			TacticalHUD->ShowUnitDetailsPopup(Unit);
			return FReply::Handled();
		}
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitTeamSlot::OnUnitHealthChange(AUnit* Owner, int32 NewHealth)
{
	Refresh();
	BP_OnUnitDamaged();
}

void UUnitTeamSlot::OnUnitDied(AUnit* Unit)
{
	Refresh();
	BP_OnUnitDied();
}

void UUnitTeamSlot::OnUnitStatusChanged(AUnit* Unit, EUnitStatus Status) { Refresh(); }
void UUnitTeamSlot::OnUnitStatsModified(AUnit* Unit, FUnitCoreStats& Stats) { Refresh(); }
void UUnitTeamSlot::OnEffectsChanged() { Refresh(); }
void UUnitTeamSlot::OnTurnEvent(AUnit* Unit) { Refresh(); }

void UUnitTeamSlot::Refresh()
{
	const AUnit* Unit = BoundUnit.Get();
	checkf(Unit, TEXT("UUnitTeamSlot: refresh without a bound unit"));

	Name->SetText(FText::FromString(Unit->GetDisplayData().UnitName));

	RefreshPortrait();
	RefreshFrame();
	RefreshHealth();
	RefreshEffects();
	RefreshStatusIcons();
	RefreshWardsAndFlank();
}

void UUnitTeamSlot::RefreshPortrait()
{
	// Enemy portraits are mirrored to look towards the player's side
	const AUnit* Unit = BoundUnit.Get();
	const bool bEnemy = Unit->GetTeamSide() != GridSubsystem->GetPlayerTeam()->GetTeamSide();
	UnitPortrait::Apply(Portrait, PortraitMaterial, UnitPortrait::FromUnit(Unit, bEnemy));
}

void UUnitTeamSlot::RefreshFrame()
{
	const FMedallionStyle& Medallion = HudVisual->Medallion;
	FLinearColor FrameColor;
	switch (UnitActState::Resolve(BoundUnit.Get(), TurnSubsystem->GetTurnState(BoundUnit.Get())))
	{
	case EMedallionActState::CannotAct: FrameColor = Medallion.CannotActColor; break;
	case EMedallionActState::Acted:     FrameColor = Medallion.ActedColor; break;
	case EMedallionActState::CanAct:    FrameColor = Medallion.CanActColor; break;
	default: checkNoEntry(); return;
	}
	Frame->SetColorAndOpacity(FrameColor);
}

void UUnitTeamSlot::RefreshHealth()
{
	const AUnit* Unit = BoundUnit.Get();
	const FHealthOverlayStyle& Style = HudVisual->HealthOverlay;

	// Lost health grows the overlay from the bottom up
	float OverlayFill = 1.0f;
	FLinearColor OverlayColor = Style.DeadColor;
	if (!Unit->IsDead())
	{
		const FUnitHealth& Health = Unit->GetStats().Health;
		const float HealthRatio = static_cast<float>(Health.GetCurrent()) / FMath::Max(1, Health.GetMaximum());
		OverlayFill = 1.0f - FMath::Clamp(HealthRatio, 0.0f, 1.0f);
		OverlayColor = Style.AliveColor;
	}

	FWidgetTransform Transform;
	Transform.Scale = FVector2D(1.0f, OverlayFill);
	HPOverlay->SetRenderTransform(Transform);
	HPOverlay->SetRenderTransformPivot(FVector2D(0.5f, 1.0f));
	HPOverlay->SetColorAndOpacity(OverlayColor);
}

void UUnitTeamSlot::RefreshEffects()
{
	bool bPositive = false;
	bool bNegative = false;
	for (const UBattleEffect* Effect : BoundUnit->EffectManager->GetActiveEffects())
	{
		bPositive |= Effect->GetPolarity() == EEffectPolarity::Positive;
		bNegative |= Effect->GetPolarity() == EEffectPolarity::Negative;
	}

	const TOptional<FLinearColor> Color = HudVisual->EffectSemaphore.ColorFor(bPositive, bNegative);
	if (Color)
	{
		EffectSemaphore->SetColorAndOpacity(*Color);
	}
	ShowIcon(EffectSemaphore, Color.IsSet());
}

void UUnitTeamSlot::RefreshStatusIcons()
{
	ShowIcon(DefendingIcon, BoundUnit->GetStats().Status.IsDefending());
	ShowIcon(WaitingIcon, TurnSubsystem->HasWaited(BoundUnit.Get()));
}

void UUnitTeamSlot::RefreshWardsAndFlank()
{
	const FUnitCoreStats& Stats = BoundUnit->GetStats();
	const FStatusIndicatorStyle& Style = HudVisual->StatusIndicators;

	const bool bHasWards = Stats.Defense.Wards.GetWards().Num() > 0;
	WardDot->SetColorAndOpacity(Style.WardColor);
	ShowIcon(WardDot, bHasWards);

	const int32 FlankTurns = Stats.Status.FlankTurnsLeft();
	FlankDelayText->SetText(FText::AsNumber(FlankTurns));
	FlankDelayText->SetVisibility(FlankTurns > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UUnitTeamSlot::ShowIcon(UImage* Icon, const bool bVisible)
{
	Icon->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

UTacticalHUD* UUnitTeamSlot::GetTacticalHUD() const
{
	const ATacticalGameController* TacticalController = Cast<ATacticalGameController>(GetOwningPlayer());
	checkf(TacticalController, TEXT("UUnitTeamSlot: owner is not a TacticalGameController"));
	return TacticalController->GetTacticalHUD();
}
