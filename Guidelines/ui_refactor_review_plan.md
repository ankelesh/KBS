# CURRENT STATE (update on resume)
- Branch mvvm-ui-migration (from tactical-hud-rework @ 83ef658; Part A review of the HUD rework is done and committed there).
- Builds: Rider MCP build_solution_start; real result is "Result:" in %LOCALAPPDATA%\UnrealBuildTool\Log.txt
  (Rider may report "failed without diagnostics" on success). No builds while the editor runs.
  In auto mode the classifier may deny build_solution_start: then the user builds from Rider; just read the log.
- WBP check after a build (editor running): compile every WidgetBlueprint whose generated class derives from a touched C++ class
  (BlueprintEditorLibrary.generated_class + MathLibrary.class_is_child_of, compile_blueprint, read status) - catches removed BP API.
- Visual checks: PIE by the user; avoid capture_image (editor crashed after a failed capture).
- Known, not this branch: FTurnChangePayload enums NewTurnTeam/ChangeKind uninitialized (TacLogPayloads.h:123) -> editor LogClass error.
- Inherited from the HUD rework (fix while migrating the affected widget, not separately):
  - HUD-level widgets bind delegates / create children in NativeConstruct without symmetric cleanup in NativeDestruct
    (UnitDetailsPopup fixed in B7; CombatLogPanel fixed in B6; TacticalHUD/AbilityPanel fixed in B5); only breaks on HUD re-construct.
  - Widgets that get re-parented (e.g. spellbook slots) rerun NativeConstruct: every NativeConstruct bind needs a NativeDestruct unbind.
- B1 done: plugin ModelViewViewModel (Beta) enabled; FViewModelBindings (UI/Common/ViewModels); TurnCounterLabel bound to Battle VM.
- B2 done:
  - Ordering via the control plane: VM subsystem builds unit VMs on Control->TurnReadyForStart (units exist), so they are ready
    before ReadyForStart builds the HUD (controller). TacticalHUD checkf(ViewModels->IsReady()). No extra "VMs ready" hook needed;
    add one only if something needs strict ordering after VM init.
  - Control-plane hooks with no subscribers (e.g. TurnReadyForStart before B2) are intentional phase points: never remove them.
  - UUnitViewModel fields only for B3 consumers (name, portrait, health, act state, waited, defending, effect summary, wards, flank);
    armour/weapons/passives/badges get added in the phase that migrates their widget. Side/ally are plain getters (team fixed at spawn).
  - Battle VM: PlayerSide (plain), Round, CurrentUnit. TurnQueue VM: Current + Upcoming entries (unit VM + initiative).
  - FTacticalHudContext{Visual, ViewModels}: HUD calls Panel->Init(Context) from its NativeConstruct (children construct first).
    TurnQueuePanel and TeamPanel have Init; other panels get it when migrated.
  - FUnitPortraitData is a USTRUCT now. GridDataManager::SpawnUnit adds the unit to its team after spawn + placement, so
    UBattleTeam::OnUnitAdded delivers a fully spawned unit (was before SetTeamSide/BeginPlay).
- B3 done (6f16797, PIE-verified):
  - TeamPanel/TeamTable/UnitTeamSlot and TurnQueuePanel/UnitTurnQueueSlot bind unit/Battle/TurnQueue VMs; no gameplay access left.
    Both panels get Init(Context); Init-time state is released in NativeDestruct; Init rebuilds children (safe on HUD re-construct).
  - Details requests: slot -> table/panel -> HUD via native FOnUnitDetailsRequested(UUnitViewModel*) (HudRequests.h);
    HUD resolves the AUnit with UTacHudViewModelSubsystem::ResolveUnit (temporary, remove in B7 when the popup takes the VM).
  - TeamPanel switches team on Battle.CurrentUnit change (opposing side of the current unit; player side before the first turn).
  - Dropped unused BP hooks (no WBP referenced them): UnitTeamSlot BP_OnUnitDamaged/BP_OnUnitDied, BlueprintCallable Setup/Clear.
  - FMedallionStyle::ActColor(EMedallionActState) shared by both slots.
  - Unit VM does a full RefreshFromUnit on turn start/end: e.g. Status.SetDefending raises no unit event.
  - WBP_UnitTeamSlot Frame brush tint was dark blue (multiplies ColorAndOpacity -> all act states looked dark green); set to white.
    Tint the frame only via ColorAndOpacity from C++.
