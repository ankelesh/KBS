# KBS: unified flank rules (`FFlankRules`)

**Superseded 2026-12-12 by `flank_mechanics_plan.md`** (additive pricing, air discounts). Kept for history.

Supersedes the step 1 decision in `flank_refactor_plan.md` (delay depends on the cell the unit moves FROM). New rule: the price depends on the DESTINATION cell.

## Goal
Flank cost is attached to the position, not to the route. The entrance hits the "wall"; the rear hits the backline and always costs more. Knowledge about flanks lives in one place, and the rest of the code asks it.

## Rules (decided 2026-12-12)
Cell role: `None`, `Entrance`, `Rear`. `A` = `FlankArrivalDelay`, `R` = `FlankAdvanceDelay` (R > A).

| From -> To | Delay |
|---|---|
| ground -> Entrance (columns 1/3, any row) | A |
| ground -> Rear (only from the cell beside the entrance) | R |
| Entrance -> Rear | R (full, not R - A; a later balance lever) |
| Rear -> Entrance | none; the current delay is left unchanged |
| flank -> normal cell | cleared to 0 |
| `AnyToAny`, air layer, swap, `TeleportUnit`, `PushUnitToCell` | no delay applied |

A delayed unit cannot move (`PassesFlankGate` in `MovementAbility`), so Rear -> Entrance only happens after the delay expired. The delay stays 0.

## Rules for the agent
- Grep `Source/` first: `IsFlankDelayed`, `IncursFlankDelay`, `GetFlankDelay`, `IsEntranceCell`, `IsEntranceAvailable`, `IsRearAvailable`, `GetAvailableFlankCell`, `GetEntranceBlockedCell`, `AppendFlankCells`. If the code differs from the plan, report it.
- Steps in order, the project builds after each; one commit per step after PIE confirmation; the plan file is updated in the same commit.
- Behaviour between steps 2 and 5 does not change except where stated. No extra refactoring.
- Do not touch `.uasset`. Do not rename `FlankArrivalDelay` / `FlankAdvanceDelay` (asset values would be lost without CoreRedirects); only change the meaning of `FlankAdvanceDelay`: the rear price.

## Steps

### 1. `FFlankRules` and truth table
- New `GameplayTypes/FlankRules.h/.cpp` (next to `FlankCellDefinitions`).
- `enum class EFlankRole { None, Entrance, Rear }`, `RoleOf(FTacCoordinates)`.
- `int32 DelayFor(const UUnitDefinition&, From, To, EMovementPattern)`: 0 when no delay, otherwise A or R per the table.
- `bool IncursDelay(From, To, Pattern)`, if needed separately from the value (clearing is only needed when leaving a flank).
- `KBSTests` test: truth table of from-role x to-role x pattern x layer, no board.
- Leave the old code alone for now.

### 2. Movement
- `UTacGridMovementService::MoveUnit` calls `FFlankRules`; delete `IncursFlankDelay` and `AUnit::GetFlankDelay`.
- Rear -> Entrance: leave the delay alone (neither clear nor set).
- New behaviour: ground -> Rear from the cell beside the entrance costs R, not A. Update `Flank_BesideEntrance_ToRear_Delayed`.
- Rename the board test `Flank_RearToEntrance_Delayed` to `Flank_RearToEntrance_KeepsDelay` (expected 0).
- Bring the contract comment in `TacGridMovementService.h` in line with the table.

### 3. Reachable flank cells
- `FFlankRules::ReachableFlankCells(From, Team)` replaces `GetAvailableFlankCell` + `UTacGridTargetingService::AppendFlankCells`.
- Do not return flank cells occupied by a unit; same semantics as now (direct rear only beside the entrance).
- Delete `IsEntranceAvailable` and `IsRearAvailable` (the names mislead; `IsRearAvailable` has the same body as `IsEntranceCell`).

### 4. Blocked entrance target
- `FFlankRules::BlockedTarget(Cell)` replaces `GetEntranceBlockedCell`; the calls in `GetClosestEnemyCells` and `CanTargetClosestCell` go through it.

### 5. "Blocked by flank" queries
- `AUnit::IsFlankLocked()` (or a status container method): the single point for "flanking and cannot do ordinary things".
- Replace `IsFlankDelayed()` in: `TacGridTargetingService` (x2), `TacGridQueryPredicates` (x2), `FleeAbility`, `PassesFlankGate`, `UnitActState`.
- `DamageCalculation`: `IsMeleeBlockedByFlank` stays the single point for combat; the `bOnFlank` bonus (line 65) uses the same query.
- Closes the DRY item in `flank_review_A.md`.

### 6. Cleanup
- Remove what is unused from `FlankCellDefinitions` (keep the cell definitions and constants).
- Run all flank tests, update `task_recheck_plan.md` (the 9 runtime checks) to the new table.
- Close the remaining items of `flank_review_A.md`: swap path (comment), `UnitActState` with `bUsableWhileFlanking`, `UnitAbility.cpp:269`.

## Risks and questions
- Balance: R and A in the unit assets were set for the old scheme (rear cheap from the entrance). After step 2 a direct jump to the rear gets more expensive; check the values in PIE.
- `FlankAdvanceDelay` in assets may be less than or equal to `FlankArrivalDelay`: check via `ue-asset-tools` (read only) before step 2.
- No UCLASS/USTRUCT changes, no editor restart needed.
