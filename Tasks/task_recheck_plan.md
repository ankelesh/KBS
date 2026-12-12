# Recheck plan: what is left from the flank and visual rigs plans

Branch: units-addition-mounts. Written 2026-12-11 from the plan files and a grep of `Source/` (not built or run).
When an item is done, delete it here; when the section is empty, move the source plan to `E:/Projects/KBS_tasks/Tasks/Complete/`.

## A. `flank_refactor_plan.md`
Code for all 6 steps is present in the tree (flank gate, melee block, weapon selection, `CanAct` without `FlankDelay`, inventory fallback). Only verification is left.
Pricing, reach and delay ticking were replaced by `flank_mechanics_plan.md` (done and confirmed in PIE 2026-12-12).

### Code spot-checks (read, no build)
- [ ] Step 4: `UAutoAttackAbility::CanExecute(TargetCell)` rejects a target with no suitable weapon (`Execute` already returns `MakeFail()` on a null weapon).
- [ ] Step 5: no other code relies on "flanking = cannot act" (grep `CanAct`, `CanMove`, `OwnerCanAct`; `UnitActState.cpp` already checks `IsFlankDelayed`).

### Runtime checks (PIE or tests; the plan's "Проверка" list)
No ability asset has `bUsableWhileFlanking` yet, so the checks that need one cannot be run with current data.
- [ ] Ability with `bUsableWhileFlanking`: usable on and off the flank, the player gets the turn.
- [ ] Only allowed ability is in the spellbook: unit gets the turn, no crash.
- [ ] Allowed melee ability on the flank: no targets.
- [ ] Unit with melee + ranged on the flank: ranged hits the neighbour, ranged hits a flanking neighbour.
- [ ] Allowed move from flank to centre: delay reset.
- [ ] Pinned, Silenced, Disoriented, TurnBlocked, Fleeing behave as before.
- [ ] Optional: unit tests for `PassesFlankGate` and the targeting rules (`MovementBoardFixture.h` provides a world with `AUnit`).

### Do not change (from the plan)
AI ignoring flank abilities, no new HUD indicators.

## B. `unit_visual_rigs_plan.md` (phase 9 tail)
- [ ] Tick the phase 9 checkboxes already fixed per the "fix status" block, so the list shows only real leftovers.
- [ ] Tests for gate skip/exit semantics (needs a world with an `AUnit`).
- [ ] Re-check no-driver Death + companion (horse) montage with the deferred horse death: `bMarksActorDead` must not flag dead while the companion montage still plays.
- [ ] Asset validation pass over all unit visual / rig definitions (new errors for ungated cues, missing anchor montages). Deferred by the user.
- [ ] Companions are never stopped (skip/Instant or a following move can overlap them): accepted, documented in code; decide if it needs a real fix.
