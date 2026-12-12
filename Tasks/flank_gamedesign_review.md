# Flank gamedesign review

Written 2026-12-12 from `Source/`, git history and `Tasks/`. Not built or run; unit assets not inspected.
Marks: **[code]** = read in the source, **[plan]** = decided but not implemented, **[inferred]** = my reading of intent, please confirm.

## 1. How the grid works [code]

- 5 x 5 cells, two layers (Ground, Air). Row 2, columns 0 and 4 do not exist: 23 cells per layer.
- Columns 1-3 are the lanes. Each team deploys 3 lanes x 2 ranks. Row 2 is the shared middle row.
- Columns 0 and 4 are flanks. Nobody deploys there.

```
          col0      col1  col2  col3   col4
row 0   D-rear       A     A     A    D-rear      Attacker rear rank
row 1   D-entrance   A     A     A    D-entrance  Attacker front rank
row 2      --        .     .     .       --       middle
row 3   A-entrance   D     D     D    A-entrance  Defender front rank
row 4   A-rear       D     D     D    A-rear      Defender rear rank
```

`A-`/`D-` on a flank cell = the team whose ground movement leads there. Each team flanks along the **enemy half**.

- Melee (closest enemy) reaches the 8 adjacent cells. Ranged and magic ignore distance.
- Two-cell units collapse to one cell on a flank and unfold when leaving (the second cell must be free).
- A unit on a flank faces inward.

## 2. What flank cells are for [design intent, confirmed 2026-12-12]

- **Purpose:** add a maneuvering layer to a very small field, and make cavalry distinct from infantry. Cavalry is for precise maneuvers and surgical strikes, infantry for the linear fight.
- **Flanking units:**
  - *Cavalry:* extended melee units designed for flanking.
  - *Fliers:* no special flank bonus, but they pay a very small price and are squishy.
- **Cost and reward:**
  - A delayed unit stays immune to melee.
  - +50% applies to all damage the flanker deals, except damage that bypasses the attacker's damage pipeline (my reading of "except one evading pipeline": damage with no attacker, as in `CalculateDamageNoAttacker`).
- **Free entry for fliers** is intended: it is the natural way to play them.
- **Risk as the balance for fliers:** non-melee fliers in the rear are fine, because going into the middle of the enemy ranks while squishy is a large risk. Melee fliers may be too dangerous there.

Positions [inferred from the grid]: the entrance reaches the middle row and the enemy front rank; the rear reaches the enemy rear rank (ranged units, casters, healers).

## 3. Current rules [code]

### Movement
| Move (Orthogonal / Linear, ground) | Offered when | Delay |
|---|---|---|
| lane cell -> own entrance cell | mover is in column 1 or 3, **any row** | arrival |
| lane cell -> rear | mover is beside the entrance (row of the entrance) and the entrance is free | arrival |
| entrance -> rear | rear is free | advance |
| rear -> entrance | **not offered** (see flaw 9) | would be arrival if `MoveUnit` were called |
| flank -> lane cell | adjacent cell | cleared |

- Defaults: `FlankArrivalDelay = 3`, `FlankAdvanceDelay = 3` (per unit definition).
- Flank cells are never swap targets for these patterns; only `AppendFlankCells` offers them, and only empty ones.
- `AnyToAny`: a single-cell unit can pick **any empty flank cell, both rears, own half included**, with no delay. It can also swap an ally into a flank. Two-cell units cannot choose flank cells.
- Air layer, take-off, landing, swap, `TeleportUnit`, `PushUnitToCell`: no delay.

### While delayed
- Counter ticks at the unit's turn end, including the turn it moved: delay N = N-1 skipped turns. Wait ticks it a second time in that round.
- Every ability is gated off unless it has `bUsableWhileFlanking` (movement included).
- Melee is blocked **both ways**: the unit cannot punch and cannot be punched. Ranged and magic still hit it.
- Cannot be swapped. Flee does not depart. HUD shows the Flanking state with the turns left.

