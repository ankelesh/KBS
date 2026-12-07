# CURRENT STATE (update on resume)
- Branch tactical-hud-rework.
- Commits: f667230 (sec 1 hooks), 6226416 (Advance fix), 33648c4 (per-unit turn state), a42ec7a (sec 2 HUD foundation + common *Types.h + EffectBadgeSetup.h).
- Everything else STAGED (~173 files, git add -A). To commit a part: git reset -q, git add <paths>, commit, git add -A.
  (Split a file by hunk: git diff --cached -U0 -> patch -> git apply --cached -R --unidiff-zero.)
- Staged later-section files already contain section-2 follow-ups: MedallionWidget.cpp (UnitPortrait::ApplyCrop),
  CombatLogPanel/AbilityPanel/TeamPanel.cpp (HudVisual sub-structs), UnitTeamSlot/UnitTurnQueueSlot.cpp (UnitPortrait::Apply/FromUnit),
  UnitInfoPanel/slots (UnitActState::Resolve(Unit, GetTurnState)).
- Builds: Rider MCP build_solution_start; result "Result:" in %LOCALAPPDATA%\UnrealBuildTool\Log.txt. No builds while editor runs.
- Intermediate commits may not compile on their own (accepted).
- Pre-existing, not this branch: FTurnChangePayload enums NewTurnTeam/ChangeKind uninitialized (TacLogPayloads.h:123) -> editor LogClass error.
- A1 committed. PIE ran clean; HUD visual check of A1 left to the user (capture_image failed, editor crashed after).
  UnitInfoPanel/UnitDetailsPopup.cpp (staged, A4) already use ArmourSetup::FromDefense and the new WeaponBadge::SetStyle.
