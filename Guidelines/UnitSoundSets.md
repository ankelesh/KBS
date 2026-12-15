# Unit sound sets

## What a unit supplies

Each unit's `UnitVisualDefinition` may reference a `KbsSoundSet`. A `UnitRigDefinition` may reference another set for rig-specific sounds such as hooves. Both are optional; missing entries are silent.

Add a wrapper for each sound the unit actually uses:

| Gameplay tag | Use when |
|---|---|
| `Audio.Unit.Attack.Melee.Swing` | A melee montage has a swing/release point. |
| `Audio.Unit.Attack.Melee.Hit` | The attacker's attack montage owns an extra sound at its contact marker. Not needed for the normal impact (see below). |
| `Audio.Unit.Attack.Ranged` | A ranged attack fires. |
| `Audio.Unit.Cast` | A spell/cast animation has a sound point. |
| `Audio.Unit.Reaction.Hit` | The defender's hit-reaction animation has a hurt/grunt sound. |
| `Audio.Unit.Reaction.Death` | The defender's death animation has a death sound. |
| `Audio.Unit.Step` | Locomotion sequences contain footstep markers. |
| `Audio.Unit.Equip`, `Audio.Unit.Flourish` | The unit has those actions and matching markers. |

The default unit set is `/Game/_KBS/Audio/Sets/DA_Sounds_DefaultUnit`. It currently supplies melee swing and step. A unit set should override only sounds that need to differ. Use segments for shared body/weapon families instead of copying the same mappings into many sets.

Resolution order is rig set, visual set, then default unit set. For a requested tag, the system tries the exact tag through the whole chain before falling back through parent tags (for example, `Audio.Unit.Attack.Melee.Swing`, then `Audio.Unit.Attack.Melee`, then `Audio.Unit.Attack`). The first matching entry wins.

## Melee impact

No marker: the presentation code plays it on each target that reacts to a hit without a delivery. It is the `ImpactSFX` of the ability's or weapon's presentation asset, else `Audio.Combat.Impact` from the combat set on the tactical presentation config.

## Import and wrap a sound

1. Audition/select the source. Fab assets remain read-only. Import a project-owned copy through the Unreal Editor's audio import flow; scripted audio import has crashed the editor.
2. Put the source `SoundWave` in the correct source root from [AudioAssetLayout.md](AudioAssetLayout.md): the unit's own `Audio/` folder (or `Characters/Shared/Audio/` once a second unit uses it), the tactical audio folder for generic sounds.
3. Create a MetaSound Source preset (`MCPTools/make_sound_wrapper.py`, dry-run first, also adds takes to an existing wrapper) from `/Game/_KBS/Audio/Templates/MS_Variation`, set its `Waves` input to the imported takes, and save the wrapper under the matching `/Game/_KBS/Audio/` category (`Units/`, `Combat/`, or `UI/`). Name it `MS_Unit_<body>_<action>`; one wrapper per sound, with all takes in it (`SW_..._01`, `_02`, ...). One take is fine; hurt, death, swing and step sounds should have several.
4. Configure the wrapper's sound class and concurrency. Add attenuation to world sounds. Keep footsteps on Foley, hits/hurt/death on Combat, and menu sounds on UI.
5. Add the wrapper to the unit's `KbsSoundSet` under the correct gameplay tag. Add reusable mappings to an ordered segment instead when a body/weapon family should share them.
6. Put `AnimNotify_UnitSound` markers on the corresponding animation. Attack/reaction sounds are placed on montages; steps are placed on locomotion sequences. Use `KBS_Sound` track. A missing wrapper mapping intentionally produces silence.
7. Validate the wrapper/set and check timing by ear in PIE. Footstep markers on sequences use a `0.5` trigger-weight threshold to avoid duplicate steps during blends. Markers on montages must use `0`: the notify class defaults to `0.5`, and a montage is still below that on its first frames, so hit, death and cast markers at time 0 never fire. Verify the saved event value in the editor.

Use the MCPTools/editor workflow for asset changes: inspect first, dry-run, apply, save, and read back. Do not write inside `/Game/Fab/`. A montage shared by multiple units should not receive unit-specific sound markers; make a unit-owned montage copy and point only that unit's animation set to it.