- B4 done (PIE-verified):
  - UnitInfoPanel::Init(Context) binds a Battle VM field (subclass picks: CurrentUnit / new HoveredUnit) and then the unit VM fields;
    no gameplay access left. Details button -> FOnUnitDetailsRequested -> HUD (same path as B3).
  - Hover: controller -> UTacHudViewModelSubsystem::SetHoveredUnit(AUnit*); TacticalHUD::SetHoveredUnit/ClearHoveredUnit removed.
  - Unit VM fields added: EffectBadges, Passives (FAbilityBadgeSetup), Armour (all sources; view uses ArmourSetup::Arrange by style),
    Weapons, Statline. Brick setup structs got operator== (FText via EqualTo).
  - EffectBadge::FromEffect replaces UBattleEffectSlotSnapshot::MakeBadge (UI/Common/HUD).
  - UPassiveAbilitySlot is data-only (ApplySetup/Clear); the trigger flash hook BP_OnAbilityTriggered was unimplemented in all WBPs -> dropped.
  - Dropped unused UnitInfoPanel BP_OnUnitChanged / Clear and bBindPassiveEvents.
- B5 done (5cdfda9, PIE-verified):
  - UAbilityViewModel per active ability, owned by its UUnitViewModel (created on first use, keyed by UUnitAbility):
    plain Name/Icon/Description/Targeting; FieldNotify Uses, bAvailable (= CanExecute), bEquipped.
  - Unit VM: GetDefaultAbility(slot), OptionalAbilities, Spellbook (empty = unavailable), EquippedAbility (inventory OnActiveAbilityChanged).
  - Slot state derives from VM (Hidden/Disabled/Selected/Enabled); slots emit UAbilityViewModel* (native delegates).
  - Input: panel/spellbook -> FOnAbilityRequested -> HUD -> ViewModels->ResolveAbility -> TurnSubsystem->AbilityClicked (permanent).
  - AbilityPanel::Init(Context) binds Battle.CurrentUnit (shown only when ally); optional slots created in Init.
  - Spellbook popup takes the unit VM (opened via FOnSpellbookRequested). Details popup keeps Snapshot::SetupFromAbility until B7.
  - Removed BP-facing: AbilityPanel OnAbilitySelected/Clear/SelectAbility, slot OnAbilitySelected/BoundAbility,
    HUD OnSpellbookAbilitySelected/ShowSpellbookPopup/GetSpellbookPopup, popup OnAbilitySelected/SetupFromUnit UFUNCTION.
- B6 done (86e5c18, PIE-verified):
  - Effects: unit-effect badges were already on the unit VM (B4). Dead UBattleEffectSlot + WBP_BattleEffectSlot deleted.
    Snapshot::SetupFromEffect stays for UnitDetailsPopup + WeaponSlot (both B7).
  - Action history: FieldNotify FActionHistoryView on UUnitViewModel (bTracked, sequence, step, bComplete, reward, previous);
    unit VM subscribes to UUnitActionHistoryComponent::OnHistoryChanged (component optional: FindComponentByClass).
    ActionHistoryPanel::Init(Context) (new BindWidget on TacticalHUD) binds Battle.CurrentUnit, then the field; ally only.
  - Combat log: UCombatLogViewModel on the VM subsystem (depends on UTacLogSubsystem), FieldNotify TArray<FString> Lines,
    append + UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED. Panel appends lines past its ShownLines; Init(Context) replaces SetStyle
    and resets the text (fixed duplicate log on HUD re-construct).
  - Removed BP-facing: ActionHistoryPanel Clear().
- Side step after B6 (6d7e80b, PIE-verified): action type icon+name live in DA_HudVisual ActionHistory.ActionTypes
  (tag -> FActionTypeDisplay, shared by all units); unit config keeps ActionDescriptions (tag -> unit-specific text, optional)
  + SequenceReward. VM exposes FActionHistoryEntry{tag, description}; panel ResolveAction() merges both (checkf on missing type).
  Quemin warrior/recruit migrated. New tracked tags need an entry in DA_HudVisual.
