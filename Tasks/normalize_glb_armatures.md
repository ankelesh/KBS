# Task: normalize GLB armature transforms for UE import

## Problem
Every `SK_*.glb` except `SK_Infernii.glb` has an `Armature` scene-root node with
scale 0.01 and rotation +90 deg about X (Mixamo FBX leftovers). `SK_Infernii.glb` has an identity
Armature and imports correctly with default Interchange settings (meters -> cm, Z-up, ~180 cm tall).
The others import ~100x too small, lying on their side, and the skeleton carries the 0.01 scale
(this breaks IK retargeting, see the infernii 100x Hips scale issue).

Measured at the glTF level (SK_Fearless): Armature scale 0.01, rotation (0.7071, 0, 0, 0.7071),
Hips translation (0, -0.78, -94.7) in cm-ish armature space; mesh POSITION max Y = 1.8 (meters, Y-up).

## Goal
Re-export each affected GLB so that the Armature node has identity transform and the file imports
with default settings exactly like `SK_Infernii.glb`. Reference result: Infernii bounds extent about
(49, 30, 90) in UE, origin Z about 90, mesh facing the same way as other units.

## Scope
- Skeletal: SK_Deathsinger, SK_EmperorLightning, SK_Fearless, SK_Magmalord, SK_Necromancer,
  SK_SailMistress, SK_SeniorHuntress, SK_Strelets, SK_WardenTianti, SK_WarriorOfThePast.
- Static props (SM_*): check whether they have the same non-identity root transform. Fix only if they do.
- Not in scope: SK_Infernii, SM_Infernii_Wing* (check only, already correct).

## Rules
- Never overwrite the originals. Write to `normalized/` next to the originals, same file names.
- Do not change names: node names (`Armature`, `mixamorig:*`), mesh names, material names, texture
  names must stay identical so the UE assets keep their names.
- Keep embedded textures (N, ORM, BC) and the single embedded animation clip.
- Work in Blender via the Blender MCP.

## Steps (per file)
1. Clear the scene, import the GLB.
2. Read and record: Armature location/rotation/scale, mesh dimensions, bone count, hips world position.
3. Select the Armature and its child mesh(es), Object > Apply > All Transforms (rotation and scale).
   Make sure mesh data is not shared between objects (make single user) before applying.
4. The animation clip: apply-transform does not rescale action fcurves. Verify visually by playing the
   clip; if location channels (Hips translation) are off by the old 0.01 factor, rescale those
   location fcurves, or re-bake the action after applying.
5. Verify: Armature rotation = 0, scale = 1; mesh dimensions about 1.8 tall (Z-up in Blender) in meters;
   bone count unchanged; pose and skinning unchanged (look from front and side).
6. Export GLB to `normalized/<same name>.glb`: +Y Up, include skinning, animations, keep textures
   embedded, no extra Blender-only nodes.
7. Re-read the exported glTF JSON: scene root Armature must have no `scale` / `rotation` / `translation`.
   Mesh POSITION bounds in meters, height about 1.8.

## Acceptance
- A table printed per file: bone count before/after, Armature transform before/after, mesh height,
  and for the animation clip the Hips travel before/after.
- `normalized/` contains one GLB per in-scope file; originals untouched.
- Stop and report on any file where bone counts, names or the pose changed.

## After this task (user + Claude)
1. User reimports the `normalized/` GLBs through the editor UI with default settings
   (same as SK_Infernii), over the assets already in `/Game/Characters/Units/...` and `/Game/Characters/Units/Imported/...`.
2. Claude re-checks bounds in the editor, then rebuilds fearless, warrior_of_the_past, senior_huntress
   and infernii: IK rig, retargeter, anims, montages, ABP, sockets (`weapon_r`, `shield_l`, `wings`),
   rig definitions, then deletes the old meshes and props.