### After the delay
- +50% damage to every attack made from a flank cell (any target, any reach, either team's side).
- Melee works again in both directions. A unit on an entrance cannot melee the lane cell beside the rear cell (diagonal block).
- Units behind a flanking owner of Serve and Protect get no cover from it.

## 4. How it evolved

| Date | Commit | Change |
|---|---|---|
| 2025-11 to 2026-02 | `25f7be9`, `19b266d`, `f491781` | Flank columns with a separate targeting mode: from a flank, melee searched the whole adjacent column for the enemy nearest the middle row. No time cost. |
| 2026-02-27 | `7ab0b43` | Arrival delay: a delayed unit cannot act and cannot be meleed. Air landings exempt. |
| 2026-02-27 | `8034361` | +50% damage from the flank once the delay is over. |
| 2026-02-27 | `05fb240` | Entrance/rear split: entrance from the same row, rear only through the entrance, retreat rear -> entrance. Special flank targeting replaced by normal adjacency plus the entrance block. |
| 2026-03 | `a90f403`, `30e951b` | Targeting rewrite (entrance offered from the whole side column); separate rear delay value. |
| 2026-12-05 | `2280dcd` | Rear reachable directly from beside the entrance, because stopping in the entrance first wasted a move. |
| 2026-12-11 | `80cf20b` and `flank_refactor_plan.md` | Delay no longer removes `CanAct`; each ability passes a flank gate. Melee blocked from the flanker too. Spellbook counted. |
| 2026-12-11/12 | uncommitted | Fields renamed to `FlankArrivalDelay` / `FlankAdvanceDelay`; `GetFlankDelay(From)`; `OnUnitMoved` fires after the move and the delay. |

### Decided next, not implemented [plan: `flank_rules_plan.md`]
- Price follows the **destination**, not the route: entrance = `A`, rear = `R`, with `R > A`.
- ground -> rear directly costs `R`; entrance -> rear costs the full `R`.
- rear -> entrance costs nothing and leaves the current delay alone.
- One `FFlankRules` type owns roles, delays, reachable cells and the blocked target.

## 5. Primary flaws of the current system

### Design
1. **Melee fliers reach the rear for free.** Flank cells offered to `Orthogonal` / `Linear` movers are ground cells, so an air unit beside the entrance can land straight in the rear with no delay. `AnyToAny` and take-off/landing are free too. In the air, melee adjacency only reaches air units; after landing it reaches the enemy rear rank with +50%.
2. **The delay is dead time.** The unit's turns are skipped and the player makes no decision, unless it has a flank-usable ability.
3. **One-off price.** Once paid, a unit keeps the bonus and the position for as long as it stays.
4. **Entry ignores distance.** From column 1 or 3 the entrance is offered from any row, including your own rear rank (a three-row jump). The direct rear requires standing on the exact row. This weakens "precise maneuvers".
5. **Cavalry routes are priced unevenly.** Ground -> rear costs the arrival value, the same as the entrance, although the rear is the stronger cell. (`flank_rules_plan.md` changes this.)

### Rules and implementation
6. **Free entry is not limited to fliers.** Swap, teleport and push also skip the delay, and any `AnyToAny` unit gets the same as a flier, own-half flanks included.
7. **Defaults contradict the next rules.** Both values are 3, while `flank_rules_plan.md` requires `R > A`.
8. **No retreat from rear to entrance.** Targeting skips flank cells in orthogonal adjacency and `AppendFlankCells` offers nothing from a rear cell, so the only way out is the lane cell beside it. The `05fb240` retreat rule, `flank_rules_plan.md` and the uncommitted test `Flank_RearToEntrance_Delayed` all assume the move exists. By code reading that test should fail; it has not been run. If the move is restored, `MoveUnit` as written re-applies the delay.
9. **Rules are scattered** across cell definitions, targeting, movement, predicates, damage, abilities and HUD state (`FFlankRules` addresses part of this).
10. **Delay length is hard to read**: N means N-1 skipped turns, and Wait counts double.
11. **HUD wording and state**: the slot tooltip says "Turns until the flanking unit arrives", though the unit is already on the cell. A delayed unit with a usable ability still shows Flanking rather than CanAct.
12. **AI**: per `flank_refactor_plan.md` it only picks Attack, Move and Wait, so it uses no flank-specific abilities. Whether it judges flank moves sensibly was not checked.

## 6. Melee fliers in the rear: options (not decided)

| Option | Rule | Effect |
|---|---|---|
| A (recommended) | A melee unit cannot enter a rear cell from the air; it must land on the entrance and walk in | The strike is visible a turn ahead and reuses the existing entrance -> rear delay. Ranged fliers unchanged. |
| B | A melee unit ending in a rear cell pays the rear delay, whatever the route | Keeps direct dives, but the diver sits melee-immune during the delay. |
| C | No +50% for melee fliers in the rear | Smallest change; they can still reach the back rank for free. |

"Melee" needs a definition for units with both a melee and a ranged weapon.

## 7. Open questions

1. Melee fliers: option A, B, C or something else?
2. Should a unit be able to retreat from the rear to the entrance?
3. Should the entrance be reachable from any row?
4. Should swap, teleport and push keep putting units on flanks for free?
5. Do cavalry have any `bUsableWhileFlanking` abilities, or is the delay meant to be fully idle for them?
