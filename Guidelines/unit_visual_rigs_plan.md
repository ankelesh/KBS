# Unit visual rigs (branch `units-addition-mounts`)

Goal: units made of several animated rigs (rider + mount, wings, crew, pair units). Visuals only, no gameplay "mounted" concept yet.
Test unit: `DA_empire_horse_archer` = UltimateHorsePack horse + Medieval_infantryman rider. Stays 1 cell; the horse overlapping the next cell is accepted.

## Decisions
- **Data-driven rigs**, not prefabs. A rig = meshes on one skeleton + an AnimBP + an animation set.
- `UUnitRigDefinition` (new, reusable asset): `Meshes`, `AnimationClass` (`TSubclassOf<UUnitAnimInstance>`), `AnimationSet`.
- `UUnitVisualDefinition` = the unit's look: portrait fields + `TArray<FUnitRigSlot> Rigs` + `FName AnchorRigId`.
- `FUnitRigSlot`: `RigId` (named, not an index), `Rig`, `ParentRigId` (None = root), `ParentSocket`, `RelativeTransform`.
- Anchor rig = the gameplay focus: attack montages, muzzle sockets, weapon attach, the rig presentation waits on.
- **One component, one code path**: `UUnitVisualsComponent` holds N `FUnitRigInstance` structs. One rig is just a list of one.
- **Narrow faÃ§ade**: nothing outside the component touches skeletal meshes or anim instances directly.
- Montage by tag: each rig plays its own match. Presentation waits on the anchor's montage (or on the only match); other rigs run fire-and-forget.
- Moving and dead state are pushed to all rigs. A child rig's mesh ticks after its parent's.
- Shapeshift = `SwapVisualDefinition`, which rebuilds every rig. Only allowed between presentation steps.

