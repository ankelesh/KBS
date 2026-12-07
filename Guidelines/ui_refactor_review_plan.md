# CURRENT STATE (update on resume)
- Branch mvvm-ui-migration. MVVM migration and its review fixes are done (Parts A-C, see git log "MVVM B*"/"MVVM C*").
  Part D (review of the C fixes) below is next.
- Builds: Rider MCP build_solution_start; real result is "Result:" in %LOCALAPPDATA%\UnrealBuildTool\Log.txt
  (Rider may report "failed without diagnostics" on success). No builds while the editor runs.
  In auto mode the classifier may deny build_solution_start: then the user builds from Rider; just read the log.
- WBP check after a build (editor running): compile every WidgetBlueprint whose generated class derives from a touched C++ class
  (BlueprintEditorLibrary.generated_class + MathLibrary.class_is_child_of, compile_blueprint, read status) - catches removed BP API.
- Visual checks: PIE by the user; avoid capture_image (editor crashed after a failed capture).
- Known, not this branch: FTurnChangePayload enums NewTurnTeam/ChangeKind uninitialized (TacLogPayloads.h:123) -> editor LogClass error.
- Debug tip: if VM->widget data is in doubt, add temporary UE_LOG and read via Rider ue_get_logs (pattern filter);
  if a color is wrong while C++ sets it right, check the WBP brush tint (multiplies ColorAndOpacity).
- Open from earlier parts (not scheduled): combat log text is FString (not localizable); 7 FText::FromString literals in UI C++;
  WBP_UnitDetailsPopup ExpValue/LevelValue are never set by C++ (show "0").

# Architecture facts the fixes rely on
- UTacHudViewModelSubsystem builds unit VMs on Control->TurnReadyForStart (grid ready -> turn ready -> ReadyForStart builds HUD);
  TacticalHUD checkf(ViewModels->IsReady()). Control-plane hooks with no subscribers are intentional phase points.
- VMs live as long as the world; their gameplay subscriptions are never removed (subsystem removes only its own in Deinitialize).
- Panels get FTacticalHudContext{Visual, ViewModels} via Init from TacticalHUD::NativeConstruct; Init may rerun (HUD re-construct),
  so Init-time state is reset in Init and released in NativeDestruct.
- Every NativeConstruct bind needs a NativeDestruct unbind (spellbook slots are re-parented and rerun NativeConstruct).
- Slot lists use FWidgetSlotPool: Init in NativeConstruct, Release in NativeDestruct; a fill is HideAll + Acquire<T>() per item;
  pooled slot setups must reset everything they show.
- Input: widget -> panel -> FOnAbilityRequested / FOnUnitDetailsRequested / FOnSpellbookRequested (HudRequests.h) -> HUD ->
  ViewModels->ResolveAbility -> TurnSubsystem->AbilityClicked.
