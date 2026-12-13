# Colour grading and lighting

Goal: the look of early-2000s 3D, with bright colours and dark shadows, without over-lit units.

Status (2026-12-12): applied to `/Game/Maps/_Testing/BaseTestGround` (actor `PPV_ColorGrading` plus the SkyLight value).
Other maps don't have it.

## Current values

| Setting | Where | Value | Was |
|---|---|---|---|
| Exposure Compensation | post process, Exposure | 0.35 | +1 (project default) |
| Saturation (global) | post process, Color Grading | 1.0 | 1.0 |
| Contrast (global) | post process, Color Grading | 1.07 | 1.0 |
| Film Toe | post process, Film | 0.62 | 0.55 (engine default) |
| Bloom Intensity | post process, Bloom | 0.2 | engine default |
| Dynamic Global Illumination Method | post process, Global Illumination | None | Lumen |
| Sky Light intensity | level SkyLight actor | 0.65 | 1.0 |
| Directional Light intensity | level DirectionalLight actor | 6 (unchanged) | 6 |

To make it permanent: add a Post Process Volume with **Infinite Extent (Unbound)** to the map,
override the post process values above, and set the Sky Light intensity on its actor.

## Which way to push

| If you see | Change |
|---|---|
| Shadows crushed to black | Sky Light up, or Film Toe down |
| Shadows soft or grey | Sky Light down, or Film Toe up |
| Colours garish, especially reds | Saturation and Contrast down |
| Not punchy enough | Saturation up (1.3 was too much), Contrast up (1.15 was too much) |
| Units too bright overall | Exposure Compensation down; then Directional Light down to about 4 |
| Flat or plasticky | turn global illumination back to Lumen |

## Notes

- Leave Exposure Metering Mode alone. Manual mode uses physical camera exposure and can turn the screen nearly black.
- Exposure Compensation for every map at once: Project Settings, Rendering, Default Settings, Auto Exposure Bias.
- Post processing does not affect the HUD. Restyle the HUD through its theme data asset (`UTacticalHudTheme`),
  icon and portrait textures, and widget materials.
- Before tinting a unit texture, judge it under these settings: over-exposure washes dark colours out.
