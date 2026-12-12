#pragma once
#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Components/GridDataManager.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridMovementService.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridTargetingService.h"
#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "Misc/AutomationTest.h"

// Boards are indexed [Row][Col] exactly like FTacCoordinates: row 0 on top, cols 0 and 4 are flanks,
// the mover's side (attacker) sits at the bottom.
namespace KbsMovementTest
{
    enum class ECell : uint8
    {
        Empty,   // {}
        M,       // single-cell mover
        M2,      // two-cell mover, written in both of its cells (once when collapsed on a flank)
        A,       // single-cell ally
        A2,      // two-cell ally
        E,       // enemy
        X,       // expected destination (reach expectations only)
        To,      // commanded empty cell (move commands only)
        ToA,     // commanded cell holding a single-cell ally (move commands only)
    };
    using enum ECell;

    struct FBoard
    {
        ECell Cells[FGridConstants::GridSize][FGridConstants::GridSize] = {};
    };

    struct FBoards
    {
        FBoard Ground;
        FBoard Air;

        const FBoard& Get(ETacGridLayer Layer) const { return Layer == ETacGridLayer::Ground ? Ground : Air; }
        FBoard& Get(ETacGridLayer Layer) { return Layer == ETacGridLayer::Ground ? Ground : Air; }
    };

    // Deliberately different, so a case shows which was applied; both above the air discounts
    inline constexpr int32 EntranceDelay = 5;
    inline constexpr int32 RearDelay = 3;

    enum class EAllyStatus : uint8 { Free, Pinned, TurnBlocked, FlankDelayed };

    inline constexpr ETacGridLayer Layers[] = { ETacGridLayer::Ground, ETacGridLayer::Air };

    template <typename F>
    void ForEachCell(F&& Visit)
    {
        for (const ETacGridLayer Layer : Layers)
            for (int32 Row = 0; Row < FGridConstants::GridSize; ++Row)
                for (int32 Col = 0; Col < FGridConstants::GridSize; ++Col)
                    Visit(FTacCoordinates(Row, Col, Layer));
    }

    inline ECell At(const FBoards& Boards, const FTacCoordinates& Cell)
    {
        return Boards.Get(Cell.Layer).Cells[Cell.Row][Cell.Col];
    }

    inline FString ToText(const FBoards& Boards)
    {
        static const TCHAR* Names[] = { TEXT("."), TEXT("M"), TEXT("M2"), TEXT("A"), TEXT("A2"), TEXT("E"),
                                        TEXT("X"), TEXT("To"), TEXT("ToA") };
        FString Text;
        for (const ETacGridLayer Layer : Layers)
        {
            Text += Layer == ETacGridLayer::Ground ? TEXT("\nGround:") : TEXT("\nAir:");
            for (int32 Row = 0; Row < FGridConstants::GridSize; ++Row)
            {
                Text += TEXT("\n  ");
                for (int32 Col = 0; Col < FGridConstants::GridSize; ++Col)
                    Text += FString::Printf(TEXT("%-4s"), Names[static_cast<int32>(Boards.Get(Layer).Cells[Row][Col])]);
            }
        }
        return Text;
    }

    inline bool SameBoards(const FBoards& Lhs, const FBoards& Rhs)
    {
        bool bSame = true;
        ForEachCell([&](const FTacCoordinates& Cell) { bSame &= At(Lhs, Cell) == At(Rhs, Cell); });
        return bSame;
    }

    // The units a board describes, without expectation and command markers
    inline FBoards Occupancy(const FBoards& Setup)
    {
        FBoards Result = Setup;
        ForEachCell([&](const FTacCoordinates& Cell)
        {
            ECell& Marker = Result.Get(Cell.Layer).Cells[Cell.Row][Cell.Col];
            if (Marker == ToA) Marker = A;
            else if (Marker == To || Marker == X) Marker = Empty;
        });
        return Result;
    }

