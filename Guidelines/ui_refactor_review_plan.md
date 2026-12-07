# CURRENT STATE (update on resume)
- Branch mvvm-ui-migration. Part B (MVVM migration, B1-B8) is done and PIE-verified; Part C (review fixes) below is next.
- Builds: Rider MCP build_solution_start; real result is "Result:" in %LOCALAPPDATA%\UnrealBuildTool\Log.txt
  (Rider may report "failed without diagnostics" on success). No builds while the editor runs.
  In auto mode the classifier may deny build_solution_start: then the user builds from Rider; just read the log.
- WBP check after a build (editor running): compile every WidgetBlueprint whose generated class derives from a touched C++ class
  (BlueprintEditorLibrary.generated_class + MathLibrary.class_is_child_of, compile_blueprint, read status) - catches removed BP API.
- Visual checks: PIE by the user; avoid capture_image (editor crashed after a failed capture).
- Known, not this branch: FTurnChangePayload enums NewTurnTeam/ChangeKind uninitialized (TacLogPayloads.h:123) -> editor LogClass error.
- Debug tip: if VM->widget data is in doubt, add temporary UE_LOG and read via Rider ue_get_logs (pattern filter);
  if a color is wrong while C++ sets it right, check the WBP brush tint (multiplies ColorAndOpacity).
- C1-C3 done (f51e6f3, 869c3c6, 4c722b8; build + WBP compile OK, PIE by the user):
  - C1: UAbilityViewModel::Bind(Ability, Inventory); bAvailable = Inventory->IsAbilityAvailable (now public; statuses first,
    then CanExecute, targeting last in every CanExecute). Inventory::GetOptionalAbilities lists all; unit VM shows all of them.
  - C2: UTacTurnSubsystem::OnTurnOrderChanged (wait/death/summon/repopulate) -> VM RefreshTurnQueue; FTurnQueueView Queue
    is the single FieldNotify field; FTurnQueueEntry::bWaiting from HasWaited.
  - C3: ActiveAbilitySlot always sets/clears the icon (checkf on the material), re-broadcasts hover when its ability changes.
- C5 done (build OK, PIE by the user):
  - VM subscriptions kept by design (VMs live as long as the world); subsystem removes Team->OnUnitAdded via BoundTeams.
  - HandleTurnReady checkf(!bReady). AbilityViewModels not pruned (active abilities are never removed; documented).
  - TacticalHUD: BattleResultPopup tracked, removed in NativeDestruct; ActivePopup = one modal at a time (checkf in ShowPopup,
    HidePopup releases blocker/input only for the active one).
  - UnitSpellbookPopup: ReleasePools in NativeDestruct (Super last).
  - ShouldCreateSubsystem: dropped (no tactical subsystem has one; would be a cross-subsystem change).
  - QuickStrike (user-approved, same PIE pass): UAutoAttackAbility::ResolveTargetingDescriptor hook (default = Resolve-
    AttackDescriptor; Charged needs it, its descriptor has asset-defined reach). QuickStrike returns the weapon descriptor,
    so CanExecute/GetTargeting no longer DuplicateObject. FindAttackDescriptor renamed FindTargetingDescriptor.
- C4 done (78b68f5):
  - UUnitViewModel: RefreshFromUnit split into RefreshHealth/Effects/Defense/Statline (+bDefending, FlankTurns)/Passives/
    Weapons/Charges/Abilities/ActState; RefreshAll at Bind and turn boundaries; Name/Portrait set once in Bind.
    Event map: Health/Died -> Health+ActState; Status -> Statline+Abilities+ActState; StatsModified -> Health+Defense+Statline;
    EffectsChanged -> all but Passives/Charges (effects change stats/statuses/weapons without own events).
  - OnUnitStatusChanged is declared but never broadcast (statuses reach the VM via effects/turn boundaries).
  - EffectBadge: static FTextFormat. LoadSynchronous kept: TSoftObjectPtr returns the loaded object without I/O after first load.
  - AutoAttack: FindAttackDescriptor (select + resolve) shared by CanExecute and GetTargeting.
