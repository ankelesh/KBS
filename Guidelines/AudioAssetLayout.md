# Audio asset layout

Use this guide with [UnitSoundSets.md](UnitSoundSets.md) and [SoundtrackAgentGuide.md](SoundtrackAgentGuide.md).

## Paths

| Asset | Project location |
|---|---|
| Source audio of one unit | `/Game/Characters/Units/<Faction>/<unit>/Audio/` |
| Unit source audio used by two or more units | `/Game/Characters/Shared/Audio/{<Body>,Weapons}/` |
| UI and stinger source audio | `/Game/_KBS/UI/Audio/` (`Stingers/` for stingers) |
| Generic combat and spell source audio | `/Game/Environment/Tactical/Audio/{Impacts,Outcomes,Spells}/` |
| Ambience and music source audio | `/Game/Environment/Tactical/Audio/` |
| Sound wrappers and sound sets/segments | `/Game/_KBS/Audio/` |
| Mix assets (classes, buses, mixes, submix, concurrency, attenuation) | `/Game/_KBS/Audio/Mix/` |
| Shared templates | `/Game/_KBS/Audio/Templates/`: `MS_Variation` (one-shots), `MS_Playlist` (music, ambience) |

Fab content is a read-only source library. Do not move, rename, or edit it. Wrappers reference Fab waves **in place**; do not copy them into the project source roots. Copy a wave only when it is edited (trim, loudness, pitch, layering); the edited copy is then a project source asset. Generated and commissioned waves are imported into the source roots above. Gameplay data references only project wrappers under `/Game/_KBS/Audio/`.

## Fab manifest
Every wrapper folder under `/Game/_KBS/Audio/` that uses Fab waves has a generated `fab_manifest.md` listing, per wrapper, the Fab waves it takes (grouped by pack). It is not an asset and UE ignores it. Regenerate it after changing takes: `MCPTools/write_fab_manifest.py`. Never edit it by hand.

## Sound asset types

| Type | Purpose |
|---|---|
| `SoundWave` | Imported audio source (normally WAV). Preserve it as source material; do not assign it directly to gameplay data. |
| `MetaSound Source` wrapper | Playable project sound. Build from `MS_Variation` and set its `Waves` input: all takes of one sound go into one wrapper, which picks one at random without immediate repeats. The template supports pitch, volume, and a short start delay. Set its sound class and concurrency; world sounds also need attenuation. |
| `KbsSoundSet` | Tag-to-wrapper map for a unit or UI sound family, plus ordered reusable segments. |
| `KbsSoundSegment` | Reusable tag-to-wrapper map, commonly for a body type or weapon family. |
| `AudioSceneDefinition` | A place's music, ambience, and crossfade duration. Referenced by the picker or tactical grid configuration. |
| Sound class / Control Bus / Bus Mix | Route sound and apply channel volume or stinger ducking. Channels are Master, Music, Ambience, Combat, Foley, Voice, and UI. |
| Concurrency / Attenuation / Submix limiter | Limit overlapping one-shots, spatialize world audio, and protect the master output. |
| Animation sound notify | Carries an audio gameplay tag at an animation time. The unit resolves the actual wrapper from its sound-set chain. |

Prefer a MetaSound wrapper for gameplay playback. Music and ambience use a preset of `MS_Playlist` (shuffled list, next track on finish; one track loops). Takes of one sound are named `<name>_01`, `_02`, ... and share one wrapper; `MCPTools/make_sound_wrapper.py` creates wrappers and adds takes (dry-run, then apply). After changing a template input, existing presets need `convert_to_preset` again. Waves used by wrappers under `Audio/Music/` or `Audio/Ambience/` must be streamed (the validator checks).

## Ownership rule

Keep sources in the roots above and runtime-facing wrappers and sets in `/Game/_KBS/Audio/`. Audio asset packages are edited through the live editor; never edit `.uasset` files on disk.
