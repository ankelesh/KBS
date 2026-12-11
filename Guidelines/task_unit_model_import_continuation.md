# Task: continue unit model replacement (new remeshed/retextured models)

Branch: units-addition-mounts. Source GLBs: `Guidelines/3d models/`. Companion task: `Guidelines/3d models/TASK_normalize_glb_armatures.md`.

## Goal
Replace the meshes of existing units and props with the new models; the other new models go into their own unit folders for future use.

## Decisions (user, 2026-12-09)
- Existing units get a NEW skeleton; rebuild IK rig, retargeter, anims, montages and ABP from the old source clips, then repoint visual/rig definitions.
- Folder layout: `/Game/Characters/Units/<Faction>/<unit>/{Mesh,Anim,Rig,Textures}`; names `SK_/SKEL_/PHYS_/SM_/MI_/T_<faction>_<unit>[_prop]`, Mixamo clip as `A_<faction>_<unit>_import`.
- Props: replace in place, delete the old assets once unreferenced.
- Imports only through the editor UI (scripted Interchange import crashes the editor); I assign and rename by script afterwards.

## State
Done (all saved):
- 7 units with no previous mesh moved from `/Game/Characters/Units/Imported/` into their own folders: deathsinger, emperors_lightning (Empire), magma_lord, strelets (Dwarves), necromancer (League), sail_mistress (Empire), tianti_warden (Quemin). Props moved with them: deathsinger shen, necromancer staff, tianti_warden glaive.
- Rename map used: deathsinger = league_deathsinger, emperors_lightning = empire_emperors_lightning, magma_lord = dwarven_magma_lord, necromancer = league_necromancer, sail_mistress = empire_sail_mistress, strelets = dwarven_strelets, tianti_warden = quemin_tianti_warden.

Still in `/Game/Characters/Units/Imported/` (untouched): SK_/SM_ of Infernii (+WingL/WingR), Fearless (+Axe, Shield), WarriorOfThePast (+Sword), SeniorHuntress.

## Update 2026-12-09 (session 2)
- GLBs were already normalized (Armature identity in all 10 SK_*; originals = normalized/). User reimported them into `Imported/` as fresh assets (did not overwrite the moved ones). Bounds verified in editor: Z-up, ~180 cm.
- The 7 moved units: old bad-scale SK/SKEL/PHYS/MI/T_*/anim deleted, new assets moved in and renamed to the layout names (Mesh/Anim/Textures), duplicate props and Imported/<unit> folders deleted. No redirectors. Verified bounds + material + skeleton per unit.
- Remaining in `Imported/`: Infernii (+WingL/WingR), Fearless (+Axe, Shield), WarriorOfThePast (+Sword), SeniorHuntress. Step 1 done; continue at step 2.

## Update 2026-12-09 (session 2, steps 2-3)
- Step 2 done (read-only). New skeletons: root `mixamorig_hips` (scale 1), lower-case `mixamorig_*` names, 180 cm. Old skeletons use unprefixed names (`Hips`, `LeftUpLeg`...), and the old IK rigs map those. New joints: infernii 65, fearless 41 (index fingers only), wotp 57, huntress 65. Old fearless IK has index fingers only; infernii and huntress have all 5 fingers. Old IK: 0 solvers (only huntress has 1 solver, 4 goals); source of old RTGs is the Fab mannequin IK; huntress RTG is reversed (huntress -> SK_Mannequin).
- Step 3 done. New assets of the 4 units are STAGED in `<unit>/_new/{Mesh,Anim,Textures}` with the final layout names (the old assets use the same names in `<unit>/{Mesh,...}` for fearless and huntress). Infernii wings: `SM_demon_infernii_wing_l/_wing_r`. `Imported/` deleted. No redirectors.
- Plan for step 4+: build IK/RTG/anims/montages/ABP inside `_new` (suffix-free names), repoint, delete old assets, then move `_new/*` up to the final folders and fix up redirectors.

