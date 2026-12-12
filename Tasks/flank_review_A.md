# Review A: flank refactor (code spot-checks)

Branch: units-addition-mounts. Reviewed 2026-12-11 by reading `Source/` only (not built or run). Source plan: `flank_refactor_plan.md`; checklist: `task_recheck_plan.md` section A.
Lenses: UE5/C++20, DRY/SOLID, bugs/lifecycle, API design, event ordering.

## Description
Flank delay no longer sets `CanAct` to false. Each ability passes a flank gate (`OwnerCanAct` / `PassesFlankGate`). Melee is blocked both ways. `MoveUnit` sets the delay; `MoveUnit`, `PushUnitToCell` and `TeleportUnit` clear it off the flank. The inventory counts spellbook abilities; `UnitActState` shows Flanking.

## Spot-check results
- **Step 1, `MoveUnit` rule: differs from plan.** The delay depends on the cell moved *from*: `GetFlankArrivalDelay(IsEntranceCell(CurrentPos))` gives the rear delay only for entrance -> rear. Ground -> entrance, ground -> rear and rear -> entrance all get the entrance delay. The plan text says `!IsEntranceCell(EffectiveTarget)` and the runtime check says "destination cell's value applies"; both contradict the code. The code comment says the code is intended. **Decision needed:** keep the code and update the plan and check, or switch to the destination rule.
- **Step 1, `TeleportUnit`: OK.** Clears via `ClearFlankDelayOffFlank` (`TacGridMovementService.cpp:261`). `PushUnitToCell` clears too.
- **Step 4: OK.** `UAutoAttackAbility::CanExecute(TargetCell)` rejects a target with no weapon (`AutoAttackAbility.cpp:101`); `Execute` returns `MakeFail()`. `SelectWeaponForTarget` skips melee through `IsMeleeBlockedByFlank` (`DamageCalculation.cpp:308`).
- **Step 5: OK.** `CanAct` no longer checks flank delay (`UnitStatusContainer.cpp:140`). `MovementAbility`, `FleeAbility` and the inventory handle the flank themselves; `CanSwap` excludes delayed occupants. Other `CanAct` callers are fine.
- **Step 6: OK.** `HasAnyAbilityAvailable` and `EnsureValidAbility` both include the spellbook.

## Review issues
- [x] (done: `HandleMoved` now fires last for both units, after the data move and the delay) **State order in `MoveUnit` (`TacGridMovementService.cpp:333`, `:341`).** `HandleMoved` fires before `ExecuteDataMove` and before the delay is set, so reactions to the move (medallion) see the old `FlankDelay`. Set the delay before `HandleMoved`, or fire it last. On `ExecuteDataMove` failure `HandleMoved` has already fired (pre-existing).
- [x] **Flank -> flank moves.** (done: decided rear -> entrance costs the arrival delay again; a delayed unit cannot move, so no delay can be extended. Test `Flank_RearToEntrance_Delayed` added, comment in `AUnit::GetFlankDelay`.)
- [ ] **Swap path.** `TargetOccupant` is never passed through `ClearFlankDelayOffFlank`. Safe only because `CanSwap` blocks delayed occupants; document with a comment.
- [x] **`GetFlankArrivalDelay` (`Unit.h:184`).** Replaced by `GetFlankDelay(From)`; fields renamed `FlankArrivalDelay` / `FlankAdvanceDelay`; rule confirmed.
- [ ] **`UnitActState`.** Returns Flanking whenever `IsFlankDelayed()`, so a flanking unit with a `bUsableWhileFlanking` ability can act but the HUD never shows CanAct. Check if intended.
- [ ] **`UnitAbility.cpp:269`.** With `bUseWeapon` and a flank-blocked weapon, the code falls back to `OwnDescriptor`. A ranged own-descriptor would fire; melee is caught by `IsMeleeBlockedByFlank` (`:273`). Check if intended.
- [ ] **DRY.** `IsFlankDelayed()` is checked in 6+ places (targeting x2, `DamageCalculation` x2, predicates, Flee). One query on the status container or unit for "melee blocked" would remove most.
- [x] **Log typo.** Fixed.

## Not verified
- Not built or run.
- `AffiliationPredicateFactory` target-side block not read.
- The 9 runtime checks and the optional `PassesFlankGate` tests in `task_recheck_plan.md` are still open.

No UCLASS/USTRUCT layout changes in these findings, so no editor restart is needed.