- A2 committed (no changes; recruit/warrior Quemin data is intentional test wiring, warrior's None ability entries left).
- A3 committed 3acc869 (no fixes). PENDING: delete Quemin/DA_quemin_{attack,defend,wait}_reward (unloadable, unreferenced;
  EditorAssetLibrary.delete_asset returns False, git rm blocked by editor file lock) -> delete in Content Browser or with editor closed.
- Quemin reward assets deleted: 363b0b6.
- A4 committed (bug pass). Fixed: ActiveAbilitySlot NativeDestruct unbinds SlotButton (spellbook re-parent ->
  duplicate AddDynamic ensure, seen in log 2026-12-06); CombatLogPanel next-tick scroll uses weak lambda;
  BattleEffectSlotSnapshot hides icon for icon-less effect (pooled reuse showed stale icon).
  Left as-is (MVVM / never happens now): HUD-level widgets bind/create children in NativeConstruct without symmetric cleanup
  (TacticalHUD, AbilityPanel, TeamPanel, TurnQueuePanel, UnitDetailsPopup, CombatLogPanel.Accumulated) - only breaks if
  the HUD is re-constructed; TeamPanel::OnTurnStarted derefs Unit (null only on empty turn order error path).
- NEXT: Part B, phase B1 (MVVM plugin + pilot).

# PART A - finish review of staged work (new order)
Principle: MVVM (Part B) rewrites panel/slot data gathering + notifications. Only code that survives MVVM gets a full review;
code that will be rewritten gets a bug-only pass (crashes, unbinding, lifetime) and keeps working as the PIE baseline for Part B.
Status legend: [ ] todo, [~] reviewing, [x] reviewed+committed

## [x] Done
- Sec 1 Gameplay hooks: f667230 + 6226416
- Turn state: 33648c4 (EUnitTurnState{Queued,Active,Acted}, FRolledInitiative::State, GetTurnState O(1))
- Sec 2 HUD visual foundation: a42ec7a (UHudVisualDefinition split into body + FTeamPanelStyle/FCombatLogStyle/FAbilityTipStyle,
  FUnitPortraitData + UnitPortrait::ApplyCrop/Bind/Apply/FromUnit, UnitActState::Resolve(Unit, EUnitTurnState), DA_HudVisual, HUD materials)

## [x] A1. Common widgets - FULL review (pure views, survive MVVM)
Source/KBS/**/UI/Common/Widgets/* (StatlineWidget, ArmourRowWidget, ArmourShieldWidget, WeaponBadgeWidget)
+ MedallionWidget moved to UI/Tactical/HUD/Widgets (C++ and WBP_Medallion -> HUD/Tactical/Widgets); MedallionTypes stays in Common.
Content/_KBS/Blueprints/HUD/Common/WBP_* (4)
Fixed: C4701 in ApplyAct; removed LastSetup re-apply (non-UPROPERTY TObjectPtrs); stale comments; ArmourRow param shadowing +
per-slot source checkf; ArmourSetup::FromDefense (Common/HUD) replaces duplicated loops in UnitInfoPanel/UnitDetailsPopup;
Statline pools status images, StatusIconSize -> FStatlineStyle, one percent formatter; WeaponBadge static param FNames,
SetStyle takes source colour map instead of FArmourStyle; armour quarter thresholds -> FArmourStyle::QuarterThresholds.

## [x] A2. Unit portraits and unit data - FULL review (content)
Content/Characters/Units/*/*/Textures (19 new units), senior_huntress portrait
Content/_KBS/Data/Units/{Demons/infernii, Empire/Infantry/fearless, League/warrior_of_the_past, Quemin/*}

## [x] A3. Ability content - FULL review (content)
Icons: Characters/Base/Textures/Ability/* + PassiveAbility (deleted) -> _KBS/UI/Icons/Abilities (19 new)
Ability data assets: _KBS/Data/Units/Abilities/{Default,Empire,Spells,Passives} (~30 modified)
Check: orphaned references to deleted Characters/Base/Textures/Ability/*

## [x] A4. Tactical HUD panels (old sections 4-9) - BUG-ONLY pass, one squashed commit "Rework tactical HUD panels"
Check only: crashes/checkf contracts, delegate unbinding in NativeDestruct, object lifetime, PIE works (capture_image).
Skip: design/coupling findings ("covered by MVVM").
- Unit info: UnitInfoPanel (new), CurrentUnitPanel, HoveredUnitPanel; WBP_UnitInfoCurrent/Hovered (new); WBP_CurrentUnitPanel/HoveredUnitPanel (deleted)
- Abilities code: AbilityPanel, AbilityTipPanel (new), ActiveAbilitySlot, PassiveAbilitySlot, DefaultAbilitiesPanel (deleted);
  WBP_AbilityPanel, WBP_AbilityTipPanel, WBP_ActiveAbilitySlot, WBP_PassiveAbilitySlot, WBP_DefaultAbilitiesPanel (deleted)
- Team/queue: TeamPanel, TeamTable (+ native OnUnitAdded from sec 1), UnitTeamSlot, TurnQueuePanel, UnitTurnQueueSlot, TurnCounterLabel,
  BattleEffectSlotSnapshot; WBP_TeamPanel, WBP_TurnQueuePanel, WBP_UnitTeamSlot, WBP_TurnCounterLabel, Snapshots/Tables WBPs
- History/log: ActionHistoryPanel, ActionHistorySlot, CombatLogPanel; WBP_ActionHistoryPanel, WBP_ActionHistorySlot, WBP_CombatLogPanel
- Popups/charges: UnitDetailsPopup, UnitSpellbookPopup, SpellbookSlot (deleted), UnitChargePanel, UnitChargeSlot;
  WBP_UnitDetailsPopup, WBP_SpellbookPopup, WBP_SpellbookSlot (deleted), WBP_ChargePanel, WBP_ChargeSlot
- HUD root/map: TacticalHUD.h/.cpp, Content/Maps/_Testing/BaseTestGround.umap, Content/_KBS/Blueprints/HUD/Tactical/* (root WBP)

## Review checklist (A1-A3 full; A4 bugs only)
- Headers first: checkf contracts, no null checks on owned members, dead code, naming
- .cpp only where logic matters; Rider inspections on touched files
- BP side: bindings, CDO recompile, PIE + capture_image
Review lenses (user-required, full reviews): UE5/C++20; DRY/SOLID, cohesion, coupling, separation; bugs, edge cases, lifecycle,
memory, perf; API design, readability, maintainability; event ordering, delegates, re-entrancy, state consistency.
Output: short description of changes, then short bullets of issues.

# PART B - MVVM migration (after Part A)
Goal: Model = gameplay (units, abilities, effects, subsystems). ViewModel = UI-side observable objects (UE ModelViewViewModel plugin,
FieldNotify). View = widgets. Views never read gameplay or subsystems; they bind to ViewModel fields from C++ (no designer bindings).
Input goes the other way: widget -> panel -> command to controller/turn subsystem; ViewModels never write gameplay.
Each phase: build, fix WBPs whose Setup signatures changed (recompile), PIE + capture_image, commit.

## Decisions (made)
- Plugin MVVM, C++ bindings only (no UMG View Bindings).
- ViewModel owner: separate world subsystem UTacHudViewModelSubsystem (tactical worlds only), not the HUD.
- One UUnitViewModel per unit (fields notify separately), not split per aspect.
- Registry keyed by FGuid (unit ID); GetUnit(const AUnit*) convenience lookup with checkf.
- Part A first, then Part B.

## Target shape
UTacHudViewModelSubsystem : UWorldSubsystem
- TMap<FGuid, TObjectPtr<UUnitViewModel>> Units; UBattleViewModel Battle; UTurnQueueViewModel TurnQueue (+ later history/log VMs)
- GetUnit(const AUnit*), GetBattle(), GetTurnQueue(), OnUnitAdded (summons -> panels add slots)
- Lifetime: create VMs for all field units on UTacSubsystemControl::ReadyForStart; add on spawn; dead units keep VMs (team panel shows them);
  release in Deinitialize.
- Routes cross-unit events: turn start/end -> refresh turn/act state of all unit VMs via TacTurnSubsystem::GetTurnState (O(1));
  updates Battle (round, player side, current/hovered unit) and TurnQueue.
UUnitViewModel : UMVVMViewModelBase
- Bind(AUnit*): subscribes to its own unit (health, died, status, stats, effects) and updates its fields (MVVM: VM may read the model).
- FieldNotify fields: Portrait (FUnitPortraitData incl. bMirrored), Name, Health (cur/max/dead), ActState, bWaited, bDefending, bAlly,
  EffectSummary + badges, StatusIcons, Wards/Flank, Armour, Weapons, Passives.
- Absorbs UnitActState::Resolve and UnitPortrait::FromUnit.
FTacticalHudContext { Visual, ViewModels (the subsystem) } -> Panel->Init(Context); panels never touch gameplay subsystems.

## Phases
B1. Plugin + pilot
  - Enable ModelViewViewModel in KBS.uproject; add ModelViewViewModel + FieldNotification to KBS.Build.cs; rebuild; editor restart.
    Check plugin maturity flag (Beta?) in Plugins window.
  - Pilot: UBattleViewModel{Round} + TurnCounterLabel bound from C++.
  - Helper: one-line bind field -> handler with automatic unbind in NativeDestruct.
  - Document the pattern in CLAUDE.md.
B2. ViewModel layer
  - UTacHudViewModelSubsystem, UUnitViewModel, UBattleViewModel, UTurnQueueViewModel; update logic (unit events + turn events).
  - Display packs -> USTRUCTs (FUnitPortraitData etc.).
  - FTacticalHudContext + Init on panels; HUD builds it after checkf(Control->IsReadyForStart()).
B3. Team panel + turn queue: slots bind to UUnitViewModel; panels manage lists from TurnQueue VM / OnUnitAdded;
    slots lose TurnSubsystem/GridSubsystem; TeamTable OnUnitAdded replaced by subsystem.
B4. Unit info panel: current/hovered panel shows the unit VM chosen by Battle VM; medallion/statline/armour/weapon bricks get packs.
B5. Abilities: UAbilityViewModel (display data, availability, uses, selected); slots emit a handle, not UUnitAbility*.
B6. Effects badges (from unit VM), action history VM, combat log VM.
B7. Popups: unit details + spellbook bind to unit VM.
B8. Cleanup: remove AUnit::GetDisplayData / FUnitDisplayData / FUnitTurnQueueDisplay if unused; remove gameplay-pointer Setup functions
    (SetupUnit, SetupSlot(AUnit*), SetupFromAbility, SetupEffect/SetupFromEffect, SetupFromWeapon, BP_OnAbilityTriggered(UUnitAbility*));
    no GetWorld()->GetSubsystem / GetTacticalHUD() left in widgets.

## Survey of gameplay access in widgets (baseline for Part B)
- Slots: UnitTeamSlot (33 accesses: 5 unit delegates + turn start/end, stats, effects, turn state, player team),
  UnitTurnQueueSlot (fetches subsystems, ally/act), ActiveAbilitySlot/PassiveAbilitySlot (ability delegates + GetAbilityDisplayData),
  BattleEffectSlot (effect delegates, config/duration/polarity), WeaponSlot (descriptor), TurnCounterLabel (OnRoundStart),
  Snapshots (take UUnitAbility*/UBattleEffect*).
- Panels/popups: fetch subsystems + HUD themselves (GetWorld()->GetSubsystem, Controller->GetTacticalHUD(), OwningHUD);
  raw stats/effects/weapons/abilities/teams; UnitInfoPanel 22 accesses, UnitDetailsPopup similar.
- Player side queried in 7 places (TeamPanel, UnitInfoPanel, ActionHistoryPanel, AbilityPanel, UnitTurnQueueSlot, UnitTeamSlot portrait).

# END OF REFACTOR - content TODO for the user (report, don't fix)
Placeholder icons (reused from another ability):
- Spellbook: DA_antimagic_spell, DA_haste_spell, DA_ice_storm_spell, DA_ignite_blades_spell, DA_stone_skin_spell, DA_word_of_power_spell
- Wait: DA_unit_reload_ability
- VeilOfShadows: DA_summon_skeleton_spell
- Lightning: DA_mind_dominance_spell
- Fireball: DA_bladestorm_spell
- AutoAttack: DA_ability_combined_warfare
Missing icons: DA_quemin_protect_everyone (active), DA_passive_apply_effect_paralysis (passive)
Missing presentation on a spell: DA_summon_skeleton_spell