## Update 2026-12-09 (session 2, warrior_of_the_past done)
- GLB bones were renamed (`mixamorig:` stripped) in `Guidelines/3d models/renamed/` (all 11 SK_*). User reimported them; the 7 non-existing units still hold the old prefixed assets (their reimports sit in `Imported/`).
- Reusing old clips through compatible skeletons fails (old Hips frame is rolled 90, the skeleton hack made it worse). Use the retarget route: new IK rig + RTG (source = old IK rig), `duplicate_and_retarget` of the old Anim folder (ABP + montages + clips) from a slate tick, then repoint the rig `animation_class` and the animset montages.
- Hips retarget modes on new skeletons (set by user in the UI, Python cannot): Hips Animation Scaled, rest Skeleton. Keep it for future imports.
- warrior_of_the_past: finished. Old assets deleted (old sword, old skeleton/mesh/phys/anim/textures, old IK/RTG, old Anim folder). New assets promoted to `warrior_of_the_past/{Mesh,Anim,Rig,Textures}`, no redirectors. Props are attached by bone name (sword `RightHandIndex1`, shield `LeftHand`) because named sockets cannot be created from Python. User adds sockets later in the editor.
- Remaining: infernii, fearless, senior_huntress with the same recipe (staged in `<unit>/_new/`; their compatible-skeleton links to the old skeletons must be cleared before deleting old assets).

## Next steps
1. Normalize GLBs (Blender), user reimports. Verify bounds in editor: height about 180 cm, Z-up, facing +Y. Any unit still wrong: stop and report.
2. Skeleton check: new Mixamo skeletons have different bone counts (33/42/57/65 joints) and a hip root without a root bone. Compare with old skeletons before retargeting. Check Hips root scale is 1 (see memory: scaled-root retarget).
3. Move the 4 existing units' new assets from `Imported/` to their folders (collision with old names: keep temp names until references are swapped, avoid reusing paths in one session, see the redirect gotcha in memory).
4. Per unit (infernii, fearless, warrior_of_the_past, senior_huntress) rebuild: IK rig, retargeter (disable Root Motion op), retarget idle/walk/melee/hit/death/deadpose (+ bow for huntress), montages, ABP, physics asset. Defer batch retarget to a slate tick; no ue_execute_python alongside PIE stop.
5. Sockets on the new skeletons: `weapon_r`, `shield_l`, `wings` (socket name/bone are read-only from Python; create them in the editor or reuse bone names). Re-derive attach transforms in the rigs (old values were for the old scales: infernii mesh scale 2.0, wotp 2.0, fearless 1.8).
6. Repoint `UnitRigDefinition` meshes: DA_rig_demon_infernii (mesh + the single wings static mesh must become WingL/WingR: two entries, sockets), DA_rig_league_warrior_of_the_past (sword new, shield old: no new shield in the batch), DA_rig_empire_fearless (axe, shield), DA_rig_quemin_senior_huntress (mesh only, bow stays old). Rig data is in `/Game/_KBS/Data/Units/<Faction>/<unit>/`.
7. Delete the old meshes/props/skeletons/materials/textures once `find_references` shows nothing: Demons `sm_infernii*`, `infernii_wings`, `M_inferniimat`, `m_inf_wings`, `t_inf*`; League `league_wp_imp*`, `league_wp_sword`, `m_/t_league_wop_sword`, `t_league_wp*`; old fearless and huntress meshes. Keep `league_wp_shield` (still used).
8. Visual check by the user in PIE (capture_image is a crash risk). Clean the empty `Imported/` tree. Update the empire-units / unit-asset-layout notes if conventions changed.

## Rules to keep
- Editor must stay running; no builds while it runs. Save dirty assets before any import-like step.
- Check `ue_status` PlayState is Idle before editing assets.
- Write only under `/Game/Characters/` (editor API) and `/Game/_KBS/` (MCPTools); never `/Game/Fab/`.
- Dry-run first, then apply; report each change.
