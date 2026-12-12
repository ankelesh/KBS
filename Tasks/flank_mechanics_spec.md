# Flanking Mechanics — Design Specification

**Status:** Working design baseline. The air-entry discounts are approved for the current balancing pass. Direct ground entry to the Rear for the additive price is a new rule and is not present in the current code.

## Overview

The battlefield is a compact 5-by-5 formation grid with Ground and Air layers. Two corner cells in the middle row do not exist, leaving 23 cells on each layer. The central three columns contain the normal formation lanes; the outer columns contain the flank positions. Each flank has an Entrance and a Rear position on the enemy half of the field. Units do not deploy on flank cells.

Flanking gives units a way to maneuver around the enemy formation. Ground entry is available from the lane column immediately beside the flank. A physically adjacent approach is free of flank delay. A longer approach from that neighboring column pays the Ordinary component, O. Moving from the Entrance to the Rear adds the Extra component, E. A direct ground approach to the Rear from a non-adjacent cell in the neighboring lane column pays O + E, the same total price as entering through the Entrance and then advancing. This direct approach is a new rule.

A unit may also reach a flank by landing from the Air layer. Taking off costs one turn; landing costs one turn. Landing on the Entrance costs max(0, O - N), and landing on the Rear costs max(0, E - M). The approved air discounts for this balancing pass are N = 3 and M = 2. The discounts apply to any entry by landing from the Air layer, including a unit temporarily granted flight.

A delayed flanker cannot use abilities unless they are explicitly usable while flanking. It cannot initiate or receive melee attacks while delayed; ranged and magical attacks can still target it. Delay ticks at the unit's turn end, including the turn it enters the flank, and waiting does not accelerate it. A positive delay blocks a landing attack. Once the delay has ended, attacks from a flank deal 50% increased damage. The bonus applies to any attack made from a flank position, subject to the damage-pipeline exception below.

The mechanic adds maneuvering choices to a compact battlefield and distinguishes ground maneuvers from air access. The air discounts make the flanking route faster, while the time spent taking off and landing, any residual delay, and the possibility of being hit by ranged or magical attacks contribute to its cost. The current balance concern is the combination of air access, landing attacks, and the 50% flank bonus on melee fliers, particularly for Demons and Birdfolk.

## Rules

### 1. Battlefield and flank positions

1. The battle grid is 5 columns by 5 rows on two layers: Ground and Air.
2. The cells at row 2, columns 0 and 4 do not exist. Each layer therefore has 23 valid cells.
3. Columns 1–3 are the normal formation lanes. Columns 0 and 4 are flank columns.
4. Each flank has an Entrance and a Rear position on the enemy half of the field. Units do not deploy on flank cells.
5. A unit on a flank cell faces inward toward the centre of the battlefield.
6. Normal melee adjacency reaches the eight neighboring cells. Ranged and magical attacks ignore distance, subject to their other targeting rules.

### 2. Delay components

1. `O` is the Ordinary flank-delay component.
2. `E` is the Extra flank-delay component.
3. The components are additive. A route that pays both costs has a total price of `O + E`.
4. Air-entry discounts are `N = 3` and `M = 2` for the current balancing pass.
5. A discount reduces only the applicable component and is clamped at zero: Entrance landing delay is `max(0, O - N)`; Rear landing delay is `max(0, E - M)`.
6. A discount cannot create negative delay or reduce delay already accumulated by a unit.
7. Ground units, including infantry and cavalry, use `N = 0` and `M = 0` for ground entry. If a unit enters by landing from the Air layer, it uses the air-entry discounts even if it received flight temporarily.

### 3. Ground entry to the Entrance

1. Ordinary ground movement to a flank is offered only from the lane column immediately beside that flank. Entry from other columns by ordinary ground movement is not offered.
2. If the source cell is physically adjacent to the Entrance, entering it adds no flank delay.
3. If the source is in the neighboring lane column but is not physically adjacent to the Entrance, entering it adds `O` delay.
4. Physical adjacency for pricing is cell adjacency, not merely being in the neighboring column. The grid's movement rules still determine whether the move is otherwise legal.

### 4. Ground entry to the Rear

1. A ground unit can move from the Entrance to the Rear. This adds `E` delay. The unit must be able to move; a unit cannot advance while its existing flank delay is active unless the movement ability is explicitly usable while flanking.
2. Entry to the Rear from a physically adjacent ordinary Ground cell in the neighboring lane column adds no flank delay.
3. A direct ground approach to the Rear from a non-adjacent cell in the neighboring lane column adds `O + E`. It does not require stopping on the Entrance first. This is a new rule and is not implemented in the current code.
4. Direct ordinary ground movement to the Rear from outside the neighboring lane column is not offered.
5. The direct approach and the route through the Entrance have the same total price, `O + E`.

### 5. Air entry and landing

