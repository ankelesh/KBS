# HUD notes — future enhancements

## Split UHudVisualDefinition
`UHudVisualDefinition` (`DA_HudVisual`) has grown too big: shared card brushes, text styles and ~12 per-panel
style structs (medallion, armour, weapon, statline, indicators, turn queue, action history, team panel,
combat log, ability tip) all live in one asset.

To do later: a pluggable theme (see "Theme asset" below) replaces the generic split.

## Theme asset
Idea: `UHudTheme` (primary data asset) owns the skin; `UHudVisualDefinition` becomes a thin root that points at one
theme and keeps per-HUD, non-skin settings.
- Theme: card brushes (Info/Details/Mechanic/Popup, grouped in one struct), frame/tab brushes, text styles
  (`FHudTextStyle`), colours (armour sources, health overlay, act colours).
- Not theme: captions, collapsed defaults, font sizes, materials, slot counts, layout. Paddings that depend on 9-slice
  margins (e.g. the 24 px card padding) are skin-bound: put them in the theme too.
- `FTacticalHudContext::Visual` can stay; widgets reach the theme through it and keep `Init`/`SetStyle`.
- Pick the theme at HUD creation; live swapping needs the HUD to re-run `Init`/`SetStyle` (extra work).
- A theme per faction or campaign is cheap after the split.

### What UE offers (checked, none is a full theme system)
- Slate widget style assets (`USlateWidgetStyleContainerBase` + `FSlateWidgetStyle`): data assets selectable in UMG;
  per widget type, no theme concept above it.
- Common UI plugin (`UCommonTextStyle`, `UCommonButtonStyle`, `UCommonBorderStyle`): closest to a theme, but needs
  widgets reparented to Common UI classes; no active-theme switch either. Not worth the migration for outline/colour setters.
- `FSlateStyleSet`: engine/editor mechanism, C++-registered by name; poor fit for data-asset UI.
- Material parameter collections: global colours for materials only, not brushes or text.
Decision: borrow the idea of style data assets, keep the current C++ `Init`/`SetStyle` pattern.

## Text styling
- `FHudTextStyle` (colour + outline colour/size) is applied from the definition: `PanelText` (panels, cards, tabs,
  charge/history headers) and `UnitNameText` (unit names).
- Not moved into the definition yet: turn label text (cream with brown outline, set in `WBP_TurnCounterLabel`),
  popup texts (spellbook, battle result), medallion health texts, statline, weapon slots, ability slots.
- Outlines/colours set in the blueprints are only fallbacks; C++ overrides them at runtime.
- Text on paper cards may need dark text with a light outline: a per-card text style could replace the shared `PanelText`.

## Textures and brushes
- Team panel tab brushes (`TeamPanel.TabBrush` / `TabCheckedBrush`) use thin stone/parchment 9-slices as placeholders;
  replace with the user's own tab textures.
- Frames: 9-slice margins are in texture pixels, so textures are capped (128 px cards, 256 px thin frames).
- `MechanicOverlay` bottom padding (320) assumes the current medallion height; derive it from the layout instead.
- Right column (team panel + combat log) may collide with the hovered unit medallion; consider capping the log height.

## History / charge widgets
- History slot outline is a separate `FrameOutline` image under the icon; the frame colour is tinted from C++.
