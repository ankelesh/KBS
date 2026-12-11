# Task: remaining unit model replacement work

Branch: units-addition-mounts. Supersedes the open steps of `E:/Projects/KBS_tasks/Tasks/unit_model_import_continuation.md` (that file keeps the history and decisions). Date written: 2026-12-09.

## Done (do not redo)
- GLBs normalized (identity Armature) and bone prefix stripped: `E:/Projects/3dassets/renamed/SK_*.glb` (all 11). The user reimported the 4 existing units from them; names are now `Hips`, `LeftUpLeg`... like the old skeletons.
- 7 units with no previous mesh (deathsinger, emperors_lightning, magma_lord, strelets, necromancer, sail_mistress, tianti_warden): old bad-scale assets replaced by the first reimport, in their unit folders. These still carry the OLD prefixed bone names (`mixamorig_hips`), see "Group B".
- warrior_of_the_past: finished and checked in PIE. Old assets deleted, new ones promoted to `warrior_of_the_past/{Mesh,Anim,Rig,Textures}`, rig/animset repointed, props attached by bone name. Use it as the reference result.
- Folder layout and names: `/Game/Characters/Units/<Faction>/<unit>/{Mesh,Anim,Rig,Textures}`; `SK_/SKEL_/PHYS_/SM_/MI_/T_<faction>_<unit>[_prop]`, Mixamo clip `A_<faction>_<unit>_import`.

## Working recipe (proven on warrior_of_the_past)
1. New assets staged in `<unit>/_new/{Mesh,Anim,Textures}` (done for group A, see below). Skeleton Hips retarget mode = Animation Scaled, other bones = Skeleton (user sets in the Skeleton Tree; Python cannot).
2. Create `_new/Rig/IK_<f>_<u>` for the new mesh: same chains as the old IK rig (read them with `IKRigController`), retarget root `Hips`, skip chains whose bones do not exist (fearless has index fingers only).
3. Create `_new/Rig/RTG_<f>_<u>`: source = old unit IK rig, target = new IK rig, `add_default_ops()`, `auto_map_chains(EXACT)`, disable the Root Motion op.
4. `IKRetargetBatchOperation.duplicate_and_retarget(old Anim folder assets, old mesh, new mesh, RTG, ..., target_path=<unit>/_new/Anim, include_referenced=True, overwrite=False)` from a slate tick. Bind `unreal` as a default arg of the callback and keep the handle on the `unreal` module; unregister first thing. Never run other editor Python while PIE is stopping.
   **Clean retarget required (found on fearless):** never retarget old-unit clips to the new mesh (old -> new). The old Hips frame is rolled 90 and the old mesh faces +X, so the result has a wrong pose and a 90 facing error that no target-pose offset fixes. Retarget from the ORIGINAL source clips instead: RTG `Fab/.../Medieval_infantryman/IK/IK_mannequin_rig` -> new IK rig, `auto_map_chains(EXACT)`, Root Motion op off, `auto_align_all_bones(TARGET)` (it resets any manual Hips yaw; that is fine for a +Y mesh). Find the source clips by matching play length/frames of the old clips (fearless: idle/walk = `Medieval_infantryman/Demo_animations/Anim_Demo_ThirdPersonIdle/Walk`, melee = `AwesomeSword..._AttackCombo2_Stage1_Complete_IP`, hit = `Anim_Archer_hit`, death = `Anim_Archer_death1`, dead pose = `DA_dead_archer`). Retarget one clip per `duplicate_and_retarget` call with `search`=source name, `replace`=final name, `overwrite_existing_files=True`, `include_referenced_assets=False`, so the existing `_new/Anim` montages/ABP keep their references. Delete stray duplicates (`*1`) the batch may leave. Do the old->new retarget only as a first pass for the ABP/montage structure.
5. Repoint: `DA_rig_*` mesh 0 (scale 1.0), `animation_class` to the new ABP generated class, `DA_*_animset` montages to the new montages. Props: `ParentSocket` = bone name, `RelativeTransform` = old slot composed with the old socket converted to the new bone frame (old mesh scale folded into the socket scale). Formula used: `S2 = Transform(loc*SC, rot, scale*SC)`, `D = make_relative(old bone global rot, new bone global rot)`, `R = compose(S2, D)`, slot' = `compose(slot, R)`; parent = the old socket's bone.
6. User checks in PIE. Then: clear the new skeleton's compatible-skeleton link, delete the old assets (check referencers; the asset registry can be stale, scan the .uasset bytes for old paths), rename `_new/*` up to the final folders, check for redirectors, force-save the referencing data assets, delete `_new`.
7. Update the task state and memory.