- TacticalHUD: one modal popup at a time (ActivePopup); details popup is a snapshot of the unit VM on open (user's choice).
- Unit VM: per-area Refresh* mapped to events; RefreshAll only at Bind and turn boundaries; passives refresh on OnPassivesChanged.
- HUD timing: VMs follow gameplay delegates, so the HUD leads the presentation sequence (accepted in D1).
- Turn order initiative is rolled per round; stat changes mid-round don't reorder (accepted in D1).

# PART D - review of the C fixes (14c0cf4..08b7677)
Each phase: fix, build, WBP check if BP API changed, PIE (user), commit.

## D1. Event ordering vs presentation - DONE (accepted, user's choice)
- Resolved: the whole HUD (HP, effects, log, procs, queue) updates at resolve time, ahead of animations; accepted as is.
  Real fix (separate task, not scheduled): player broadcasts OnEventPresented(EventId), VMs refresh from that / log payloads.
- ServeAndProtect: a proc per covered hit, kept (matches its one log event per hit).
- Initiative: rolled once per round (RolledInitiative); mid-round stat changes apply next round, and the HUD shows the real
  order. Dead UpdateAndResort/UpdateUnitAndResort/FRolledInitiative::UpdateBasic removed.
- Original notes:
- NotifyTriggered fires inside combat hooks (OnCalculating / OnBeingTargeted / OnResultApplied), and OnTurnOrderChanged inside
  TacTurnSubsystem::HandleUnitDied: ProcFlash plays and dead units leave the turn queue before the presentation layer animates
  the hit/death. Options: accept; or drive proc/queue updates from the log event / presentation action.
- ServeAndProtectPassive: NotifyTriggered is outside `if (bFirstCover)` -> a proc per covered hit, Interfere once per unit.
  Decide which counts as a proc.
- Initiative changes (haste etc.) don't raise OnTurnOrderChanged: shown initiative is stale until the next TurnStart.

## D2. Unit VM state (bug)
- D2.1 DONE: initial HandleActiveAbilityChanged moved after RefreshAll in Bind.
- D2.2 DONE (reviewed as OK, user confirmed): re-adds are always new instances (factory/NewObject, new AbilityId), removed
  passives are Unsubscribed so the dropped VM never procs; new grant -> ProcCount 0 is correct. Stale hidden slots = D4.
- Original notes:
- UUnitViewModel::Bind calls HandleActiveAbilityChanged before RefreshAll, so Spellbook is empty and a unit starting with a
  spell equipped never sets LastSpell. Set LastSpell after the first RefreshAbilities (or refresh abilities before equip).
- RefreshPassives: a passive removed and re-added gets a new UPassiveAbilityViewModel; the old one stays subscribed to
  Ability->OnTriggered (AddUObject, never removed) and ProcCount restarts at 0. Unbind dropped VMs, or keep VMs per ability
  like AbilityViewModels.

## D3. Naming: OnTriggered (API) - DONE (built, PIE pending)
- Hook renamed UHistoryActionPassive::OnTriggered -> OnTrackedAbilityUsed (it reacts to the owner's ability use, not a proc);
  UUnitAbility::OnTriggered/NotifyTriggered delegate kept. Non-UFUNCTION virtual, no BP impact.
- Original notes:
- UHistoryActionPassive::OnTriggered() (virtual hook) hides the new UUnitAbility::OnTriggered delegate;
  HistoryActionPassive.cpp calls `OnTriggered(); NotifyTriggered();` side by side. Battle effects use NotifyOnTriggered.
  Rename the delegate (e.g. OnProc / NotifyProc) or the hook.

## D4. FWidgetSlotPool hardening - DONE (built, PIE pending)
- Init takes optional FOnSlotHidden, run by HideAll per shown slot; passive slots Unfollow, spellbook SetAbility(nullptr)
  (ResetAbilitySlots removed). Release = HideAll + reset Owner/SlotClass/Container/callbacks. Copy deleted (+WithCopy=false).
- Original notes:
- HideAll leaves hidden slots bound: passive slots hidden after a unit switch keep Followed + bindings to the previous unit's VMs
  (can play ProcFlash while collapsed). Spellbook unbinds by hand (ForEachShown + SetAbility(nullptr)) -> inconsistent.
  Add an optional OnHidden callback (set in Init) run by HideAll; spellbook and passive slots use it.
- Release doesn't reset Owner/SlotClass/Container -> Acquire after Release passes checkf(Owner). Reset them.
- USTRUCT is copyable while owning widgets and a TFunction capturing `this`; delete copy ops (keep UPROPERTY GC reporting).

## D5. Performance nits - DONE
- Log-only calls use UUnitAbility::GetLogName() (definition asset name, culture-independent). Other items: notes, kept.
- Original notes:
- Log-only GetAbilityDisplayData() calls (TacAICombatService, ActionsProcessingState, CheckAbilitiesAndSetupTurn) run CanExecute
  (targeting query) + FText::Format for a name: use GetConfig()->AbilityName.
- RefreshTurnState -> RefreshAll for every unit at turn start and end (2xN full rebuilds per turn): by design, keep in mind.
- UnitInfoPanel medallion redraws a frame after Armour/Statline (dirty flag + NativeTick): invisible now, note only.
- CombatLogViewModel::AddLine RemoveAt(0) shifts up to 200 strings per line past the cap: ring buffer only if it shows up.

## D6. Small consistency - DONE
- ShownUnitProperty: accepted (C6), contract documented at GetShownUnitField + Init checkf.
- EffectBadge and ActionHistorySlot (was INVTEXT) tooltip formats -> NSLOCTEXT; 2 new keys for the next gather (ru: copy).
- Original notes:
- ShownUnitProperty: reflection on the FieldNotify name ties field id to property name; checked only at Init. Accept (user's
  C6 choice) or document in UnitInfoPanel.h.
- EffectBadge tooltip format uses FText::FromString("{0}\n{1}") while other tooltips use NSLOCTEXT: align.

## Reviewed as OK
- PreviewDamage doesn't dispatch passive hooks -> previews never count procs.
- HandleBattleResultChanged hides both popups before ShowPopup -> one-popup checkf holds.
- Static FTextFormat recompiles on culture change.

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