- C6 done (build OK, BPs compile, PIE in en and ru by the user; see git log "MVVM C6"):
  - Text is FText from the source data on (user's choice): UnitDefinition::UnitName, UnitAbilityDefinition::AbilityName,
    FAbilityDisplayData Name/Description/TargetingInfo, VM texts, FWeaponDetailsView; logs use ToString().
    TacLogSubsystem names stay FString (combat log not localized yet).
  - Enum texts: UAbilityTypesLibrary::GetDamageSourceText / GetTargetReachText (LOCTEXT switch); not UEnum display names
    (UMETA DisplayName is editor-only). To*String helpers removed.
  - SetEquipped private (friend UUnitViewModel), equip early-out; MaxUses cached in Bind; Battle/Unit VM fields all have Getter.
  - Widget runtime state: every bare UPROPERTY() in Tactical/HUD + controller is Transient.
  - UnitInfoPanel: only GetShownUnitField; the unit is read through the Battle VM property of that name (checkf in Init).
  - ArmourSetup::FromDefense deleted; AllSources iterates StaticEnum<EDamageSource>.
  - Hover: SetHoveredUnit requires a unit (HoveredUnit never cleared); controller caches the subsystem in BeginPlay.
- Localization (user request, with C6): target "Game" in Config/Localization/Game.ini (gather Source/KBS + Content/_KBS,
  en native, ru); output Content/Localization/Game; CulturesToStage en/ru. ru: all 262 entries translated.
  Workflow and pitfalls: memory "localization-pipeline". English is the source culture in every asset and widget.
  - Asset texts keyed: definition names NSLOCTEXT("<Class>", "<Asset>.<Field>"), DA_HudVisual TargetLabels HudVisual/TargetLabel_<Reach>;
    key conflict fixed (KBS/ProtectEveryoneRewardDesc). WBP placeholders overwritten by C++ and glyphs are INVTEXT.
  - Open: combat log text is FString (not localizable); 7 FText::FromString literals in UI C++;
    WBP_UnitDetailsPopup ExpValue/LevelValue are never set by C++ (show "0").
- C7 done (build OK, BPs compile, PIE by the user):
  - FWidgetSlotPool (UI/Common/Widgets): USTRUCT, Init(Owner, Class, Container, OnCreated(Slot, Index)) in NativeConstruct,
    Release in NativeDestruct; a fill is HideAll + Acquire<T>() per item (Acquire makes Visible, HideAll collapses).
    Slot N is child N, so the spellbook sets its grid cell once in OnCreated and binds slot delegates once there.
  - Used by UnitInfoPanel (passives/effects/weapon badges), UnitDetailsPopup, UnitSpellbookPopup (no more RemoveFromParent
    of the clicked slot), ActionHistoryPanel, UnitChargePanel (ShownTags dropped). TurnQueue/AbilityPanel are fixed rows.
  - Pooled slot setups must reset everything they show: ActiveAbilitySlotSnapshot::Show and UnitChargeSlot::Setup now hide
    the icon when there is none. PassiveAbilitySlot::Clear / WeaponSlot::Clear deleted (pool-only).
  - UnitInfoPanel medallion: 5 fields -> MarkMedallionDirty, NativeTick redraws once; unit switch draws immediately.
  - Not pooled: WeaponSlot effect icons (recreated per ApplySetup).
- C8 done (build OK, BPs compile, PIE by the user):
  - CombatLog: VM caps Lines at MaxLines (200, constexpr), panel joins all lines per change (bounded), scrolls to end only
    if it was at the end. Single LogText kept (user's choice).
  - Spellbook popup: TObjectPtr widgets, no null checks, LogKBSUI deleted (unused), bIsProcessingClick removed (synchronous,
    guarded nothing). Close not deferred: pooled slots are only hidden now, the clicked slot is not removed.
  - UUnitViewModel::LastSpell (FieldNotify, set on equip of a spellbook ability, kept across turns); AbilityPanel binds it.
  - TeamPanel auto-switches only when the acting side changes (ActingSide), the player's toggle holds otherwise.
  - Details popup portrait: full art by design (comment).
- C9 done (build OK, BPs compile, PIE by the user):
  - UUnitAbility::OnTriggered (native, no params) + protected NotifyTriggered(). Called in TryFireReactionAttack (also
    BraceForImpact, unobserved), ArmourPenetration, ServeAndProtect, EvasiveStance, HistoryActionPassive (after OnTriggered),
    DefensiveInfantry, ApplyEffectPassive, Paveesa (only if damage changed). Summoned despawn: no notify (unit leaves).
  - UAbilityInventoryComponent::OnPassivesChanged (Add/RemovePassiveAbility) -> UUnitViewModel::RefreshPassives (reuses VMs
    by ability; no longer in RefreshAll).
  - UPassiveAbilityViewModel: Icon/Tooltip fixed at Bind (tooltip key UnitViewModel/PassiveTooltip kept), FieldNotify ProcCount.
  - UPassiveAbilitySlot: Show(VM) = snapshot (details popup), Follow(VM) = Show + bind ProcCount (info panel), plays the
    optional ProcFlash widget anim on change (not on bind). FAbilityBadgeSetup deleted (no users).
- NEXT: Part C complete; only the END OF REFACTOR content list (user's) remains.

# Architecture facts the fixes rely on
- UTacHudViewModelSubsystem builds unit VMs on Control->TurnReadyForStart (grid ready -> turn ready -> ReadyForStart builds HUD);
  TacticalHUD checkf(ViewModels->IsReady()). Control-plane hooks with no subscribers are intentional phase points.
- Panels get FTacticalHudContext{Visual, ViewModels} via Init from TacticalHUD::NativeConstruct; Init may rerun (HUD re-construct),
  so Init-time state is reset in Init and released in NativeDestruct.
- Every NativeConstruct bind needs a NativeDestruct unbind (spellbook slots are re-parented and rerun NativeConstruct).
- Input: widget -> panel -> FOnAbilityRequested / FOnUnitDetailsRequested / FOnSpellbookRequested (HudRequests.h) -> HUD ->
  ViewModels->ResolveAbility -> TurnSubsystem->AbilityClicked.
- Details popup is a snapshot of the unit VM on open (user's choice, no live binding).

# PART C - review fixes (review of 83ef658..HEAD)
Each phase: fix, build, WBP check if BP API changed, PIE (user), commit.

## C1. Optional abilities list (bug) - DONE
- UUnitViewModel::RefreshAbilities builds OptionalAbilities from Inventory->GetAvailableActiveAbilities(), which filters by
  IsAbilityAvailable:
  - OnAbilityAvailabilityChange refreshes only the ability VM, not the unit's list -> bar is stale until the next unit event.
  - Unavailable abilities vanish instead of showing the Disabled slot state (Disabled only happens when listed but !CanExecute).
  - UnitDetailsPopup uses the same list -> a stunned/fleeing/silenced unit shows no abilities.
- Fix: list all optional abilities (inventory order); slot state from bAvailable. Check the MAX_ACTIVE_ABILITY_SLOTS warning still fits.

## C2. Turn queue consistency (bug) - DONE
- RefreshTurnQueue runs only on TurnStart: deaths, initiative effects (haste) and turn end leave the queue stale until the next turn.
  Refresh also on TurnEnd and on unit death / initiative change (or a turn-order-changed event from the turn subsystem).
- UTurnQueueViewModel::SetQueue fires Current and Upcoming separately -> views see new Current with old Upcoming.
  Make the queue one FieldNotify struct (Current + Upcoming) or one field the panel binds.
- FTurnQueueEntry: replace the "Initiative < 0 = waiting" convention (UnitTurnQueueSlot.cpp) with an explicit bWaiting.

## C3. ActiveAbilitySlot icon (bug) - DONE
- SetAbility: when the new ability has no icon, the previous texture stays visible (icon visibility never reset).
- The DynMaterial null check hides a contract violation: checkf the material once, always set/clear the icon.
- A slot set to null while hovered never sends unhover -> AbilityPanel tip may keep a stale ability.

## C4. Unit VM refresh granularity (performance, event ordering) - DONE
- Every unit event calls RefreshFromUnit: rebuilds name, portrait, effects, armour, statline, passives, weapons
  (GetEffectsTooltips text), charges, abilities and Refresh() on every ability VM.
  A lethal hit = OnHealthChanged + OnUnitDied + OnUnitStatsModified + OnActiveEffectsChanged = 4 full rebuilds.
  Turn start and turn end each run a full rebuild for every unit (RefreshTurnStates).
- EffectBadge::FromEffect calls Image.LoadSynchronous inside that loop (also UnitChargeSlot); FText::Format pattern built per call.
- Fix: split into RefreshHealth / RefreshEffects / RefreshDefense / RefreshStatline / RefreshAbilities etc., map each event to
  what it touches; full refresh only at Bind and turn boundaries. Name/Description/Portrait are fixed -> set once in Bind.
- Transient state: ChangeUnitHP broadcasts OnHealthChanged before HandleDeath sets dead -> views get Health{0, bDead=false}
  for one notification. Harmless now; keep in mind if death presentation hooks the health field.

## C5. Lifecycle and ownership - DONE
- UTacHudViewModelSubsystem: Team->OnUnitAdded (AddUObject) never removed; UUnitViewModel::Bind / UAbilityViewModel::Bind
  subscriptions (unit, effects, inventory, history, charges, ability) never removed. Add Unbind and call it from Deinitialize.
- HandleTurnReady: checkf(!bReady) - a second TurnReadyForStart would duplicate VMs and subscriptions.
- AbilityViewModels map keeps strong refs to removed abilities; prune on removal or accept and document.
- TacticalHUD battle result popup: not tracked or removed in NativeDestruct; a HUD re-construct after the battle ends creates a
  second popup (Bind runs the handler once). Keep a TObjectPtr and remove it in NativeDestruct.
- UnitSpellbookPopup: InitializePools on every NativeConstruct grows the pool per HUD re-construct (release in NativeDestruct like
  UnitDetailsPopup); NativeDestruct calls Super before Clear (reverse of all other widgets).
- Shared ModalBlocker: hiding either popup collapses it while the other may still be open (ref-count or check both popups).
- No ShouldCreateSubsystem: the VM subsystem (like the other tactical subsystems) exists in every world; plan said tactical only.

## C6. API design - DONE
- UAbilityViewModel::SetEquipped is public -> widgets can write VM state; make it private + friend UUnitViewModel.
  HandleActiveAbilityChanged re-equipping the same ability fires false->true; early-out when unchanged.
- UAbilityViewModel::Refresh calls GetAbilityDisplayData() only for MaxUses; cache MaxUses in Bind.
- FieldNotify consistency: CurrentUnit, HoveredUnit, EquippedAbility lack Getter; mixed UPROPERTY() / UPROPERTY(Transient)
  for runtime widget state.
- UUnitInfoPanel: GetShownUnitField + GetShownUnit must agree; one virtual returning the field id, getter derived from it.
- Localization: VM text is FString (Name, Description, DamageTypes, TargetType, ability texts). Move to FText;
  DamageSourceToString (switch) and TargetReachToString (map) duplicate UENUM DisplayName -> UEnum::GetDisplayValueAsText.
- ArmourSetup::FromDefense has no callers -> delete. AllSources iterates uint8 Physical..Mind (assumes contiguous enum).
- SetHoveredUnit "null clears" is never used (controller only sends non-null); controller fetches the subsystem per hover change
  -> cache in BeginPlay.

## C7. DRY: widget pools - DONE
- Four pool implementations: UnitInfoPanel::EnsureSlot, UnitDetailsPopup PrefillPool/AcquireSlot/ClearSlots,
  UnitSpellbookPopup::GetOrCreateAbilitySlot, ad-hoc loops in ActionHistoryPanel / UnitChargePanel.
  Hiding differs (Clear() vs Collapsed). Extract one helper (or use FUserWidgetPool, Blueprint/UserWidgetPool.h).
- UnitInfoPanel::RefreshMedallion is bound to 5 fields: 5 redraws on unit switch, several per full refresh.
  Give the VM one medallion field or coalesce (dirty flag, apply once).

## C8. Smaller widget issues - DONE
- CombatLogPanel: whole accumulated text re-set per line (quadratic over a battle); UCombatLogViewModel::Lines unbounded;
  ScrollToEndNextTick always jumps to the end even while the player reads older lines.
- UnitSpellbookPopup: null checks on BindWidget members (CloseButton, TitleText), raw UTextBlock*/UButton* instead of TObjectPtr,
  DEFINE_LOG_CATEGORY(LogKBSUI) in this cpp, comments restating code.
  Slot click -> OnAbilityRequested -> close -> RemoveFromParent of the clicked slot inside its own OnClicked; works (Slate keeps
  the path alive) but deferring the close to next tick is safer.
- AbilityPanel: spellbook "last spell" slot is cleared on every unit change, so it is empty on the unit's next turn;
  if it should persist, it belongs on the unit VM.
- UnitDetailsPopup: portrait uses the raw texture, ignoring Center/Radius/bMirrored (comment if intended).
- TeamPanel: switches to the enemy team on every current-unit change, overriding the player's toggle (confirm intended).

## C9. Passive proc reporting (feature; after C6-C8, user's choice)
- Today: no ability-level proc event; procs only reach the UI as combat log text. Logged ad hoc: EvasiveStance, HistoryAction,
  ArmourPenetration, ServeAndProtect, Summoned, CounterReaction (via UUnitAbility::TryFireReactionAttack).
  Silent: Paveesa (OnResultApplied), ApplyEffectPassive (UnloggedSteps at battle start).
- Gameplay: native FOnPassiveTriggered OnTriggered + NotifyTriggered() on UUnitAbility; call at every Reaction log point and
  in the silent ones. Per-hit modifiers (Paveesa) notify only when they actually changed the result.
- VM: UPassiveAbilityViewModel (name/icon/tooltip fixed at bind, FieldNotify ProcCount). UUnitViewModel::Passives becomes
  TArray<TObjectPtr<UPassiveAbilityViewModel>>; refresh the list on inventory change (GrantAbility effect, RemovePassiveAbility).
- Widget: PassiveAbilitySlot binds ProcCount, plays a short flash anim on change (skip the initial bind run).
  Check every view using Passives (unit panels, details popup).

## Reviewed as OK
- GridDataManager::SpawnUnit adds to team after spawn + placement (no add/remove on failure).
- FUnitArmour: FindOrAdd / Find replace operator[] on missing keys (real crash fix).
- Action history display split (shared ActionTypes in DA_HudVisual, per-unit descriptions); checkf on missing type is by contract.
- Ordering via TurnReadyForStart; FViewModelBindings (weak lambda, Reset in dtor).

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
