# KBS: flank mechanics refactor (additive pricing and air discounts)

Source: `flank_mechanics_spec.md`. Written 2026-12-12 from a read of `Source/` (not built or run; unit assets not inspected).
Supersedes `flank_rules_plan.md` (destination-only pricing). Its `FFlankRules` idea is kept.

## Decided 2026-12-12
- **Adjacent** (for pricing) = orthogonal. A flank cell has two such neighbours: the lane cell in its row and the other flank cell on that side.
- Entrance -> rear is not free (`E`). Rear -> entrance is free.
- A layer change is a separate move. Moving inside the air layer never lands a unit.
- Air flank cells may keep turning units to the centre, provided they give no damage bonus and no delay.

## Already matches the spec (no change)
- Ability gate while delayed, movement included (`PassesFlankGate`).
- Melee blocked both ways for delayed units, ranged and magic allowed.
- +50% after the delay, only through the attacker's damage pipeline.
- Entrance diagonal block, Serve and Protect, two-cell collapse/unfold, delay cleared off the flank.
- Swap, teleport and push are free. A delay of 1 expires on the turn of entry.

## Differences to implement
| # | Required | Current code |
|---|---|---|
| D1 | Ground price depends on adjacency; `O + E` for a distant rear | Entrance and direct rear always cost `FlankArrivalDelay` |
| D2 | Direct rear from the neighbouring lane column, any row | Offered only from the entrance's row, and only if the entrance is free |
| D3 | Air landing costs `max(0, O-3)` / `max(0, E-2)` | Free |
| D4 | Rear -> entrance retreat, remaining delay kept | Not offered; the test `Flank_RearToEntrance_Delayed` should fail (not run) |
| D5 | Wait does not change the delay | `FTurnEndState` ticks on Wait too |
| B1 | Melee never crosses layers | See below |
| B2 | Air flank cells are not flank positions | `bOnFlank` ignores the layer: a unit on an air flank cell gets +50% |
| B3 | A same-layer move stays on its layer | An air unit with an orthogonal or linear pattern is offered *ground* flank cells |

**B1, what the code shows.** `FUnitGridMetadata::DistanceTo` ignores layers, so `SelectWeaponForTarget` accepts a melee weapon against the other layer (counterattacks, reaction attacks, units with melee + ranged). The plain melee target search (`CollectAdjacentCellsIf`, `AdjacentContains`) does stay on one layer by reading, so it does not explain targets being *offered* to a melee-only unit. Reproduce that with a test before fixing.

## Price table
`O` = `FlankArrivalDelay`, `E` = `FlankAdvanceDelay` (names kept, so asset values survive). `N = 3`, `M = 2`.
Entrance = ground flank cell in rows 1/3, rear = rows 0/4, whatever the team.

| From -> To | Added delay |
|---|---|
| ground lane cell, same row -> entrance | 0 |
| ground lane cell, other row -> entrance | `O` |
| ground lane cell, same row -> rear | 0 |
| ground lane cell, other row -> rear | `O + E` |
| entrance -> rear | `E` |
| rear -> entrance | 0 |
| air -> ground flank (any movement pattern) | entrance `max(0, O-N)`, rear `max(0, E-M)` |
| teleport, swap, push, ground `AnyToAny`, any move ending in the air | 0 |
| any -> not a flank position | cleared |

The price is added to any remaining delay (only possible with a flank-usable movement ability).

## Assumptions (correct if wrong)
- The direct rear approach does not need the entrance to be free (spec 4.3).
- Taking off into an air flank cell clears the delay, as taking off into any other cell does today.
- Two-cell fliers still cannot land on a flank (the spec is silent).
- For `PaveesaPassive`, an attacker on the other layer counts as distant.

## Steps
Each step builds, is confirmed in PIE and gets one commit with this file updated.

### 0. Baseline
- Commit the current uncommitted flank work after PIE confirmation.
- Read `FlankArrivalDelay` / `FlankAdvanceDelay` from all unit definitions (`ue-asset-tools`, read only). Compare with spec section 12: infantry 3/3, cavalry 2/3, fast 2/2.
- List which abilities use `FlyChangeLayer` / `RestrictedFlyChangeLayer` and their `DefaultReleasePolicy` (decides whether a landing attack exists).

Read 2026-12-12:
- All 35 unit definitions have `O` = 3, `E` = 3; none carry the cavalry (2/3) or fast (2/2) values of spec section 12.
- `DA_unitChangeLayerAbility` is the only `FlyChangeLayer` ability (`Released`, so no attack on the landing turn). Users: `DA_empire_archmage`, `DA_quemin_recruit`, `DA_quemin_tianti_warden`, `DA_quemin_warrior`. No ability uses `RestrictedFlyChangeLayer`.
- With these values a landing costs 0 at the entrance and 1 at the rear.
- Decided: `DA_empire_horse_archer`, `DA_empire_ratnik`, `DA_empire_vityaz` are standard cavalry (2/3). Assets updated.
- Decided: `DA_empire_emperors_lightning` is fast cavalry (2/2); moved with its definitions to `Units/Empire/Cavalry/`.
- Decided: a two-cell unit moves for free if either of its cells neighbours the target (step 3: take the lowest price over its cells).

