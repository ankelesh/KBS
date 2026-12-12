#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "TurnQueueTypes.generated.h"

USTRUCT(BlueprintType)
struct KBS_API FTurnQueueConfig
{
	GENERATED_BODY()

	// Whether the queue starts collapsed; the player toggles it with the turn counter button
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bCollapsedByDefault = false;

	// Caption above the turn number
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText TurnCaption = NSLOCTEXT("KBS", "TurnQueueTurnCaption", "Turn");

	// Glyphs under the turn number: shown while the queue is expanded / collapsed
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText CollapseGlyph = NSLOCTEXT("KBS", "TurnQueueCollapse", "^");

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ExpandGlyph = NSLOCTEXT("KBS", "TurnQueueExpand", "v");
};

// Look and defaults of the turn queue panel. Lives in the HUD visual definition.
USTRUCT(BlueprintType)
struct KBS_API FTurnQueueStyle
{
	GENERATED_BODY()

	// Whether the queue starts collapsed; the player toggles it with the turn counter button
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bCollapsedByDefault = false;

	// Card behind the turn number and collapse glyph
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FSlateBrush TurnLabelBrush;

	// Frame of the unit whose turn it is
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor CurrentUnitFrameColor = FLinearColor(0.94f, 0.61f, 0.11f, 1.0f);

	// Frame of the player's units in the queue
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor AllyFrameColor = FLinearColor(0.3f, 0.7f, 0.35f, 1.0f);

	// Frame of the opposing units in the queue
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor EnemyFrameColor = FLinearColor(0.8f, 0.3f, 0.28f, 1.0f);

	// Initiative number on queue slots
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor InitiativeColor = FLinearColor::White;

	// Caption above the turn number
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText TurnCaption = NSLOCTEXT("KBS", "TurnQueueTurnCaption", "Turn");

	// Glyphs under the turn number: shown while the queue is expanded / collapsed
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText CollapseGlyph = NSLOCTEXT("KBS", "TurnQueueCollapse", "^");

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText ExpandGlyph = NSLOCTEXT("KBS", "TurnQueueExpand", "v");
};
