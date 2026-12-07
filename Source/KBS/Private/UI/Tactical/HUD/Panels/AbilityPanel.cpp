#include "UI/Tactical/HUD/Panels/AbilityPanel.h"
#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "GameplayTypes/AbilityTypes.h"
#include "Components/HorizontalBox.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"

namespace
{
	const TCHAR* DefaultSlotHotkeys[] = {TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5")};
	const TCHAR* OptionalSlotHotkeys[] = {TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R"), TEXT("T")};
}

void UAbilityPanel::NativeConstruct()
{
	Super::NativeConstruct();

	checkf(AttackSlot && MoveSlot && WaitSlot && DefendSlot && FleeSlot, TEXT("Default ability slots not bound in AbilityPanel"));
	checkf(OptionalAbilitiesContainer, TEXT("OptionalAbilitiesContainer not bound in AbilityPanel"));
	checkf(ActiveAbilitySlotsContainer, TEXT("ActiveAbilitySlotsContainer not bound in AbilityPanel"));
	checkf(SpellbookContainer && SpellbookButton && SpellbookSpellSlot, TEXT("Spellbook widgets not bound in AbilityPanel"));
	checkf(TipPanel && TipBox && MainRow, TEXT("TipPanel, TipBox or MainRow not bound in AbilityPanel"));
	static_assert(UE_ARRAY_COUNT(OptionalSlotHotkeys) == MAX_ACTIVE_ABILITY_SLOTS);
	static_assert(UE_ARRAY_COUNT(DefaultSlotHotkeys) == static_cast<int32>(EDefaultAbilitySlot::Count));
	checkf(ActiveAbilitySlotClass, TEXT("ActiveAbilitySlotClass not set in AbilityPanel"));

	TArray<UActiveAbilitySlot*> DefaultSlots = GetDefaultSlots();
	for (int32 i = 0; i < DefaultSlots.Num(); ++i)
	{
		BindSlot(DefaultSlots[i]);
		DefaultSlots[i]->SetHotkeyLabel(FText::FromString(DefaultSlotHotkeys[i]));
	}

	SpellbookButton->OnClicked.AddDynamic(this, &UAbilityPanel::OnSpellbookButtonClicked);
}

void UAbilityPanel::NativeDestruct()
{
	BattleBindings.Reset();
	UnitBindings.Reset();

	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		DefaultSlot->OnClicked.RemoveAll(this);
		DefaultSlot->OnHoverChanged.RemoveAll(this);
	}
	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		AASlot->OnClicked.RemoveAll(this);
		AASlot->OnHoverChanged.RemoveAll(this);
	}
	SpellbookButton->OnClicked.RemoveDynamic(this, &UAbilityPanel::OnSpellbookButtonClicked);

	Super::NativeDestruct();
}

void UAbilityPanel::Init(const FTacticalHudContext& Context)
{
	TipPanel->SetMinimized(Context.Visual->AbilityTip.bCollapsedByDefault);

	// Init reruns when the HUD is re-constructed
	ActiveAbilitySlotsContainer->ClearChildren();
	ActiveAbilitySlots.Reset(MAX_ACTIVE_ABILITY_SLOTS);
	for (int32 i = 0; i < MAX_ACTIVE_ABILITY_SLOTS; ++i)
	{
		UActiveAbilitySlot* AASlot = CreateWidget<UActiveAbilitySlot>(this, ActiveAbilitySlotClass);
		ActiveAbilitySlotsContainer->AddChild(AASlot);
		BindSlot(AASlot);
		AASlot->SetHotkeyLabel(FText::FromString(OptionalSlotHotkeys[i]));
		ActiveAbilitySlots.Add(AASlot);
	}

	Battle = Context.ViewModels->GetBattle();
	BattleBindings.Reset();
	BattleBindings.Bind(Battle, UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit, this, &ThisClass::HandleCurrentUnitChanged);
}

void UAbilityPanel::BindSlot(UActiveAbilitySlot* AbilitySlot)
{
	AbilitySlot->OnClicked.AddUObject(this, &UAbilityPanel::ForwardRequest);
	AbilitySlot->OnHoverChanged.AddUObject(this, &UAbilityPanel::HandleSlotHover);
}

