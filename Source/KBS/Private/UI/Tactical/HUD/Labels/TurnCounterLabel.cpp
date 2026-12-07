#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void UTurnCounterLabel::NativeConstruct()
{
	Super::NativeConstruct();
	ToggleButton->OnClicked.AddDynamic(this, &UTurnCounterLabel::HandleToggleClicked);

	// Get TurnSubsystem and bind to OnRoundStart
	if (UWorld* World = GetWorld())
	{
		TurnSubsystem = World->GetSubsystem<UTacTurnSubsystem>();
		if (TurnSubsystem)
		{
			TurnSubsystem->OnRoundStart.AddDynamic(this, &UTurnCounterLabel::OnRoundStarted);
			Refresh(); // Initial display
		}
	}
}

void UTurnCounterLabel::NativeDestruct()
{
	ToggleButton->OnClicked.RemoveDynamic(this, &UTurnCounterLabel::HandleToggleClicked);

	// Unbind from TurnSubsystem
	if (TurnSubsystem)
	{
		TurnSubsystem->OnRoundStart.RemoveDynamic(this, &UTurnCounterLabel::OnRoundStarted);
		TurnSubsystem = nullptr;
	}

	Super::NativeDestruct();
}

void UTurnCounterLabel::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UTurnCounterLabel: HUD visual definition is null"));
	HudVisual = InHudVisual;
	Explanation->SetText(HudVisual->TurnQueue.TurnCaption);
}

void UTurnCounterLabel::SetCollapsed(const bool bCollapsed)
{
	checkf(HudVisual, TEXT("UTurnCounterLabel: SetStyle must precede SetCollapsed"));
	ToggleGlyph->SetText(bCollapsed ? HudVisual->TurnQueue.ExpandGlyph : HudVisual->TurnQueue.CollapseGlyph);
}

void UTurnCounterLabel::HandleToggleClicked()
{
	OnToggleClicked.Broadcast();
}

void UTurnCounterLabel::OnRoundStarted(int32 Turn)
{
	Refresh();
}

void UTurnCounterLabel::Refresh()
{
	if (!TurnSubsystem || !TurnNumber) return;

	int32 CurrentRound = TurnSubsystem->GetCurrentRound();
	TurnNumber->SetText(FText::AsNumber(CurrentRound));

	// Call BP hook for custom styling
	BP_OnTurnUpdated(CurrentRound);
}
