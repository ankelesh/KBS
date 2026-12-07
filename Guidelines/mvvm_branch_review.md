# Review: branch `mvvm-ui-migration` vs `master`

Scope: full branch diff (162 files under `Source/` and `Config/`), including uncommitted working-tree edits.
Verdict: nothing blocks the merge; R1 (event ordering) and R2 (localization) are worth fixing first.

## Resolution (2026-12-07)

- **Fixed:**
  - **R1:** turn end broadcasts after `Unit->HandleTurnEnd()`. The turn-start refresh covers turn state for all units plus the new actor's statline and abilities; the turn-end refresh covers only the acting unit's statline and abilities.
  - **R2, R3, R5, D1, D5, P4.**
  - **R4:** logs and actor labels use `UUnitDefinition::GetLogName()`. `RegisterUnit` keeps the translated name because the HUD combat log shows it.
  - **N1:** the hotkey labels are hidden until real hotkeys exist.
  - **N2:** the spellbook title uses a loc key, and the uses text goes through a shared `FormatAbilityUses`.
- **Partly covered by R1:**
  - **P1.**
- **Dropped:**
  - **D3:** ViewModels reading gameplay is by design, and the helpers' location is cosmetic.
  - **D4:** the `friend` is narrow, and an id map would duplicate state.
  - **P2:** the tick costs one bool check per frame, and it keeps redrawing while the game is paused.
  - **P3:** the slot is created once per popup open with 0–2 icons, which isn't a hot path.
- **Deferred:**
  - **D2.**
- **Accepted:**
  - **N2:** `"+%d"` and `"∞"` are language-neutral.
  - **N3:** the combat log stays `FString`.
- **Pending after the editor restart:**
  - Check the HUD visual asset's `FlankDelayColor`, and copy it to `TurnQueue.InitiativeColor` if it isn't white.
  - Check whether the spellbook Blueprint overrides `DefaultTitleText`.
  - M1 and M2.

## What the branch changes

- **ViewModel layer:** `UTacHudViewModelSubsystem` creates the HUD ViewModels (battle, units, turn queue, combat log, abilities) and feeds them from gameplay events. Widgets bind through `FViewModelBindings` and no longer touch `AUnit` or gameplay subsystems.
- **HUD rebuilt:** `UUnitInfoPanel` is the shared base of the current/hovered unit panels. New reusable pieces (medallion, armour row, statline, weapon badge); all styling in one `UHudVisualDefinition` asset.
- **New panels:** combat log, action history, ability tip card, summon rows in the team table. `FWidgetSlotPool` replaces per-widget pooling; one modal popup at a time.
- **Gameplay hooks for the HUD:** per-unit turn state in the turn order, `OnTurnOrderChanged`, `OnUnitAdded`, `OnPassivesChanged`, `OnHistoryChanged`, `NotifyTriggered` for passives, `GetLogName` so logs don't use translated names.
- **Localization:** unit/ability names and descriptions are `FText` end to end; Game gather target with `ru`.
- **Cleanup:** `FUnitDisplayData` and old slot/panel classes deleted; two latent armour-map bugs fixed.

---

## Bugs and event ordering

### R1. Turn-end refresh reads stale data
- **Where:** `TacHudViewModelSubsystem.cpp:136` (`HandleTurnEnd`), `TurnEndState.cpp:8-12`, comment at `UnitViewModel.cpp:344`.
- **Problem:** `FTurnEndState::Enter` broadcasts `OnTurnEnd` before `Unit->HandleTurnEnd()`. The ViewModel refresh runs before the flank delay ticks and before the turn-end ability processing (restored uses). The acting unit is also still `Active`, since the turn order advances later. The comment at `UnitViewModel.cpp:344` assumes the opposite order.
- **Impact:** the turn-end refresh is wasted work; the next turn start corrects the state.
- **Fix:** hook a later stage, or drop the turn-end refresh and rely on the turn-start one.

### R2. Armour tooltips show unlocalized source names
- **Where:** `ArmourShieldWidget.cpp:57`.
- **Problem:** `GetDisplayNameTextByValue` uses enum display names, which exist only in editor builds. Packaged or translated builds show raw enum names.
- **Fix:** use `UAbilityTypesLibrary::GetDamageSourceText` (added on this branch for this case).

### R3. Stale comment about unit names
- **Where:** `UnitTeamSlot.h:43`.
- **Problem:** says unit names are `FString` and not localizable; they are `FText` now.
- **Fix:** remove the comment.

### R4. Logs use translated unit names
- **Where:** `Unit.cpp:21` (`GetLogName`), `Unit.cpp:81` (`SetActorLabel`), `GridRuntimeInitializer.cpp:55` (`RegisterUnit`), also `TacGridEditorInitializer`, `SummonSpellAbility`.
- **Problem:** `UnitName.ToString()` makes log output depend on the current language. Abilities now use the asset name; units don't.
- **Fix:** use the unit definition's asset name for logs, like `UUnitAbility::GetLogName`.