void UAbilityPanel::HandleCurrentUnitChanged()
{
	UnitBindings.Reset();

	UUnitViewModel* CurrentUnit = Battle->GetCurrentUnit();
	ShownUnit = CurrentUnit && CurrentUnit->IsAlly() ? CurrentUnit : nullptr;
	if (!ShownUnit)
	{
		ShowNoUnit();
		return;
	}

	TArray<UActiveAbilitySlot*> DefaultSlots = GetDefaultSlots();
	for (int32 i = 0; i < DefaultSlots.Num(); ++i)
	{
		DefaultSlots[i]->SetAbility(ShownUnit->GetDefaultAbility(static_cast<EDefaultAbilitySlot>(i)));
	}

	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::OptionalAbilities, this, &ThisClass::HandleOptionalAbilitiesChanged);
	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::Spellbook, this, &ThisClass::HandleSpellbookChanged);
	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::EquippedAbility, this, &ThisClass::HandleEquippedAbilityChanged);
	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::LastSpell, this, &ThisClass::HandleLastSpellChanged);
}

void UAbilityPanel::ShowNoUnit()
{
	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		DefaultSlot->SetAbility(nullptr);
	}
	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		AASlot->SetAbility(nullptr);
	}
	SpellbookContainer->SetVisibility(ESlateVisibility::Collapsed);
	OptionalAbilitiesContainer->SetVisibility(ESlateVisibility::Collapsed);
	SpellbookSpellSlot->Clear();
	TipPanel->Clear();
}

void UAbilityPanel::HandleOptionalAbilitiesChanged()
{
	const TArray<TObjectPtr<UAbilityViewModel>>& Abilities = ShownUnit->GetOptionalAbilities();
	if (Abilities.Num() > MAX_ACTIVE_ABILITY_SLOTS)
	{
		UE_LOG(LogTemp, Warning, TEXT("AbilityPanel: Unit has %d available active abilities, but only %d slots available. Showing first %d."),
			Abilities.Num(), MAX_ACTIVE_ABILITY_SLOTS, MAX_ACTIVE_ABILITY_SLOTS);
	}

	for (int32 i = 0; i < MAX_ACTIVE_ABILITY_SLOTS; ++i)
	{
		ActiveAbilitySlots[i]->SetAbility(Abilities.IsValidIndex(i) ? Abilities[i].Get() : nullptr);
	}
	OptionalAbilitiesContainer->SetVisibility(Abilities.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	FitTipToSlots();
}

void UAbilityPanel::HandleSpellbookChanged()
{
	SpellbookContainer->SetVisibility(ShownUnit->GetSpellbook().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	FitTipToSlots();
}

void UAbilityPanel::HandleEquippedAbilityChanged()
{
	ShowEquippedInTip();
}

void UAbilityPanel::HandleLastSpellChanged()
{
	if (const UAbilityViewModel* LastSpell = ShownUnit->GetLastSpell())
	{
		SpellbookSpellSlot->SetupFromViewModel(LastSpell);
		return;
	}
	SpellbookSpellSlot->Clear();
}

TArray<UActiveAbilitySlot*> UAbilityPanel::GetDefaultSlots() const
{
	// EDefaultAbilitySlot order
	return {AttackSlot, MoveSlot, WaitSlot, DefendSlot, FleeSlot};
}

void UAbilityPanel::OnSpellbookButtonClicked()
{
	checkf(ShownUnit, TEXT("Spellbook clicked without a shown unit"));
	OnSpellbookRequested.Broadcast(ShownUnit);
}

void UAbilityPanel::ForwardRequest(UAbilityViewModel* Ability)
{
	OnAbilityRequested.Broadcast(Ability);
}

void UAbilityPanel::HandleSlotHover(UAbilityViewModel* Ability)
{
	if (Ability)
	{
		TipPanel->ShowAbility(Ability);
		return;
	}
	ShowEquippedInTip();
}

void UAbilityPanel::ShowEquippedInTip()
{
	if (ShownUnit && ShownUnit->GetEquippedAbility())
	{
		TipPanel->ShowAbility(ShownUnit->GetEquippedAbility());
	}
	else
	{
		TipPanel->Clear();
	}
}

void UAbilityPanel::FitTipToSlots()
{
	MainRow->ForceLayoutPrepass();
	TipBox->SetWidthOverride(MainRow->GetDesiredSize().X);
}
