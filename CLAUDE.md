# Project KBS (UE 5.9 / C++, Rider)

## Context
Turn-based tactical strategy game. Solo dev: strong C++, still learning UE idioms.
Architecture: gameplay logic in C++, exposed to Blueprints via thin wrappers.

## Paths
Headers: ./Source/KBS/Classes/<sub>/
Impl:    ./Source/KBS/Private/<sub>/
Subdirs (same under both):
- GameMechanics/            core mechanics
- GameMechanics/Tactical/   tactical combat
- GameMechanics/Units/      units
- GameplayTypes/            shared types/enums/structs
- UI/                       UI (headers only under Classes/UI/)
Tests: ./Source/KBSTests/
Main map: ./Content/Maps/_Testing/BaseTestGround.umap

## Never touch
Intermediate/, Binaries/, Saved/, DerivedDataCache/, *.generated.h
Never edit .uasset/.umap as files (use the editor asset tooling below)

## Tooling (Rider MCP)
- Prefer Rider MCP tools over grep/file scans: symbol search, find usages, file structure.
- After editing, check Rider inspections/problems for touched files.
- Builds: only via Rider MCP, Development Editor, incremental. Never call UBT/Build.bat from shell.
- Report errors only; summarize warnings as a count unless asked.
- If UE editor is running (Live Coding), don't build. Once I approve closing it per session: save dirty assets, `QUIT_EDITOR` via `ue_execute_python`, wait for the process to exit, build, check "Result:" in the UBT log.
- `unreal-mcp` (engine toolsets + VibeUE 5.9) is also available: UMG edits via `WidgetBlueprintEditorSubsystem` / `ObjectToolset` (see the `ue-asset-tools` skill), `SlateInspectorToolset.Screenshot` for visual checks (ask the user for confirmation before each capture), `ue_play` for PIE.

## Asset tooling (editor MCP)
- Assets are read/edited only via the running editor: `ue_execute_python` + scripts in ./MCPTools/ (use the `ue-asset-tools` skill). Editor-API edits are allowed when the task needs them.
- Writes: /Game/_KBS/ and /Game/Characters/ only, never /Game/Fab/. Dry-run first, then apply. Existing assets need `allow_existing`.
- The write-path rule also applies to `unreal-mcp` toolset edits (they have no dry-run or path guard: read first, report changes).
- The Rider MCP build tool can report "failed without diagnostics" on successful builds; the real result is in %LOCALAPPDATA%\UnrealBuildTool\Log.txt ("Result:").

## UE Python gotchas
- Batch retarget / asset-operation APIs take `unreal.AssetData` (`EditorAssetLibrary.find_asset_data(path)`), not loaded objects.
- Batch retarget: `use_source_path=False` always (True writes duplicates into the source folder).
- Deferred/Slate-tick callbacks can't see script globals: bind them as default args; don't wrap scripts in functions that rely on globals.
- Never cancel a consolidate/rename midway (editor crash). Small verifiable steps.
- After move/rename: fix redirectors, explicitly save modified data assets/animsets.

## Coding rules
- Read .h for signatures; open .cpp only when implementation matters.
- Header-only change → don't mention .cpp.
- Contracts over defensive code: domain objects are never null.
  - No nullptr checks on owned members/subsystems.
  - Required subsystems: one checkf at init.
  - Required params: checkf, never graceful fallback.
- Self-documenting code; comments only for non-obvious intent.
- New module or UCLASS/USTRUCT layout changes need an editor restart (no Live Coding, no builds while the editor runs) — flag it.

## UI / MVVM
- Plugin ModelViewViewModel (Beta), C++ bindings only (no UMG View Bindings).
- ViewModels: `UMVVMViewModelBase` under UI/Tactical/ViewModels/, owned by `UTacHudViewModelSubsystem`;
  fields `UPROPERTY(FieldNotify, Getter, Setter)` + `UE_MVVM_SET_PROPERTY_VALUE`. VMs read gameplay; never write it.
- Widgets never read gameplay or subsystems: they get VMs from their owner and bind with a `FViewModelBindings` member:
  `Bindings.Bind(VM, UXViewModel::FFieldNotificationClassDescriptor::Field, this, &ThisClass::Handler)` (runs the handler once),
  `Bindings.Reset()` in NativeDestruct.
- Input: widget -> panel -> command to controller/turn subsystem.
- No hardcoded colours/fonts/outlines in widgets: drive them from the HUD theme data asset (behaviour and texts: the HUD definition). Outlines/overlays must not cover icons (check Z-order/padding).
- All user-facing strings localizable (LOCTEXT/FText); add Russian entries.

## Repo & build
- Work in the main checkout; no git worktrees (Rider can't build them).
- Read/write text files as UTF-8 explicitly (`encoding='utf-8'`), never the cp1252 default.
- Commit only after the user confirms in PIE; one commit per plan step, plan file updated in the same commit.

## Collaboration
- Design/architecture ambiguity → ask before acting.
- Tool/command failure → try alternatives; after 2 failed attempts on the same problem, stop and report.
- Show where to add code; no full-file rewrites.
- Minimal explanations unless asked.

## Response format
1. **Plan** — bullets
2. **Result** — modified files
3. **Notes** — only if deviated from plan