## Remaining work

### Group A: 3 existing units (new assets already staged in `<unit>/_new/`)
Each has the old assets still live and in use. For each: steps 2-7 of the recipe (step 4 = clean retarget from source clips, see above).
- **fearless**: DONE 2026-12-09. Retargeted from mannequin source clips, props attached to `RightHand`/`LeftHand` (offsets tuned in PIE, scale 1), dead pose rebuilt from the last frame of the new death clip, old assets deleted, `_new` promoted, `_new` removed, no redirectors. Left alone: `/Game/Kimodo/Generated/SK_empire_fearless/*` (CR/IKR/RTG to Soma) reference the old SK/SKEL by path; they now point at the new ones and may need regenerating. `DA_empire_fearless_visual` has stale on-disk refs to the same paths (harmless, same final names).
- **senior_huntress**: DONE 2026-12-09, checked in PIE. Source clips: melee = `AwesomeSword..._AttackCombo2_Stage1_Complete_IP`, hit = `Anim_Archer_hit`, death = `Anim_Archer_death1`, shot = `Anim_Archer_shot`, idle/walk = Demo ThirdPerson clips. Retargeted with `RTG_quemin_senior_huntress` (mannequin IK rig -> new IK rig; source mesh passed to the batch = `SK_Mannequin`, the IK rig's mesh). A first old->new pass (temporary RTG) created the ABP/montage/PA structure, then each clip was overwritten from the source. Dead pose = 2-key `A_..._deadpose` from the last death frame (sampled with `AnimationLibrary.get_bone_pose_for_frame`, keys set via `controller.set_bone_track_keys` + `set_number_of_frames(FrameNumber(1))`), then `PA.update_pose_from_animation`. New IK rig has chains only (old FBIK solver and 4 goals not recreated; no visible need). No bow prop exists in the rig DA (mesh only). Old assets deleted except `T_..._portrait` (still used by the visual DA), `_new` promoted and removed, no redirectors, DAs saved and byte-checked.
- **infernii** (`Demons/infernii`). Old mesh `Demons/sm_infernii` sits OUTSIDE the unit folder and has a 100x scale on `Hips` (see memory `scaled-root-retarget-and-pie-stop`): after retargeting check the Hips scale of every clip and the dead pose (new mesh Hips scale is 1; the old source scale must not leak). Old mesh scale 2.0. Wings: the old single `infernii_wings` mesh must become two entries in `DA_rig_demon_infernii` (`SM_demon_infernii_wing_l` / `_wing_r`, already staged) attached to bones (back/spine bone, tune with the user). Old assets to delete: `sm_infernii*`, `infernii_wings`, `M_inferniimat`, `m_inf_wings`, `t_inf*`, old Anim and Rig folders.
  - **DONE 2026-12-09**: user confirmed in PIE (Hips modes set, wings OK, offsets left at `Spine2`/identity), old assets deleted, `_new` promoted and removed, no redirectors, all moved assets force-saved (rename alone leaves `_new` refs on disk; re-save every asset after promote). The notes below are the staging history.
  - (history) STATE: staged and repointed, waiting for the user's PIE check. Done: `_new/Rig/{IK,RTG}_demon_infernii` (RTG from mannequin, Root Motion off), temp `RTG_TMP_infernii` (delete at promote), old->new first pass for ABP/montages/PA, clips idle/walk/melee/hit/death re-retargeted from the same source clips as fearless (lengths identical), Hips scale 1 on all, deadpose rebuilt from last death frame. `DA_rig_demon_infernii`: mesh 0 = new SK scale 1.0, two wing entries on `Spine2` with identity transform (TUNE in PIE: bone and offset, wing meshes may need rotation), ABP class + animset montages point at `_new`. Not yet done: Hips retarget modes (user), PIE check, old asset deletion + promote.
  - Gotcha: `duplicate_and_retarget` positional args are (assets, src, tgt, rtg, search, replace, prefix, suffix, target_path, use_source_path, include_referenced, overwrite); passing True for use_source_path puts `*1` copies in the old folder.

### Group B: the 7 units without old clips (deathsinger, emperors_lightning, magma_lord, strelets, necromancer, sail_mistress, tianti_warden)
- The user reimported the prefix-free GLBs again; those fresh assets sit in `/Game/Characters/Units/Imported/` (SK_*, props). The versions in the unit folders still have prefixed bones.
- Swap them (replace old with new, as chosen): delete the old SK/SKEL/PHYS/MI/T_*/import clip in the unit folder, move the new ones in with the layout names (same mapping as before: SK_X/SkeletalMeshes -> Mesh, Materials/Textures -> Textures, `SK_X_Anim` -> `Anim/A_<f>_<u>_import`). Props (deathsinger shen, necromancer staff, tianti_warden glaive) replace the existing ones; check what references the old ones first.
- Set the Hips retarget modes (Animation Scaled / Skeleton) on every new skeleton, so future Mixamo clips play without retarget problems.
- There are no old clips or rigs for these units, so no retarget now.

### Final cleanup
- Delete the empty `Imported/` tree after both groups.
- Make sure no redirectors remain under `/Game/Characters/Units`.
- Update memory notes (`empire-units-workflow`, `unit-asset-layout`) only if conventions changed (props attached by bone name instead of sockets is a change to mention).
- Update `E:/Projects/KBS_tasks/Tasks/unit_model_import_continuation.md` state, or mark it done.

## Do
- Check `ue_status` PlayState Idle before editing assets; save before PIE.
- Dry-run first, report each change. Write only under `/Game/Characters/` (editor API) and `/Game/_KBS/` (MCPTools). Never `/Game/Fab/`.
- Stage new assets in `_new`, let the user verify in PIE, then delete the old ones.
- Ask the user to set bone retarget modes and to add sockets in the editor (Python cannot).
- Check Hips scale of old and new meshes before retargeting.

## Do not
- Do not import or reimport through Python (crashes the editor); the user imports via the UI.
- Do not use compatible skeletons to play old clips on new meshes (Hips frame is rolled 90 in the old ones); do not rotate bone frames of the new skeleton (tried, stands on its head).
- Do not run `duplicate_and_retarget` outside a slate tick; do not run editor Python while PIE is stopping.
- Do not call `capture_image`; the user checks visuals.
- Do not delete old assets before the user confirmed the unit in PIE and the referencer check (scan bytes) is clean.
- Do not create named sockets from Python (SocketName/BoneName are read-only; unnamed sockets cannot be removed except by reloading the package); do not touch `/Game/Fab/`.
- Do not build while the editor runs.

## Next step
- Group A and Group B swaps DONE 2026-12-09 (7 units: old assets replaced, props replaced, no external referencers, no redirectors, `Imported/` deleted, all saved). Left for the user: set Hips retarget modes (Animation Scaled / Skeleton) on the 7 new skeletons. Then update memory if conventions changed (props by bone name) and mark `E:/Projects/KBS_tasks/Tasks/unit_model_import_continuation.md` done.

## Known quirks
- Slate tick callbacks do not see script globals: bind everything as default args (`unreal=unreal, ads=ads, ...`) and store the handle on `unreal` (`unreal._hh`). `ue_execute_python` needs `script` (not `code`) and `rootFolder`.
- `IKRetargeterController.assign_ik_rig_to_all_ops` needs an extra first arg; use `set_ik_rig(SOURCE/TARGET, rig)` then `add_default_ops()` once (calling it twice duplicates the ops).
- After `duplicate_and_retarget` with overwrite, `list_assets` may still list stale `*1` names; check with `find_asset_data` and the montage references.
- An exception between `open_bracket` and `close_bracket` leaves the bracket open: close it before the next try.
- `save_asset` on a data asset can return False while PIE runs; stop PIE, then save. A DA edited in memory and "saved" must be verified on disk (byte scan for the paths): the fearless animset was left pointing at old montages once.
- Deleting ~35 assets in one `ue_execute_python` call can time out the call; it still completes in the editor, re-read the folder state.
- Prop offsets: read the live PIE components via `unreal.EditorLevelLibrary.get_game_world()` + `StaticMeshComponent` relative transforms and write them into the rig DA.
- Fearless GLB has 41 joints (the old task said 42).
- A stale tick callback from a failed attempt is a no-op until the editor restarts; `NameError` lines in the log come from it.
- `league_wp_shield` (old shield) is kept; it is still used.
- Mesh files keep harmless import metadata that mentions old paths.