### 1. Layer bugs (B1, B2), independent of pricing
Done 2026-12-12: 64 of 65 tests pass (`Flank_RearToEntrance_Delayed` fails until step 4), confirmed in PIE.
- Tests first: air melee against ground and ground melee against air (target search, weapon selection, reaction attack); damage from an air flank cell.
- B1: a target on the other layer is never at melee distance (`DistanceTo`).
- New `GameplayTypes/FlankRules.h/.cpp` with `IsFlankPosition(Cell)` = flank cell on the ground layer.
- B2: use it for the damage bonus, `ServeAndProtectPassive`, the entrance diagonal block and delay clearing.
- `bOnFlank` stays as it is: it drives orientation and two-cell collapse on both layers.

### 2. `FFlankRules` pricing
- `int32 EntryPrice(From, To, Pattern, Ordinary, Extra)`, no unit or asset dependency.
- `AIR_ENTRY_ORDINARY_DISCOUNT = 3`, `AIR_ENTRY_EXTRA_DISCOUNT = 2` in `CombatConstants.h`.
- Table test covering every row above, no board. Nothing calls it yet.

### 3. Movement uses the new price (D1, D3)
Done 2026-12-12: 83 of 84 tests pass (`Flank_RearToEntrance_Free` waits for step 4), prices confirmed in PIE. The same-row rear move test moves to step 4: that cell is not offered until D2.
- `UTacGridMovementService::MoveUnit`: add `EntryPrice` to the remaining delay, clear off a flank position.
- Delete `IncursFlankDelay` and `AUnit::GetFlankDelay`.
- Update the contract comment in `TacGridMovementService.h` and the comments in `UnitDefinition.h`.
- `MovementMoveTest`: re-derive every flank case (`Flank_BesideEntrance_ToRear_Delayed` becomes `O + E`). Add the same-row rear, and landing with `O`/`E` above the discounts (otherwise the result is 0).

### 3a. A delay of N skips N turns (decided 2026-12-12, after step 3 PIE)
- The turn in which a delay is paid does not tick it, for ground and air alike. Overrides spec rules 6.4 and 6.6 and "A delay of 1 expires on the turn of entry" above.
- A rear landing (price 1) then costs one skipped turn: landing cost + 1, as flier balance assumes.
- Done 2026-12-12, confirmed in PIE.

### 4. Reachable flank cells (D2, D4, B3)
Done 2026-12-12: 88 of 88 tests pass, confirmed in PIE. The old helpers and the flank cell constants are deleted.
- `FFlankRules::ReachableFlankCells(From, Team)` replaces `GetAvailableFlankCell` + the logic in `AppendFlankCells`:
  - neighbouring lane column -> own entrance and rear, each filtered by occupancy separately;
  - entrance -> rear, rear -> entrance;
  - cells are returned on the mover's layer.
- Delete `IsEntranceAvailable`, `IsRearAvailable`.
- `MovementReachTest`: rear from any row, occupied entrance, retreat, air unit staying in the air.
- Check the orientation/visual path for rear -> entrance, which has never run.

### 5. Wait does not tick (D5)
Done 2026-12-12: 89 of 89 tests pass, confirmed in PIE. The Wait ability is not usable while flanking, so a delayed unit cannot choose it today; this only matters once it is flagged.
- `FTurnEndState::Enter`: skip the flank tick when the unit was requeued by Wait. Keep the other turn-end handling (per-turn uses, broadcasts).
- Test: a delayed unit that waits keeps its value.

### 6. Verification and cleanup
Done 2026-12-12: confirmed in PIE; docs updated.
- PIE: landing with 0 delay allows the attack; with positive delay it does not, and the turn ends without a stuck state.
- PIE: each row of the price table once; delayed rear -> entrance is refused without a flank-usable movement ability.
- Update `task_recheck_plan.md` section A; mark `flank_rules_plan.md` superseded.

## Not in scope
HUD price preview, AI flank behaviour, melee-flier balance (`flank_gamedesign_review.md` section 6), the open items in `flank_review_A.md`.

## Note on the spec
Section 10, rules 4-5: `T - (...) + 2` looks like a sign error. `T` already includes takeoff and landing, so `- 2` is expected. No code impact.

## Build impact
No UCLASS/USTRUCT layout changes.
