# Proposal: act states for flank delayed units

Status: done 2026-12-12. 92/92 tests passed, confirmed in PIE. A move now refreshes the unit's HUD (`UUnitViewModel::HandleMoved`). Comes from the `UnitActState` item in `flank_review_A.md`.

## Problem
`UnitActState::Resolve` checks the flank delay first, so every delayed unit shows `Flanking` on its medallion and team slot. This hides:
- **Can act:** a unit with an ability usable while flanking (horse archer) never shows `CanAct`.
- **Already acted:** after using it, the unit doesn't show `Acted`.
- **Cannot act:** a delayed and blocked unit looks the same as one that is only delayed.

## Decision
Keep 4 states, do not go to 6. Act state and flank delay are separate facts; the delay counter carries the second one. Narrow the meaning of `Flanking`.

| Unit | State (colour and glyph) | Counter |
|---|---|---|
| Blocked, delayed or not | `CannotAct` | if delayed |
| Delayed, pinned, no ability usable while flanking | `CannotAct` | yes |
| Delayed, can move, no ability usable while flanking | `Flanking` | yes |
| Delayed, has one | `CanAct` or `Acted` | yes |
| Not delayed | `CanAct` or `Acted` | no |

`CanAct` then always means the unit gets to do something on its turn.

The delay ticks only while the unit can move (not turn-blocked, not pinned). `Flanking` means "cannot act, but approaching"; `CannotAct` on a delayed unit means it is not approaching either. The medallion shows the flank icon next to the counter in every state other than `Flanking`.

## Changes
- `UI/Common/HUD/UnitActState.cpp`: check `CanAct` first, then return `Flanking` only if the unit is delayed and has no ability usable while flanking.
- `UAbilityInventoryComponent`: add a query "has any ability usable while flanking" (header method, no layout change).
- `UI/Tactical/HUD/Widgets/MedallionWidget.cpp`: show the counter whenever the delay is above 0, not only in the `Flanking` state.
- `UI/Common/Widgets/MedallionTypes.h`: update the comment saying `Flanking` outranks every other state.

`UnitTeamSlot` already shows the counter independently of the state; no change there.

## Accepted limitation
The turn queue semaphore has no counter, so a delayed unit with a usable ability looks like any other there. Showing the delay in the queue needs a counter in `UnitTurnQueueSlot`.