1. Taking off costs one turn. Landing costs one turn.
2. A unit entering a flank by landing from the Air layer uses the landing price regardless of whether flight is innate or temporarily granted.
3. Landing on the Entrance applies `max(0, O - N)` delay.
4. Landing on the Rear applies `max(0, E - M)` delay. The Rear landing price is the reduced Extra component; it does not also add `O`.
5. A positive landing delay blocks the landing attack. At zero delay, a unit may use an otherwise legal landing attack.
6. The approved values are `N = 3` and `M = 2`; these values are a working balance baseline and may be adjusted.

### 6. Flank delay state

1. While delayed on a flank, a unit cannot use abilities unless they are explicitly marked as usable while flanking. Movement abilities are included in this restriction.
2. While delayed, a unit cannot initiate melee attacks and cannot be targeted by melee attacks.
3. Ranged and magical attacks may target a delayed flanker.
4. Delay ticks at the unit's turn end, including the turn in which the unit moved onto the flank.
5. Waiting does not reduce or otherwise change flank delay.
6. A delay value of 1 blocks the unit's landing-turn action and expires at the end of that turn under the current counter behavior; it does not skip the unit's next turn.
7. A unit can retreat from the Rear to the Entrance. The retreat adds no new flank delay and preserves any delay already remaining. The normal delay action gate still applies.

### 7. Combat and flank damage

1. After its delay has ended, a unit attacking from any flank cell deals 50% increased damage.
2. The bonus applies regardless of target, attack range, or which team's side the flank occupies.
3. The bonus applies to damage dealt through the attacker's normal damage pipeline. Damage that bypasses that pipeline does not receive the bonus.
4. A landing attack receives the flank bonus only if the unit has no remaining delay and the attack is otherwise legal.
5. A unit on the Entrance cannot make a melee attack against the lane cell beside the Rear when the target is only diagonally adjacent under the flank geometry.
6. Units behind a flanking owner of Serve and Protect do not receive cover from that owner.

### 8. Unit footprint on a flank

1. A two-cell unit collapses to one cell while occupying a flank position.
2. When it leaves the flank, it unfolds only if the second cell is free.

### 9. Special movement exceptions

1. Teleport movement and all teleport variants ignore Ordinary and Extra flank prices.
2. Swaps and forced displacement, including pushes, ignore Ordinary and Extra flank prices. These are instantaneous or imposed movements rather than a paid ground approach.
3. Air landing is not covered by these exceptions; it uses the landing prices in Rule 5.

### 10. Damage comparison used for balancing

1. `X` is the damage of one normal hit. `T` is the total number of battle turns, including takeoff and landing turns.
2. A normal frontal engagement without flanking deals `X × T` over `T` turns.
3. A ground flanking route deals `1.5 × X × (T - E)`, or `1.5 × X × (T - O - E)` when the route also pays the Ordinary component. Negative attack opportunities are treated as zero.
4. For an air approach to the Entrance, the approved working expression is `1.5 × X × (T - (O - N) + 2) + X × I(O - N <= 0)`, where `I(condition)` is 1 when the condition is true and 0 otherwise.
5. For an air approach to the Rear, the approved working expression is `1.5 × X × (T - (E - M) + 2)`.
6. Apply the game's normal rounding rules to damage. These expressions are the current balancing model; they do not replace the combat system's damage calculation.

### 11. Unit roles and design intent

1. Cavalry is intended for precise ground maneuvers and surgical strikes; its `O` and `E` values remain unit-defined.
2. Flying units can reach flank positions by air. Their landing price is discounted by `N` or `M`, while the two turns spent taking off and landing remain part of the total battle horizon.
3. Birdfolk melee units can attack on landing only when no delay remains. A positive Rear landing delay removes that attack and gives the opposing player additional response time.
4. The 50% flank bonus is a general flank rule, not an innate flying-unit bonus.

### 12. Reference parameter values

The reviewed code currently has the following reference values for ground unit types:

| Reference unit type | Ordinary (`O`) | Extra (`E`) | Ground discounts (`N`, `M`) |
|---|---:|---:|---:|
| Infantry | 3 | 3 | 0, 0 |
| Standard cavalry | 2 | 3 | 0, 0 |
| Fast cavalry | 2 | 2 | 0, 0 |

The approved air discounts are `N = 3`, `M = 2`. Individual flying units retain their own `O` and `E` values; this table does not assign values to them.

## Implementation status

- The grid, flank positions, delayed state, melee restrictions, ranged/magic targeting, 50% damage bonus, unit footprint behavior, and special movement exceptions are described from the code review.
- Additive `O` / `E` pricing and air discounts `N = 3` / `M = 2` are the approved design baseline for the current balancing pass; they are not represented as already implemented.
- Direct ground entry to the Rear for `O + E` is a new rule and is not present in the current code.
- The document does not claim that unit assets have been inspected or that the game has been built or run.
