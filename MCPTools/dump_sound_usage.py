"""Read-only: writes every input of the missing-sound audit to a JSON file.

args = {"out": "C:/.../sound_usage.json"}
exec(open(P + "MCPTools/dump_sound_usage.py", encoding="utf-8").read())
"""
import json
import unreal

OUT = globals().get("args", {}).get("out", unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "MCPTools/_out/sound_usage.json")
ALIB = unreal.AnimationLibrary
registry = unreal.AssetRegistryHelpers.get_asset_registry()

ABILITY_SLOTS = ("default_attack_ability", "default_move_ability", "default_wait_ability",
                 "default_defend_ability", "default_flee_ability")


def path(obj):
    return obj.get_path_name().split(".")[0] if obj else None


def short(obj):
    return obj.get_name() if obj else None


def prop(obj, name, default=None):
    try:
        return obj.get_editor_property(name)
    except Exception:
        return default


def tag_text(tag):
    text = tag.export_text()
    return text[10:-2] if text.startswith('(TagName="') else ""


def sounds(mapping):
    return {tag_text(k): path(v) for k, v in (mapping or {}).items() if v}


def markers(asset):
    result = []
    for event in ALIB.get_animation_notify_events(asset):
        notify = event.get_editor_property("notify")
        if notify and isinstance(notify, unreal.AnimNotify_KbsUnitSound):
            result.append(tag_text(notify.get_editor_property("sound_tag")))
    return result


# ---- every KBS asset by native base class
CLASSES = {
    "units": unreal.UnitDefinition,
    "visuals": unreal.UnitVisualDefinition,
    "rigs": unreal.UnitRigDefinition,
    "abilities": unreal.UnitAbilityDefinition,
    "presentations": unreal.AbilityPresentationAsset,
    "effects": unreal.BattleEffectDataAsset,
    "sets": unreal.KbsSoundSet,
    "segments": unreal.KbsSoundSegment,
    "configs": unreal.TacticalPresentationBuilderConfig,
}
found = {key: {} for key in CLASSES}
for data in registry.get_assets_by_path("/Game/_KBS", recursive=True):
    name = str(data.asset_class_path.asset_name)
    if name in ("Blueprint", "WidgetBlueprint", "World", "Texture2D", "StaticMesh", "SkeletalMesh",
                "Material", "MaterialInstanceConstant", "NiagaraSystem", "SoundWave", "MetaSoundSource"):
        continue
    asset = unreal.load_asset(str(data.package_name))
    for key, cls in CLASSES.items():
        if isinstance(asset, cls):
            found[key][path(asset)] = asset

out = {key: {} for key in CLASSES}

for key, asset in found["units"].items():
    weapons = []
    for weapon in prop(asset, "default_weapons"):
        weapons.append({"name": str(prop(weapon, "name")), "anim_tag": tag_text(prop(weapon, "anim_tag")),
                        "delivery": path(prop(weapon, "default_delivery"))})
    abilities = {slot: path(prop(asset, slot)) for slot in ABILITY_SLOTS if prop(asset, slot)}
    out["units"][key] = {
        "visual": path(prop(asset, "visual_definition")),
        "weapons": weapons,
        "slots": abilities,
        "additional": [path(a) for a in prop(asset, "additional_abilities") if a],
        "spellbook": [path(a) for a in prop(asset, "spellbook_abilities") if a],
        "size": prop(asset, "unit_size"),
    }

for key, asset in found["visuals"].items():
    rigs = []
    for slot in prop(asset, "rigs"):
        rig = prop(slot, "rig")
        found["rigs"].setdefault(path(rig), rig)
        rigs.append({"id": str(prop(slot, "rig_id")), "rig": path(rig)})
    out["visuals"][key] = {"sounds": path(prop(asset, "sounds")), "rigs": rigs,
                           "anchor": str(prop(asset, "anchor_rig_id"))}

for key, asset in found["rigs"].items():
    meshes = []
    for mesh in prop(asset, "meshes"):
        meshes.append({"mesh": str(prop(mesh, "skeletal_mesh") or prop(mesh, "static_mesh")),
                       "soft": mesh.export_text()[:600], "primary": prop(mesh, "is_primary_mesh")})
    anim_set = prop(asset, "animation_set")
    montages = {}
    if anim_set:
        for tag, montage in prop(anim_set, "montages").items():
            if montage:
                montages[tag_text(tag)] = {"montage": path(montage), "markers": markers(montage)}
    anim_class = prop(asset, "animation_class")
    locomotion = {}
    if anim_class:
        options = unreal.AssetRegistryDependencyOptions()
        for dependency in registry.get_dependencies(path(anim_class), options) or []:
            dep = str(dependency)
            data = unreal.EditorAssetLibrary.find_asset_data(dep) if dep.startswith("/Game/") else None
            if data and str(data.asset_class_path.asset_name) == "AnimSequence":
                locomotion[dep] = markers(unreal.load_asset(dep))
    out["rigs"][key] = {"sounds": path(prop(asset, "sounds")), "meshes": meshes, "anim_set": path(anim_set),
                        "abp": path(anim_class), "montages": montages, "locomotion": locomotion}

for key, asset in found["abilities"].items():
    summoned = prop(asset, "summoned_unit_definition")
    out["abilities"][key] = {
        "class": asset.get_class().get_name(),
        "ability_class": short(prop(asset, "ability_class")),
        "name": str(prop(asset, "ability_name")),
        "presentation": path(prop(asset, "presentation")),
        "passive": prop(asset, "is_passive"),
        "targeting": str(prop(asset, "targeting")),
        "effects": [short(e) for e in prop(asset, "battle_effects") if e],
        "summons": path(summoned),
    }

for key, asset in found["presentations"].items():
    combat = prop(asset, "combat")
    out["presentations"][key] = {
        "topology": str(prop(combat, "topology")),
        "launch": path(prop(combat, "launch_sfx")),
        "trail": path(prop(combat, "trail_sfx")),
        "impact": path(prop(combat, "impact_sfx")),
        "used_by": sorted(str(p) for p in (registry.get_referencers(key, unreal.AssetRegistryDependencyOptions()) or [])),
    }

for key, asset in found["effects"].items():
    out["effects"][key] = {
        "class": asset.get_class().get_name(),
        "name": str(prop(asset, "name")),
        "polarity": str(prop(asset, "polarity")),
        "applied": path(prop(asset, "applied_sfx")),
        "tick": path(prop(asset, "tick_sfx")),
        "used_by": sorted(str(p) for p in (registry.get_referencers(key, unreal.AssetRegistryDependencyOptions()) or [])),
    }

for key, asset in found["sets"].items():
    out["sets"][key] = {"sounds": sounds(prop(asset, "sounds")),
                        "segments": [path(s) for s in prop(asset, "segments")]}
for key, asset in found["segments"].items():
    out["segments"][key] = {"sounds": sounds(prop(asset, "sounds"))}
for key, asset in found["configs"].items():
    out["configs"][key] = {"combat_sounds": path(prop(asset, "combat_sounds"))}

with open(OUT, "w", encoding="utf-8") as handle:
    json.dump(out, handle, indent=1, ensure_ascii=False)
print("SUMMARY: " + ", ".join("%s=%d" % (k, len(v)) for k, v in out.items()))
