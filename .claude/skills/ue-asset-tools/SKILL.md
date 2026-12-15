---
name: ue-asset-tools
description: Read, audit, create, edit, move or delete UE assets, data assets and Blueprint defaults in KBS through the live editor (Rider MCP + MCPTools scripts). Use for any task touching .uasset content.
---

# UE asset tools

Details and per-script examples: `MCPTools/README.md`. Read it before first use.

## Preconditions
- `ue_status` must say `connected: true`. If not, ask the user to start the editor.
- Run scripts with `ue_execute_python`, rootFolder: the project root:
  `import unreal; P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); args = {...}; exec(open(P + "MCPTools/<script>.py", encoding="utf-8").read())`
- `unreal.KBSAssetToolsLibrary` missing => module not built; user must build and restart the editor.

## Scripts
`dump_assets` (add `json: True`), `find_references`, `audit_assets`, `snapshot_diff`, `blueprint_report`, `create_asset`, `update_asset`, `bulk_edit_preview` / `bulk_edit_apply`, `move_asset`, `delete_asset`, `folder_ops`.

## Workflow
1. Read first: `dump_assets` / `find_references` before changing anything.
2. Run the write script without `apply`; show the `WOULD ...` plan.
3. Re-run with `apply: True` only when the plan is right (bulk or destructive: confirm with the user).
4. Read back to verify, then report the `SUMMARY:` line.

## Syntax
- Property path: `data.base_stats.accuracy_multiplier`, `effects[2].magnitude`, `Map["key"]`.
- Values: UE text `(A=1,B="x")`, or simple Python values.
- Containers: `effects[+]` append, `effects[+N]` insert, `effects[-N]` remove, `effects[*]` clear, `tags{+}` / `tags{-}` set add/remove, `stats{key}` / `stats{-key}` map set/remove.

## UMG / widget blueprints (unreal-mcp toolsets, UE 5.9)
The MCPTools scripts cannot edit widget trees. Call engine toolsets with `mcp__unreal-mcp__call_tool`; get argument schemas with `describe_tools` first.
- Read: `UMGEditor.WidgetBlueprintEditorSubsystem` (`ListWidgetBlueprints`, `GetWidgets`), `WidgetStaticAnalysisToolset.WidgetStaticAnalysisToolset` (`DescribeWidget`: properties and slot layout; `GetWidgetConnectionMap`).
- Tree edits: same subsystem (`CreateAndAddWidget`, `MoveWidget`, `RemoveWidget`, `RenameWidget`, `ToggleWidgetAsVariable`, `CompileWidgetBlueprint`).
- Properties, fonts, brushes, slot layout: `EditorToolset.ObjectToolset` (`GetProperties` / `SetProperties`; slot layout is on the widget's `Slot` object).
- Save: `EditorToolset.AssetToolset.SaveAsset`.
- VibeUE `WidgetService` keeps only `BindEvent`, `RemoveViewModel`, `SpawnWidgetInPIE`, `RemoveWidgetFromPIE`.
- Visual check (ask before each capture): `ue_play action=play`, then `SlateInspectorToolset.SlateInspectorToolset.Screenshot`; stop with `ue_play action=stop`.
- These calls have no dry-run and no path guard: read first, touch only `/Game/_KBS/` or `/Game/Characters/`, report what changed.

## Rules
- Script writes only under `/Game/_KBS/` and `/Game/Characters/`; never `/Game/Fab/`. Dry-run is the default.
- `move_asset`, `delete_asset`, `create_asset` overwrite need `allow_existing: True` and rewrite referencers: use throwaway assets for experiments under `/Game/_KBS/_MCPToolsTest/` and delete the folder afterwards.
- Never edit `.uasset`/`.umap` as files.
- Container-valued dumps can be long: pass `limit`.
