#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/TeamConstants.h"
#include "GameplayTypes/GridCoordinates.h"
#include "TacticalBattleSetup.generated.h"

class UUnitDefinition;

// Team-local placement, independent of the side the team ends up on.
USTRUCT()
struct FBattleUnitPlacement
{
	GENERATED_BODY()

	static constexpr int32 Lanes = FGridConstants::TeamLanes;
	static constexpr int32 Ranks = FGridConstants::TeamRanks;
	static constexpr int32 FrontRank = 0;
	static constexpr int32 RearRank = 1;
	static_assert(Ranks == RearRank + 1, "Front/Rear rank constants assume a two-rank deployment area");
	// Columns 0 and 4 are flanks and cannot be deployed to.
	static constexpr int32 FirstLaneCol = 1;

	UPROPERTY() TObjectPtr<UUnitDefinition> Definition;
	UPROPERTY() int32 Lane = 0;
	UPROPERTY() int32 Rank = 0; // a 2-cell unit is anchored in the front rank and extends rearwards
	UPROPERTY() ETacGridLayer Layer = ETacGridLayer::Ground;

	// Teams face each other across the center row: Attacker holds the low rows, Defender the high ones.
	FTacCoordinates ToGridCoordinates(ETeamSide Side) const
	{
		const int32 TowardsRear = Side == ETeamSide::Attacker ? -1 : 1;
		const int32 FrontRow = FGridConstants::CenterRow + TowardsRear;
		return FTacCoordinates(FrontRow + Rank * TowardsRear, FirstLaneCol + Lane, Layer);
	}
};

USTRUCT()
struct FTacticalBattleSetup
{
	GENERATED_BODY()
	UPROPERTY() TArray<FBattleUnitPlacement> AttackerUnits;
	UPROPERTY() TArray<FBattleUnitPlacement> DefenderUnits;
	UPROPERTY() ETeamSide AIControlledTeam = ETeamSide::Defender;
	UPROPERTY() FName ReturnLevelName;

	bool IsValid() const { return AttackerUnits.Num() > 0 && DefenderUnits.Num() > 0; }
	ETeamSide GetPlayerTeamSide() const
	{
		return AIControlledTeam == ETeamSide::Attacker ? ETeamSide::Defender : ETeamSide::Attacker;
	}
};