## Rejected (don't re-discuss)
- **Prefab / BP visual actor at runtime**: child-actor problems, shapeshift needs actor respawn, logic drifts to BP, weak validation, writing BP component trees via script is fragile. Data â†’ BP conversion is the expensive direction.
- **`AUnit` BP subclass per unit**: breaks shapeshift (the actor class can't be swapped).
- **Copying BP component templates into `AUnit` at runtime**: a hack (skips the construction script, depends on engine internals).
- **Dedicated mount-only field (option B)**: covers riders only; wings, chariots and pair units would each need a special case.
- **Anim/animation set fields per mesh (option A)**: wrong level, roles implicit.
- **Subclassing the visual definition per kind** (mounted, wingedâ€¦): combinations explode, shapeshift crosses kinds.
- **Separate mount actor / merged skeleton**: splits unit identity / needs DCC work.
- **Separate single-rig and multi-rig components**: consumers branch, shapeshift swaps a component.
- **Int `ParentRigIndex`, `bIsAnchor` per slot**: fragile on reorder / zero-or-two anchors.

## Deferred (additive, build when needed)
- Material overrides per slot (recolours without duplicate rigs): add with the first variant.
- Live rig preview actor with "apply transforms to asset" (visual editing).
- "Squeezer": bake an authoring-only BP into rig slots (BP â†’ data). Build when chariots or pair units hurt.
- Instanced rig features (`EditInlineNew`): Niagara, any scene component, spline tail.
- Gait sync between rigs (rider AnimBP reads the horse's anim instance).
- Picking limited to the anchor / cell proxy.
- Horse death: placeholder now; ragdoll (`PHYS_Horse`) or a sourced animation later.
- Mounted ability changes (gameplay).

## Asset facts
- Horse: `SKEL_Horse`, `SK_Horse` / `SK_HorseWithSaddle`, sockets `RiderSocket` / `ArmoredRiderSocket` on `Spine1_M`. Animations: idle, walk, canter, attacks, 4-way hit, rearing. No death animation. `ABP_Horse` is a plain AnimInstance.
- Rider animations (`A_Rider_*`, `BS1D_RiderMovement`) are on UE5 `SKEL_Mannequin`. The infantryman has its own skeleton. Existing `RTG_swordsman_retargeter` goes from the UE4 archer mannequin, so a new UE5 Manny â†’ infantryman retargeter is needed.
- No mounted shooting animations: use an upper-body slot in the rider AnimBP with the existing attack montages.
- 9 visual definitions / 9 animation sets / 31 unit definitions to migrate.

## Phases
1. **C++ rigs + faÃ§ade** (editor restart): see below. **Done** (built 2026-12-09).
2. **Migration script**: each visual definition â†’ `DA_rig_<unit>` next to it plus one anchor slot. Dry-run, apply, PIE check. **Done** (9 rigs, RigId `Body`). Phase 3: relax rig skeleton rule (archer cloak is cross-skeleton via leader pose): check follower bones exist on the primary instead.
3. **Remove legacy fields** (editor restart). **Done**; cross-skeleton followers are a validation warning (no bone check).
4. **Done.** **Horse archer assets**: UE5 Manny â†’ infantryman retargeter, retargeted rider animations, `ABP_rig_horse` / rider ABP (children of `UUnitAnimInstance`), animation sets, `DA_rig_horse`, horse archer visual definition. AnimBP graphs may need manual work.
   - Done (scripted): `Characters/Base/Rigs/RTG_Manny_to_infantryman` (IK_Rider â†’ IK_swordsman_rig); `Humanoid/Mounted/Anim_Rider_{Idle,SlowWalk,Rearing}`; `Montages/Horse/AM_horse_hit`, `AM_horse_death_placeholder` (rearing, no auto blend out); `Anim_blueprints/Mounts/ABP_rig_horse` (empty graph), `Humanoids/ABP_rig_rider` (copy of ABP_archer_base); `Data/Units/Mounts/Horse/{DA_rig_horse, DA_horse_animset}`; `Data/Units/Empire/Ranged/horse_archer/{DA_rig_horse_archer_rider, DA_horse_archer_rider_animset, DA_empire_horse_archer_visual}` (Horse root, Rider on `RiderSocket`, anchor Rider), assigned to `DA_empire_horse_archer`.
   - Manual (done by user): AnimBP graphs (horse locomotion + slot; rider mounted clips + upper-body layered slot from `spine_01`).
   - Rider slot transform: rotation (P 90, Y -90), location (2.5, -102.2, 0). `RiderSocket` axes are rotated, and the pack's rider clips are authored with the root at the horse origin; the offset puts the root there while still following the spine. Confirmed visually.
   - Gap (closed in phase 6): the horse archer's Sabre weapon now carries `Animation.Attack.Melee`.
5. **PIE test**: idle, move, attack (bow + sabre), hit, death placeholder.
   - Passed: facing, rider seat, idle, move, bow attack, hit, death (placeholder). Sabre: passed in phase 6 (PIE bow, sabre, bow, 2026-12-09).
   - Horse death: the horse returns to idle after the rearing montage. Probable cause (not confirmed in the log): the montage cleanup hard-stops companion montages, and `ABP_rig_horse` ignores `bIsDead`. Fix with the deferred horse death (ragdoll / sourced animation + dead state in the ABP).
6. **Visual state tags + weapon swap** (editor restart). **Done**, built and verified in PIE 2026-12-09. Design below ("Phase 6 â€” visual state").
   - Replaces the "sabre needs a second weapon mesh attach" gap: the bow/sabre swap, thrown-spear hide/reload and wing fold/unfold are all the same mechanism.
   - Companion rigs resolve montages by exact tag, the anchor keeps the parent-tag fallback (`ResolveMontages`).

## Phase 1 â€” C++
- `Classes/GameMechanics/Units/Components/Config/UnitRigDefinition.h` (new): `UUnitRigDefinition`.
  - Validation: exactly one primary skeletal mesh, all skeletal meshes on one skeleton, `AnimationClass` set.
- `UnitVisualDefinition.h`:
  - add `FUnitRigSlot`, `Rigs`, `AnchorRigId`;
  - move `MeshComponents` / `AnimationClass` / `AnimationSet` to category `Legacy` (read by the migration script only, removed in phase 3);
  - validation: unique RigIds, parent exists, no cycles, depth â‰¤ 2, anchor exists.
- `UnitVisualsComponent.h/.cpp`:
  - `FUnitRigInstance` (RigId, meshes, primary mesh, animation set);
  - build the slot tree (parents first, attach to parent socket, child ticks after parent);
  - per-rig pose copying and anim class;
  - `ClearAllMeshComponents` tears down all rigs.
- FaÃ§ade API (replaces `GetPrimarySkeletalMesh` / `ResolveAnimation` usage):
  - `GetAnchorSocketLocation(FName)` (checkf that the socket exists) â†’ `CombatStepConverter.cpp:166`;
  - resolving a tag returns (anim instance, montage) per rig, with the waited-on rig first â†’ `CombatStepConverter.cpp:32`;
  - `SetIsDead` / `SetIsMoving` â†’ all rigs;
  - `AttachWeaponMesh` â†’ the anchor.
- `MontagePlaybackHelper`: the context carries the target `UAnimInstance` instead of `FindComponentByClass<USkeletalMeshComponent>` (that takes the first mesh found: the horse would win).
- `GridDataManager.cpp:57` (`GetAllMeshComponents`): unchanged, covers all rigs.
- Runtime reads only `Rigs`. Units show nothing until phase 2 runs in the same session.

## Phase 6 â€” visual state (design, decided)
Problem: units change what is shown between and during actions (bow <-> sabre, held spear hidden on throw and back on reload, wings folded for move/throw and open again). Weapons and abilities know nothing about presentation; the unit's visual data decides.

**Audit before this phase**
- Only 4 native tags exist (`UnitVisualTags.cpp`): `Animation.Attack/HitReaction/Death/Flourish`. No `Animation.Attack.*` subtags, no ini tags.
- `FWeaponData` has `AnimTag` but no mesh/socket. `AttachWeaponMesh` / `DetachWeaponMesh` have no callers (dead; Attach returns void so it can't be detached). The bow is presumably a static mesh in the rider rig's `Meshes`, always visible (verify in editor).
- `FTacLogCombatStep` carries `WeaponAnimTag` + `WeaponDeliveryManifest`, nothing about held weapons.
- Sequence player: flat list; an action that calls `FinishExecution` inside `OnExecute` completes synchronously (fire-and-forget by order); `KeepForSequence` never gates; sequences are enqueued first and played later, so build-time state is stale.

**Model**
- The weapon/ability `AnimTag` is the **cue** (what happened). Gameplay emits only the cue; it knows no visual state.
- **Visual state** = `FGameplayTagContainer` in `UUnitVisualsComponent`, unit-wide, presentation-only (`Visual.Held.Bow`, `Visual.Held.Sabre`, `Visual.Held.Spear`, `Visual.Wings.Open/Folded`). API: `SetVisualTag(Tag, bool)`, `HasVisualTags(Container)`; resets to the definition's defaults on `SwapVisualDefinition`. Mesh visibility refreshes on change.
- **Mesh binding**: `FUnitMeshDescriptor::VisibleWhen` (tag container, empty = always visible). Ownership of weapon/wing meshes lives in the rig data, not the weapon.
- **Cue reactions** live on `UUnitRigDefinition` (rig owns its meshes; reusable under any mount). Entry: `Cue` (parent-tag fallback like montages), `Requires`, `Result` (add/remove). The component merges all rigs' reactions: `ResolveCue(Tag)` returns data only, builds no actions.
- **Transitions**: optional montages in the animation set keyed by tag (`Visual.Transition.Equip.Sabre`). Companion rigs match exactly (see above).
- No restore action: the bow returns lazily when the next cue requires `Visual.Held.Bow`.
- The combat step needs **no change** for combat cues. A cue with no attack (reload) needs a step that carries a cue tag: check for an existing one, else add a small cue step.

**Presentation**
- `UMontagePresentationAction` (Core): add protected virtual hook `OnMontageExit(EVisualActionResult)`, called from `HandlePlaybackFinished`. Core stays `AActor`-only.
- `UTacticalMontagePresentationAction` (new, `Presentation/Tactical/Actions`, twin of `UTacticalMovePresentationAction`): holds `FVisualStateGate` (`SkipIfAllActive`, `OnExit` add/remove tags), casts the actor to `AUnit` with `checkf`.
  - Gate already satisfied -> finish immediately (Completed).
  - No montage -> apply effects, finish (the helper's `checkf(Montage)` stays; this path never reaches the helper).
  - Otherwise `Super::OnExecute`; effects applied from `OnMontageExit`. `Instant` mode applies tags without a montage.
- Cue converter helper (Tactical, free function): `AppendVisualCueActions(Unit, Cue, Phase, OutActions)`. Called by combat, spell, move, flee converters.
  - Each `Requires` tag -> transition montage action with `SkipIfAllActive` before the swing. Idempotent at execution, because state at build time is stale.
  - `Result` goes into the swing's own `OnExit`: the swing exits at the `Impact` early-exit notify = the release frame (held spear vanishes, then delivery starts).
  - Cues with no swing (reload): gate-only action plus the montage if the set has one.
- Wings fall out of requirements: `Ensure(Folded)` -> move -> swing; the next cue needing `Open` ensures it. No hand-built sequence.

**Rejected here**
- `UGroupPresentationAction` (await/fire-and-forget children): flat sequence + synchronous-finish actions + `KeepForSequence` + `Companions` already cover it.
- A generic "visual cue" action that knows cues: cue resolution is a converter concern; actions stay dumb.
- Gate on the base `UPresentationSequenceAction` or in `FMontageActionContext`: only montages need it now (rule of three); the context would pull `AUnit`/component into Core. Follow the `TacticalMove` precedent.
- Weapon/ability declaring required visual tags: presentation leaks into gameplay.
- Build-time projection of per-unit visual state across queued sequences.
- Notify-only approach: can't order across a move; logic hidden in montage assets. Notifies may still call `SetVisualTag` for frame-level toggles later.

**Steps**
1. Native tags: `Animation.Attack.Melee` (bow keeps `Animation.Attack`), `Visual.*` state and transition tags. (UE restart)
2. Component: state container, `SetVisualTag/HasVisualTags/ResolveCue`, visibility refresh. Remove dead `AttachWeaponMesh/DetachWeaponMesh`. (restart)
3. Rig data: `VisibleWhen` on `FUnitMeshDescriptor`, reactions table, validation (reaction tags used by some mesh or transition, cue tags known). (restart)
4. Core hook + `UTacticalMontagePresentationAction` + `FVisualStateGate`. (restart)
5. Cue converter helper; wire into `CombatStepConverter`, then move/flee/spell. Cue step for reload if no step carries one.
6. Assets: tag the bow mesh `Visual.Held.Bow` (+ rig default tags), add a sabre mesh `Visual.Held.Sabre`, melee weapon with `Animation.Attack.Melee`, rider reactions + `Animation.Attack.Melee` montage (upper-body slot), draw/sheathe transition montages if available. PIE: bow, sabre, bow again.
7. Open questions: does an existing step carry a cue tag for reload; does skip/Instant reach the right final state (gate applies tags without a montage).

## Phase 6 result (built, PIE-verified 2026-12-09)
**Code**
- Native tags (`UnitVisualTags`): `Animation.Attack.Melee`, `Visual.Held.{Bow,Sabre,Spear}`, `Visual.Wings.{Open,Folded}`, `Visual.Transition.Equip.{Bow,Sabre}`.
- `FUnitMeshDescriptor::VisibleWhen`, `FVisualStateChange`, `FUnitCueReaction` and `UUnitVisualDefinition::DefaultVisualTags` (in `UnitVisualDefinition.h`); `UUnitRigDefinition::CueReactions`.
- `UUnitVisualsComponent`: unit-wide `VisualTags`, `SetVisualTag` / `HasVisualTags` / `ResolveCue`, conditional-mesh visibility refresh (skipped while `VisualsRoot` is hidden, re-applied after a field-presence change). `AttachWeaponMesh` / `DetachWeaponMesh` removed.
- Validation: primary mesh may not have `VisibleWhen`; reaction needs a cue; warnings for empty reactions and for state tags no mesh of the rig uses; warning for unused `DefaultVisualTags`.
- `UMontagePresentationAction::OnMontageExit(EVisualActionResult ExitResult)` (called from `HandlePlaybackFinished`; the parameter is not named `Result`, which shadows the base member).
- `UTacticalMontagePresentationAction` + `FVisualStateGate`: gate satisfied -> finish immediately; no montage -> apply tags only; otherwise play and apply `OnExit` at the montage exit (the `Impact` notify for swings). `OnExit` applies on any exit result, so the end state is always reachable.
- `VisualCueActions.h/.cpp` (`TacticalLogConverters`): `ResolveMontageContext` (moved from `CombatStepConverter`) and `AppendVisualCueActions`, wired into `CombatStepConverter` for the swing.

**Decisions**
- Transition tag is derived from the required tag: `Visual.Held.X` -> `Visual.Transition.Equip.X`. It is optional; without a montage the state still flips.
- A transition's exit also removes the sibling tags under the same parent (Held.Bow vs Held.Sabre), so no restore action is needed.
- Reactions of all rigs are merged by union in `ResolveCue`; conflicting `Requires` across rigs are not detected by validation.

**Assets (horse archer)**
- `DA_rig_horse_archer_rider`: bow mesh `VisibleWhen Visual.Held.Bow`; `SM_Sword` (Medieval_infantryman) on `hand_r_weapon`, identity transform, `VisibleWhen Visual.Held.Sabre`; `CueReactions` for `Animation.Attack` (requires bow) and `Animation.Attack.Melee` (requires sabre).
- `DA_empire_horse_archer_visual`: `DefaultVisualTags = Visual.Held.Bow`. `DA_empire_horse_archer`: Sabre `AnimTag = Animation.Attack.Melee`.
- Animation: `Medieval_Peasant/anim_attack_4` retargeted with `RTG_Manny_to_infantryman` to `Humanoid/Mounted/Anim_Rider_Attack_Sabre`; montage `Montages/Humanoid/Attacks/AM_attack_sabre_rider` (DefaultSlot, `Impact` notify at 1.0s of 2.27s) mapped in `DA_horse_archer_rider_animset`.

**Known gaps / follow-ups**
- Move / flee / spell converters play no cue montages today, so `AppendVisualCueActions` is wired for combat only. No reload cue step exists (open question 7a: no existing step carries a cue tag for reload).
- No draw/sheathe transition montages; the swap has no draw animation.
- `Impact` time and sabre grip/scale were set by guess; tune by eye. The swing uses `DefaultSlot`, not the rider's upper-body slot.
- The "no montage for tag" dump warning no longer fires for swings (they no longer go through `MakeMontageAction`).
- Wings, thrown-spear hide/reload: designed but no assets or reload step yet.
- Open question 7b (skip/Instant reaching the right final state): resolved by code review. Instant playback fires `OnFinished`, so `OnMontageExit` applies the exit state; a satisfied gate finishes immediately.
- `UAoEReactionPresentationAction` (hit/death chains) still captures anim instances at build time (see Phase 7 review fixes). Needs a re-resolve step before a shapeshift can land between build and play.

## Phase 7 — branch review fixes (2026-12-09, editor restart needed, not built)
- **Stale anim instances**: sequences are built long before they play, and a visual swap destroys the anim instances captured at build time. `UTacticalMontagePresentationAction` now carries `MontageTag` + `EarlyExitNotifyName` and re-resolves `Context` (anim instance, montage, companions) in `OnExecute`. `MakeMontageAction` (combat flourish etc.) and `AppendVisualCueActions` build this action with tags only.
- **`SiblingTags`**: `checkf` that a state tag is nested as `Visual.<Group>.<State>`; a tag directly under `Visual` would otherwise remove every visual state.
- **Validation (`UUnitVisualDefinition::IsDataValid`)**: error when rigs require mutually exclusive tags of one group for the same cue (union merge in `ResolveCue` could never be satisfied); warning when the anchor animation set has no montage for a reaction cue (the parent tag's montage plays instead).
- **Component tidy**: `FUnitRigInstance` holds the `UUnitRigDefinition` instead of copying `CueReactions`; empty `Rigs` is a `checkf`. Null definition is still a soft return (units without visuals may exist).
- **Open**: AoE reaction chains not yet re-resolved at execute time; rule of thumb for new montage actions: carry tags, resolve at execute.

## Phase 8 — branch review (2026-12-09, ALL ITEMS DONE, not built, editor restart needed)
Scope: `units-addition-mounts` working tree (rigs, facade, visual state, tactical montage action, cue converter).

**Bugs / edge cases**
- [x] (fixed: `checkf(Definition)` in `InitializeFromDefinition`, visuals are required) `SetVisualTag` → `RefreshMeshVisibility` derefs `VisualsRoot` unchecked; `InitializeFromDefinition(nullptr)` returns before creating it → crash for a unit with no visuals. Same in `OnOwnerFieldPresenceChanged`.
- [x] `UAoEReactionPresentationAction` holds `FMontageActionContext` built at build time: anim instances go stale after a visual swap; `StopMontage` / companion loop call them unchecked. (Already open in phase 7.)
- [x] `UMontagePlaybackHelper::Play` now `checkf`s `AnimInstance`; any `UMontagePresentationAction` whose context doesn't fill it crashes (Core API doesn't enforce it).
- [x] (no change: no abort path exists, all exits go through `OnFinished`; units are never destroyed mid-montage) `ApplyExitState` runs only from `HandlePlaybackFinished`; abort / skip / unit destroyed or swapped mid-montage leaves state stale. Check `OnCleanup`.
- [x] (fixed: `UUnitRigDefinition::MergeCue` shared by `ResolveCue` and validation, checked per declared cue) Validation groups reaction conflicts by exact `Cue`, `ResolveCue` merges with parent fallback per rig: Rig A `Animation.Attack` + Rig B `Animation.Attack.Melee` can still yield exclusive `Requires` unflagged.
- [x] (fixed in `UUnitRigDefinition::IsDataValid` for reaction `Requires`/`Result.Add`; `checkf` stays as backstop) `Visual.<Group>.<State>` nesting is only a `checkf` in `SiblingTags` (fires at sequence build). Move to `IsDataValid`.
- [x] (no change: shapeshift off-field is impossible) `RefreshMeshVisibility` returns early while `VisualsRoot` is hidden, but newly built meshes start visible: swap while off-field shows them.

**Design / SOLID / DRY**
- [x] Dependency inversion: `UTacticalMontagePresentationAction` (Actions) includes `VisualCueActions.h` (Converters) for `ResolveMontageContext`; converter includes the action. Move resolver to the component or a Core helper.
- [x] Montage resolved twice (build-time probe in `AppendVisualCueActions` / `MakeMontageAction`, again at execute). Build time needs only a has-montage-or-reaction check.
- [x] `AppendVisualCueActions` creates `Swing` before deciding to add it (wasted object).
- [x] (fixed: `UUnitRigDefinition::StateTransitions` map + `ResolveTransition`; string chop removed; `TAG_VISUAL_TRANSITION_EQUIP_*` are the tags assets reference) `TransitionTagFor` derives tag by string chop (`Wings.Open` → `Equip.Open`) and duplicates unused `TAG_VISUAL_TRANSITION_EQUIP_*`. Use an explicit mapping.
- [x] (fixed: dropped write-only `Rig.Meshes`, `ConditionalMeshes` is a reflected `TObjectPtr` subset) Triple mesh bookkeeping: `SpawnedMeshComponents`, `Rig.Meshes` (write-only), `ConditionalMeshes` (raw ptrs, non-UPROPERTY). Keep one list.
- [x] (fixed: reads `Definition->AnimationSet`) `FUnitRigInstance` copies `AnimationSet` and also holds `Definition`.
- [x] `FCompanionMontage` / `FMontageActionContext::AnimInstance` are runtime pointers exposed `EditAnywhere, BlueprintReadWrite`; make non-reflected or `Transient`/`VisibleAnywhere`.
- [x] (fixed: redundant forward declarations removed) `UnitVisualsComponent.h` includes `UnitVisualDefinition.h` and also forward-declares `FUnitMeshDescriptor` / `FUnitRigSlot`.

**Event ordering / state**
- [x] `ResolveMontages`: anchor first only if it matches, else first non-anchor drives → waited-on rig (and `Impact` semantics) can change between cues. Document or require an anchor montage for gated cues.
 — FIXED (strict): only the anchor's montage drives (`bDrives`); no anchor match → other rigs play fire-and-forget and the action finishes at once. Validation: reaction cue not covered by the anchor's set (parent fallback) is an error when it has `Requires`, else a warning.
- [x] `StopMontage` hard-stops companions (probable horse-death cut). Add a per-companion "let finish" flag before deferred horse death.
 — FIXED: `StopMontage` stops only the driver; companions are fire-and-forget and finish on their own (no per-companion flag).
- [x] Only combat calls `AppendVisualCueActions`; a `Requires` cue on move / flee / spell is silently ignored.
 — AUDITED: only combat plays unit montages (move = locomotion flag, flee = snap rotation, spells are combat steps). Added rig validation error for reactions on HitReaction/Death/Flourish cues, which play ungated.

**Phase 8 fix: `IMontageSource` (Core, `Presentation/Core/MontageSource.h`)**
- Actions carry data only: `FMontageActionContext` = `Actor`, `MontageTag`, `EarlyExitNotifyName`, SFX/VFX. `UMontagePlaybackHelper::Play` resolves anim instances and montages through `IMontageSource` on the actor (`checkf` on missing interface/montage). Runtime pointers live in the helper as plain `UPROPERTY()`.
- `AUnit` implements `IMontageSource` (delegates to `UUnitVisualsComponent::ResolveMontages`). `ResolveMontageContext` is removed; converters only probe `Unit->ResolveMontages(Tag).IsEmpty()` to decide whether to emit an action.
- Contract: actions read presentation-layer state at execute, never gameplay state. A shapeshift cannot land between actions, so the stale-pointer risk was theoretical; the interface fixes layering (Converters <-> Actions include cycle) and the exposed runtime pointers.

**Phase 8 fix: strict anchor-drives rule**
- `FUnitRigMontage::bAnchor` / `FMontageTarget::bDrives`: only the anchor rig's montage is waited on (its `Impact` notify, timeout, early exit). With no anchor match, other rigs play fire-and-forget and the action finishes at once (state `Result` still applies). Companions are never hard-stopped at cleanup; only the driver is.
- Validation: `UnitVisualDefinition::IsDataValid` checks every rig's reaction cue against the anchor's animation set (parent-tag fallback): error when the reaction has `Requires`, warning otherwise. `UnitRigDefinition::IsDataValid` errors on reactions for `HitReaction` / `Death` / `Flourish` cues (they play ungated; only attack cues run the cue pipeline).
- `UUnitRigDefinition::StateTransitions` (state -> transition montage tag, per rig) is optional; empty on all current assets.

**Pending before merge**
- Close editor (needs per-session approval), build Development Editor via Rider, check the UBT log `Result:` line. Layout changes needing restart: `UMontageSource` UINTERFACE, `AUnit` base class, `FConditionalMesh` / `FUnitRigInstance`, `FUnitRigMontage`, `UUnitRigDefinition::StateTransitions`.
- After build: run asset validation over all unit visual / rig definitions (new errors for ungated cues, missing anchor montages); PIE-check the horse archer (death not cut, Draw/Held states).


## Phase 9 - branch review (2026-12-09, fixes applied and built; open items below)
Scope: same working tree as phase 8 (rigs, `IMontageSource`, tactical montage action, cue converter). Read from the diff, not built or run.

**Bugs / edge cases**
- [ ] Hidden conditional meshes keep collision (`ECC_Visibility` Block, `ECC_TacPick` Overlap): `RefreshMeshVisibility` only calls `SetVisibility`, so an invisible bow/sabre still blocks traces and picks. Toggle collision with visibility.
- [ ] `UMontagePlaybackHelper::Play` no-driver branch finishes synchronously before `bExitedViaSignal = false` is reset. A Death step with `bMarksActorDead` can flag dead while the companion (horse) montage still plays. Re-check with the deferred horse death.
- [ ] Companions are fire-and-forget and never stopped: skip/Instant or a following move can overlap them. Accepted, but undocumented in code.
- [ ] `SiblingTags` treats every tag under one parent as mutually exclusive. A non-exclusive group (e.g. `Visual.Status.*`) would lose tags silently. Make exclusivity explicit in data or document the convention in the tag header.

**Design / SOLID / DRY**
- [ ] Layering: `Unit.h` (GameMechanics) includes `Presentation/Core/MontageSource.h`. Fixes the Converters<->Actions cycle but makes gameplay depend on presentation. Move the interface to `GameplayTypes` or use an adapter.
- [ ] `FUnitRigMontage` and `FMontageTarget` are identical; `AUnit::ResolveMontages` only copies one into the other. Return one type.
- [ ] `UnitVisualsComponent.h` and `TacticalMontagePresentationAction.h` include all of `UnitVisualDefinition.h` for `FVisualStateChange` / `FUnitCueReaction`. Move them to their own header. `FConditionalMesh::Mesh` can be `UMeshComponent`.
- [ ] `UUnitRigDefinition::MergeCue` holds merge policy in a data asset; `ResolveCue` builds a temp `RigDefs` array per call. Move the policy to the component or a free function.
- [ ] Unused tags in C++: `TAG_VISUAL_HELD_SPEAR`, `TAG_VISUAL_WINGS_*`, `TAG_VISUAL_TRANSITION_EQUIP_*` (keep only if assets reference them by name).

**Performance / consistency**
- [ ] `ResolveMontages` runs up to 3x per swing (build probe, `OnExecute` check, `Play`), each allocating a `TArray`. Let `OnExecute` reuse `Play`'s result.
- [ ] `ApplyExitState` calls `SetVisualTag` per tag, each refreshing all conditional meshes. Add a batch apply with one refresh.

**Validation gaps**
- [ ] `DefaultVisualTags` not checked for exclusive-group conflicts.
- [ ] Skeleton-mismatch warning compares against the first skeletal mesh, not the primary.

**Tests / hygiene**
- [ ] No tests in `KBSTests` for `MergeCue` parent fallback, `SiblingTags`, gate skip/exit semantics, or the `IsDataValid` conflict rules.
- [ ] Working tree deletes `Guidelines/mvvm_branch_review.md` and `Guidelines/ui_refactor_review_plan.md`: confirm intended (memory index still points at the second).
- [ ] Build still pending (editor restart: UINTERFACE, `AUnit` base class, struct layouts); then asset validation and PIE check of the horse archer, as listed in phase 8.

**Phase 9 fix status (built, UBT `Result: Succeeded`)**
- Fixed: hidden-mesh collision; `bExitedViaSignal` reset; companion fire-and-forget documented; `SiblingTags` convention documented in `UnitVisualTags.h`; `IMontageSource` + single `FMontageTarget` moved to `GameplayTypes/MontageSource.h`, implemented by `UUnitVisualsComponent` (found via `FindComponentByInterface`; `AUnit` no longer implements it); `UnitCueReaction.h` split out; `UnitCue::Merge` replaces `MergeCue`; `HasMontage` replaces probes; `ApplyVisualChange` batch; `DefaultVisualTags` exclusivity error; skeleton check vs primary; `FConditionalMesh::Mesh` is `UMeshComponent`; test `KBS.Units.Visuals.CueMerge`.
- Kept: unused `TAG_VISUAL_*` tags (assets reference them by name).
- Tests added and passing (2026-12-09): `KBS.Units.Visuals.{CueMerge,SiblingStateTags,Validation.DefaultTagConflict,Validation.ReactionConflict,Validation.UngatedCue}`; `SiblingStateTags` is now a public `TacticalLogConverters` function.
- PIE verified by user: horse archer equips the bow when shooting and the sabre when fighting.
- Guidelines deletions (mvvm review / ui refactor plan) confirmed intended (merged).
- Still open: gate skip/exit tests (need a world with an `AUnit`); no-driver Death + companion horse montage re-check with deferred horse death; asset validation pass over all visual/rig definitions (deferred by user).