    // A throwaway world holding a real grid populated from boards. BeginPlay never runs.
    class FBoardFixture
    {
    public:
        explicit FBoardFixture(const FBoards& Setup, EAllyStatus AllyStatus = EAllyStatus::Free)
        {
            World = UWorld::CreateWorld(EWorldType::Game, false);
            GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

            ATacBattleGrid* Grid = World->SpawnActor<ATacBattleGrid>();
            const FObjectPropertyBase* ConfigProperty =
                FindFProperty<FObjectPropertyBase>(ATacBattleGrid::StaticClass(), TEXT("Config"));
            checkf(ConfigProperty, TEXT("ATacBattleGrid::Config was renamed"));
            ConfigProperty->SetObjectPropertyValue_InContainer(Grid, NewObject<UGridConfig>());

            Data = Grid->GetDataManager();
            Data->Initialize(Grid);
            Targeting = NewObject<UTacGridTargetingService>(Grid);
            Targeting->Initialize(Data);
            Movement = NewObject<UTacGridMovementService>(Grid);
            Movement->Initialize(Data);

            Populate(Setup, AllyStatus);
            // Catches boards that cannot exist as written, e.g. a two-cell unit marked in only one cell
            checkf(SameBoards(Snapshot(), Occupancy(Setup)), TEXT("Board setup reads back differently:%s"),
                *ToText(Snapshot()));
        }

        ~FBoardFixture()
        {
            GEngine->DestroyWorldContext(World);
            World->DestroyWorld(false);
        }

        FBoardFixture(const FBoardFixture&) = delete;
        FBoardFixture& operator=(const FBoardFixture&) = delete;

        // Current occupancy, in board markers
        FBoards Snapshot() const
        {
            FBoards Result;
            ForEachCell([&](const FTacCoordinates& Cell)
            {
                if (const AUnit* Unit = Data->GetUnit(Cell))
                    Result.Get(Cell.Layer).Cells[Cell.Row][Cell.Col] = Markers.FindChecked(Unit);
            });
            return Result;
        }

        UTacGridTargetingService& GetTargeting() const { return *Targeting; }
        UTacGridMovementService& GetMovement() const { return *Movement; }
        AUnit& GetMover() const { return *Mover; }

        bool IsAnyAllyFlankDelayed() const
        {
            for (const auto& [Unit, Marker] : Markers)
                if (Unit != Mover && (Marker == A || Marker == A2) && Unit->GetStats().Status.IsFlankDelayed())
                    return true;
            return false;
        }

    private:
        void Populate(const FBoards& Setup, EAllyStatus AllyStatus)
        {
            const FBoards Units = Occupancy(Setup);
            // Bottom-up, so a two-cell attacker is placed at its primary cell before its extra cell is visited
            for (const ETacGridLayer Layer : Layers)
                for (int32 Row = FGridConstants::GridSize - 1; Row >= 0; --Row)
                    for (int32 Col = 0; Col < FGridConstants::GridSize; ++Col)
                    {
                        const FTacCoordinates Cell(Row, Col, Layer);
                        if (At(Units, Cell) != Empty && !Data->GetUnit(Cell))
                            Spawn(At(Units, Cell), Cell, AllyStatus);
                    }
        }

        void Spawn(ECell Marker, const FTacCoordinates& Cell, EAllyStatus AllyStatus)
        {
            UUnitDefinition* Definition = NewObject<UUnitDefinition>();
            Definition->UnitSize = (Marker == M2 || Marker == A2) ? 2 : 1;
            Definition->FlankArrivalDelay = EntranceDelay;
            Definition->FlankAdvanceDelay = RearDelay;

            const ETeamSide Side = Marker == E ? ETeamSide::Defender : ETeamSide::Attacker;
            AUnit* Unit = Data->SpawnUnit(AUnit::StaticClass(), Definition, Cell, Data->GetTeamBySide(Side));
            checkf(Unit, TEXT("Board setup: cannot place a unit at [%d,%d]"), Cell.Row, Cell.Col);
            Markers.Add(Unit, Marker);

            if (Marker == M || Marker == M2)
            {
                checkf(!Mover, TEXT("Board setup: more than one mover (is a two-cell mover aligned correctly?)"));
                Mover = Unit;
            }
            else if (Marker == A || Marker == A2)
            {
                FUnitStatusContainer& Status = Unit->GetStats().Status;
                switch (AllyStatus)
                {
                case EAllyStatus::Free: break;
                case EAllyStatus::Pinned: Status.Pin(FGuid::NewGuid()); break;
                case EAllyStatus::TurnBlocked: Status.BlockTurn(FGuid::NewGuid()); break;
                case EAllyStatus::FlankDelayed: Status.SetFlankDelay(1); break;
                }
            }
        }

        UWorld* World = nullptr;
        UGridDataManager* Data = nullptr;
        UTacGridTargetingService* Targeting = nullptr;
        UTacGridMovementService* Movement = nullptr;
        AUnit* Mover = nullptr;
        TMap<const AUnit*, ECell> Markers;
    };
}
