# Soundtrack agent guide

Use this when adding or changing picker, battle, or ambience audio. Keep the edit scoped to soundtrack assets and their scene references.

## Asset homes

- Import source music and ambience under `/Game/Environment/Tactical/Audio/`, organized into `Music/` and `Ambience/` subfolders.
- Keep playable wrappers, scene definitions, buses, and mixes under `/Game/_KBS/Audio/` (`Music/`, `Sets/`, and `Mix/` as appropriate).
- Fab source assets are read-only. Import a project-owned source copy through the Unreal Editor; do not use a scripted audio import.
- Stream music and ambience sources. The validator checks every wave used by a wrapper under `/Game/_KBS/Audio/Music/` or `/Game/_KBS/Audio/Ambience/`, wherever the wave is.

## Workflow

1. Inspect the current audio scene, picker game mode, grid config, and existing wrappers before editing. Reuse a scene or wrapper only when its content and routing fit.
2. Import the selected source WAV through the editor into `Audio/Music/` or `Audio/Ambience/`. Enable streaming on the source wave.
3. Create a project wrapper under `/Game/_KBS/Audio/Music/` or `/Game/_KBS/Audio/Ambience/`. Set the MetaSound Source's `Wave` graph input default to the imported WAV. This is where the WAV is selected; a preset's default may be stored in the graph and not shown as a simple asset Details field. If needed, set it with the MetaSound builder's `set_graph_input_default("Wave", wave)` before building/saving the preset. For soundtrack, use neutral fixed pitch and volume unless the composition specifically calls for variation. Set the Music or Ambience sound class and appropriate concurrency; do not add world attenuation to non-spatial soundtrack playback.
4. Create or update an `AudioSceneDefinition` in `/Game/_KBS/Audio/Sets/`. Its `Music` and `Ambience` fields take playable sounds such as `MS_Music_Tactical`, not the source WAV. Assign the wrappers there and set `FadeSeconds`. Empty music or ambience is allowed.
5. Assign the scene to the picker game mode or the tactical `GridConfig`. The tactical audio director changes scenes at battle start and handles battle stingers; picker audio is selected by its game mode. Do not start music from widgets, gameplay delegates, or unit animation notifies.
6. Dry-run before writing assets. Save only the modified assets, then read back the references and run the editor's data validation.
7. In PIE, check picker -> battle -> picker transitions for smooth fades and no restart/stutter. Check ambience and music channel volumes independently, and ensure music ducks under stingers. Ask before any screenshot/capture; audio confirmation is by ear.

## One track or shuffle

`AudioSceneDefinition.Music` is one `USoundBase` reference. The current `MS_Music_Tactical` wrapper has one `Wave` default, and both current scenes point to that wrapper. To give the picker and battle different single tracks, make/choose one wrapper per track and assign it to each scene's `Music` field.

For a random choice when a scene starts, make a dedicated MetaSound wrapper that selects one of several track waves on `On Play`; assign that one wrapper to `Music`. The scene field itself cannot contain a list. This only chooses a track at start. A sequential playlist that shuffles again when each track ends needs playlist/runtime support in the audio subsystem, including end-of-track handling and crossfades. Do not try to make a multi-song playlist by adding extra values to the `Music` field.

## Routing and boundaries

- Music and stingers use the Music channel. Ambience uses Ambience. User volume is controlled through the corresponding Audio Modulation Control Bus, not sound mix overrides.
- Scene transitions belong to `UAudioSceneDefinition` plus the existing director/game-mode hooks. Keep transitions persistent across level travel through the audio subsystem.
- Do not change combat or UI hooks while working on a soundtrack request. If a code change, new reflected type, or missing director hook is required, report that separately; reflected layout changes require an editor restart and builds go through Rider only.
- After the user listens and confirms in PIE, update the relevant plan/status document and commit only the soundtrack step. Keep unrelated work out of the commit.
