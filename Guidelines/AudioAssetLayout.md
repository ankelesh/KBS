# Audio asset layout

Use this guide with [UnitSoundSets.md](UnitSoundSets.md) and [SoundtrackAgentGuide.md](SoundtrackAgentGuide.md).

## Paths

| Asset | Project location |
|---|---|
| Unit source audio | `/Game/Characters/Units/Audio/{Combat,Footsteps}/` |
| UI source audio | `/Game/_KBS/UI/` |
| Generic combat, ambience, and music source audio | `/Game/Environment/Tactical/Audio/` |
| Sound wrappers and sound sets/segments | `/Game/_KBS/Audio/` |
| Mix assets (classes, buses, mixes, submix, concurrency, attenuation) | `/Game/_KBS/Audio/Mix/` |
| Shared variation template | `/Game/_KBS/Audio/Templates/MS_Variation` |

Fab content is a read-only source library. Do not move, rename, or edit it. Imported source assets go in the project-owned source roots above; gameplay data should reference project wrappers under `/Game/_KBS/Audio/`.

## Sound asset types

| Type | Purpose |
|---|---|
| `SoundWave` | Imported audio source (normally WAV). Preserve it as source material; do not assign it directly to gameplay data. |
| `MetaSound Source` wrapper | Playable project sound. Build from `MS_Variation` and set its `Wave` input. The template supports pitch, volume, and a short start delay. Set its sound class and concurrency; world sounds also need attenuation. |
| `KbsSoundSet` | Tag-to-wrapper map for a unit or UI sound family, plus ordered reusable segments. |
| `KbsSoundSegment` | Reusable tag-to-wrapper map, commonly for a body type or weapon family. |
| `AudioSceneDefinition` | A place's music, ambience, and crossfade duration. Referenced by the picker or tactical grid configuration. |
| Sound class / Control Bus / Bus Mix | Route sound and apply channel volume or stinger ducking. Channels are Master, Music, Ambience, Combat, Foley, Voice, and UI. |
| Concurrency / Attenuation / Submix limiter | Limit overlapping one-shots, spatialize world audio, and protect the master output. |
| Animation sound notify | Carries an audio gameplay tag at an animation time. The unit resolves the actual wrapper from its sound-set chain. |

Prefer a MetaSound wrapper for gameplay playback. Music can use a wrapper without randomized pitch or start delay. Waves used by wrappers under `Audio/Music/` or `Audio/Ambience/` must be streamed (the validator checks).

## Ownership rule

Keep sources in the roots above and runtime-facing wrappers and sets in `/Game/_KBS/Audio/`. Audio asset packages are edited through the live editor; never edit `.uasset` files on disk.