### R5. `Wait()` broadcasts unconditionally
- **Where:** `TacTurnSubsystem.cpp:264-265`.
- **Problem:** `OnTurnOrderChanged` fires even when `TurnOrder->Wait()` did nothing (unit can't wait).
- **Impact:** harmless, spurious queue refresh.
- **Fix:** broadcast only when the wait was applied.

---

## Design (SOLID, coupling)

### D1. `UUnitInfoPanel` finds its unit by reflection
- **Where:** `UnitInfoPanel.cpp:68`.
- **Problem:** looks up a `UBattleViewModel` property by the field ID's name. Fragile and indirect.
- **Fix:** add a virtual `GetShownUnit()` next to `GetShownUnitField()`; drop `ShownUnitProperty`.

### D2. `UUnitViewModel` does too much
- **Where:** `UnitViewModel.h` / `.cpp`.
- **Problem:** ~20 notify fields, 8 gameplay subscriptions, text formatting, per-ability ViewModel caching in one class.
- **Fix (later):** split out abilities, defense and action-history ViewModels.

### D3. ViewModels depend on widget-layer types
- **Where:** `UnitViewModel.h` includes `MedallionTypes`, `ArmourTypes`, `StatlineTypes`, `WeaponBadgeTypes`; `UnitPortrait::FromUnit` and `UnitActState::Resolve` in `UI/Common/HUD`.
- **Problem:** dependency direction is View -> ViewModel inverted; helpers that read `AUnit` live in the widget folder.
- **Fix:** move the gameplay-reading helpers beside the ViewModels; optionally move the setup structs to a shared types folder.

### D4. `friend` exposes the gameplay ability
- **Where:** `AbilityViewModel.h` (friend `UTacHudViewModelSubsystem`), `TacHudViewModelSubsystem::ResolveAbility`.
- **Problem:** the ViewModel holds the `UUnitAbility` only so the subsystem can reach it via friendship.
- **Fix (optional):** explicit id-to-ability lookup in the subsystem.

### D5. Mismatched style field
- **Where:** `UnitTurnQueueSlot.cpp:26`.
- **Problem:** initiative label is coloured with `StatusIndicators.FlankDelayColor`.
- **Fix:** add a dedicated colour to `FTurnQueueStyle`.

---

## Performance and lifecycle

### P1. Every unit fully refreshed twice per turn
- **Where:** `TacHudViewModelSubsystem::RefreshTurnStates` -> `UUnitViewModel::RefreshTurnState` -> `RefreshAll`; `EffectBadge.cpp:13`.
- **Problem:** at turn start and turn end, every unit ViewModel (dead ones included) rebuilds effect badges (with `LoadSynchronous` on soft icons), weapons and abilities.
- **Impact:** fine at current unit counts.
- **Fix:** fixing R1 halves it; optionally refresh only turn-state fields plus what turn boundaries change.

### P2. Info panels tick every frame
- **Where:** `UnitInfoPanel.cpp:48`.
- **Problem:** `NativeTick` runs each frame only to coalesce medallion redraws.
- **Fix:** schedule a next-tick timer when marking dirty (as `CombatLogPanel` does).

### P3. `UWeaponSlot` isn't pooled
- **Where:** `WeaponSlot.cpp:20`.
- **Problem:** recreates its effect snapshot widgets on every `ApplySetup`.
- **Fix:** use `FWidgetSlotPool`.

### P4. Combat log replay is effectively dead and inconsistent
- **Where:** `TacHudViewModelSubsystem.cpp:33`.
- **Problem:** replay runs only in `Initialize` (log is empty then) and covers only top-level events, while live updates add every closed event, nested ones included.
- **Fix:** remove the replay, or make it walk the same events the live path reports.

---

## API, UX and localization nits

### N1. Hotkey labels with no keys behind them
- **Where:** `AbilityPanel.cpp:18-19`.
- **Problem:** slots show 1–5 and Q–T, but no input actions bind them; labels are hardcoded `FText::FromString`.
- **Fix:** bind the keys (and take labels from the input mapping), or hide the labels.

### N2. Text built outside the localization system
- **Where:** `TurnQueuePanel.cpp:94` (`"+%d"`), `ActiveAbilitySlot` and `ActiveAbilitySlotSnapshot` (`"%d/%d"`, duplicated), `BattleEffectSlotSnapshot` (`"∞"`), `UnitSpellbookPopup.h:80` (`DefaultTitleText = FText::FromString`).
- **Fix:** `FText::Format` / `NSLOCTEXT` with loc keys; share the uses formatter.

### N3. Combat log carries `FString`
- **Where:** `TacLogSubsystem::OnEventClosed`, `UCombatLogViewModel`.
- **Problem:** the one exception to the `FText` end-to-end change.
- **Fix:** acceptable for debug-style text; record it as a known exception in the plan.

---

## Before merging

### M1. Blueprint references to removed API
- Removed Blueprint-exposed functions/events: `TargetReachToString`, `AUnit::GetDisplayData`, the HUD's `Show*` / `SetHoveredUnit` / `ClearHoveredUnit`, slots' `BP_On*` events.
- Run a compile of all Blueprints and a data validation pass in the editor.

### M2. Unrelated working-tree content
- Keep out of the merge commit: `Content/Kimodo/`, `Content/Characters/Units/Neutral/`, `Content/_KBS/Data/Units/Neutral/punchbag/`, the fearless mesh, `DA_Default_UnitVisualDefinition`.
