# Unit asset layout

Goal: every unit is easy to find, and its assets don't pollute common space.

Reference example: `quemin/senior_huntress`.

## Where things go

| What | Where |
|---|---|
| Data assets: what a unit *is* and how it is presented | `/Game/_KBS/Data/Units/<Faction>/` |
| Art that exists only for one unit's look | `/Game/Characters/Units/<Faction>/<unit>/` |
| Anything used by two or more units | `/Game/Characters/Shared/` |

```
_KBS/Data/Units/<Faction>/
  DA_<faction>_<role>                 UnitDefinition
  <unit>/
    DA_<faction>_<unit>_visual
    DA_<faction>_<unit>_animset
    DA_<faction>_<unit>_arrow_presentation

Characters/Units/<Faction>/<unit>/
  Mesh/       SK_, SKEL_, PHYS_
  Textures/   MI_, T_ (including the portrait)
  Anim/       A_, AM_, ABP_, PA_
  Rig/        IK_, RTG_
  Audio/      SW_ waves only this unit uses
```

## Shared assets

Target layout. Existing shared assets under `Characters/Base/` have not been migrated.

```
Characters/Shared/
  <Rig>/                  UEManny, Wolf, ...
    Mesh/                 proxy mesh, skeleton, IK rig
    Anim/Locomotion/      idle, walk, run
    Anim/Melee/<weapon>/  sword, spear, mace
    Anim/Ranged/<weapon>/ bow, crossbow
    Anim/Magic/
    Anim/Reactions/       hit, death, dead poses
  UI/                     ability icons, effect textures
  Audio/                  SW_ waves: <Body>/, Weapons/
```

- Split by rig first, then by action. Never keep one flat heap.
- UE Manny is the proxy rig: source clips live under `Shared/UEManny/`. Copies retargeted for one unit go in that unit's `Anim/`.
- A montage used by one unit stays with the unit; one used by several sits next to its clips.
- Planned: migrate when the medieval infantryman stops being the common rig.

## Rules

- A unit folder may reference `Shared/` and `Fab/`, never another unit's folder.
- Move an asset to `Shared/` once a second unit needs it.
- Names are `<PREFIX>_<faction>_<unit>[_<action>]`.
- Move and rename only inside the editor, never as files on disk.

## Adding a unit from a new mesh

1. Check the import: root bone scale 1 and a height of roughly 180 cm for a human. A Mixamo FBX needed **Import Uniform Scale = 0.01**; a root scale of 100 makes retargeted animations collapse the mesh.
2. Retarget into the unit's `Anim/`.
3. The visual's anim blueprint and every montage must use the mesh's skeleton. The anim blueprint must be parented to `UUnitAnimInstance`, or the game asserts on move.
4. The anim set needs an entry for each weapon's `AnimTag`, plus `Animation.Death` and `Animation.HitReaction`.
5. A projectile's `MuzzleSocket` must exist on the mesh as a socket or bone, or the game asserts on the first shot.