- B7 done (PIE-verified):
  - Popup is a snapshot read from the unit VM on open (user's choice: no live binding): SetupFromUnit(const UUnitViewModel*).
    HUD::ShowUnitDetailsPopup(UUnitViewModel*) is the details-request handler; ResolveUnit + UUnitViewModel friend removed.
  - Unit VM: plain Description (from UnitDefinition at Bind); FieldNotify WeaponDetails (FWeaponDetailsView: name, damage,
    damage/target text via ConvertWeapon, weapon effect badges, GetEffectsTooltips tooltip), same order as Weapons.
  - Level/Exp were always 0: ProgressionContainer (BindWidget) collapsed until progression exists; LevelValue/ExpValue unbound.
  - Popup uses WBP_PassiveAbilitySlot (UPassiveAbilitySlot); UPassiveAbilitySlotSnapshot + its WBP deleted.
  - Pools via AcquireSlot/PrefillPool templates; NativeDestruct releases pools + unbinds CloseButton (HUD re-construct safe);
    HUD unbinds OnCloseRequired.
  - Removed BP-facing: popup SetupFromUnit/Clear UFUNCTION, HUD ShowUnitDetailsPopup(AUnit*), WeaponSlot SetupFromWeapon/Clear
    UFUNCTION, snapshot SetupFromAbility / SetupFromEffect.
  - Spellbook popup was migrated in B5.
- B8 done (built, WBPs compile; awaiting PIE):
  - Removed AUnit::GetDisplayData, UnitDisplayData.h/.cpp (FUnitDisplayData, FUnitTurnQueueDisplay, Convert*/Build* helpers),
    CombatDescriptorDisplayData.h. VM builds weapon text itself: UAbilityTypesLibrary::DamageSourceToString (new) +
    TargetReachToString (now has the corpse reaches too).
  - Charges: FieldNotify TArray<FUnitChargeView> Charges on UUnitViewModel (tag-sorted; empty without UUnitChargeComponent).
    UnitChargePanel is a TacticalHUD BindWidget (ChargePanel) with Init(Context): binds Battle.CurrentUnit (any side), then Charges;
    TagsToDisplay filters/orders; slots rebuilt only when the tag list changes. Dropped unimplemented BP hooks
    (panel BP_OnUnitSet/BP_OnHidden/BP_OnCountersRefreshed/BP_OnChargeChanged, Clear; slot BP_OnSetup/BP_OnValueChanged, BoundTag).
  - Battle result: FieldNotify FBattleResultView Result on UBattleViewModel (set from TurnSubsystem OnBattleEnd);
    HUD binds it (Bind runs once = covers an already-ended battle); BattleResultPopup::Setup(const FBattleResultView&).
    HUD no longer touches GridSubsystem; it keeps TurnSubsystem only for the AbilityClicked command.
  - Widgets left with gameplay access: none in HUD/panels/slots (TacCursorPicker/controller are input, not views).
- NEXT: PIE check of B8 (charges on a charge unit, battle result popup from a picker battle), commit; Part B is then complete.
- Uncommitted, not part of B: UnitDefenseStats.cpp (pre-existing) - user's call.
- Debug tip: if VM->widget data is in doubt, add temporary UE_LOG and read via Rider ue_get_logs (pattern filter);
  if a color is wrong while C++ sets it right, check the WBP brush tint (multiplies ColorAndOpacity).

# PART B - MVVM migration
Goal: Model = gameplay (units, abilities, effects, subsystems). ViewModel = UI-side observable objects (UE ModelViewViewModel plugin,
FieldNotify). View = widgets. Views never read gameplay or subsystems; they bind to ViewModel fields from C++ (no designer bindings).
Input goes the other way: widget -> panel -> command to controller/turn subsystem; ViewModels never write gameplay.
Each phase: build, fix WBPs whose Setup signatures changed (recompile), PIE (user visual check), commit.

## Decisions (made)
- Plugin MVVM, C++ bindings only (no UMG View Bindings).
- ViewModel owner: separate world subsystem UTacHudViewModelSubsystem (tactical worlds only), not the HUD.
- One UUnitViewModel per unit (fields notify separately), not split per aspect.
- Registry keyed by FGuid (unit ID); GetUnit(const AUnit*) convenience lookup with checkf.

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
Action history placeholder icons (WhiteSquareTexture): DA_HudVisual ActionHistory.ActionTypes (AutoAttack/Defend/Wait),
  SequenceReward of DA_quemin_warrior and DA_quemin_recruit
