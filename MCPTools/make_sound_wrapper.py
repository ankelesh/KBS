"""Creates (or re-takes) MetaSound wrappers as presets of a template (MS_Variation unless "template" is given).

args = {"apply": False, "wrappers": [{
    "path": "/Game/_KBS/Audio/Combat/MS_Combat_Heal",
    "takes": "/Game/Environment/Tactical/Audio/Outcomes/SW_Combat_Heal",  # all <takes>_NN waves, or a list of waves
    "template": "MS_Playlist",  # optional, used on creation; to move a wrapper to another template, recreate it
    "sound_class": "SC_Combat", "concurrency": "CON_Impacts", "attenuation": "ATT_Tactical",  # or None
}], "allow_existing": False}
"""
import re
import unreal; exec(open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "MCPTools/_common.py", encoding="utf-8").read())

TEMPLATES = "/Game/_KBS/Audio/Templates/"
MIX = "/Game/_KBS/Audio/Mix/"


def takes_of(stem):
    if isinstance(stem, list):
        return stem
    folder, name = stem.rsplit("/", 1)
    pattern = re.compile(re.escape(name) + r"_\d+$")
    paths = [p.split(".")[0] for p in unreal.EditorAssetLibrary.list_assets(folder, recursive=False)]
    return sorted(p for p in paths if pattern.match(p.rsplit("/", 1)[1]))


def set_takes(builder, takes):
    literal = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem).create_object_array_meta_sound_literal(
        [unreal.load_asset(t) for t in takes])
    literal = literal[0] if isinstance(literal, tuple) else literal
    result = builder.set_graph_input_default("Waves", literal)
    if result != unreal.MetaSoundBuilderResult.SUCCEEDED:
        raise RuntimeError("could not set Waves: %s" % result)


def configure(asset, spec):
    asset.set_editor_property("sound_class_object", unreal.load_asset(MIX + spec["sound_class"]))
    asset.set_editor_property("concurrency_set", {unreal.load_asset(MIX + spec["concurrency"])})
    if spec.get("attenuation"):
        asset.set_editor_property("attenuation_settings", unreal.load_asset(MIX + spec["attenuation"]))


def make(path, takes, spec):
    exists = asset_exists(path)
    editor = unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem)
    if exists:
        builder, _ = editor.find_or_begin_building(unreal.load_asset(path))
        set_takes(builder, takes)
        asset = unreal.load_asset(path)
    else:
        folder, name = path.rsplit("/", 1)
        builder, _ = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem).create_source_preset_builder(
            name, unreal.load_asset(TEMPLATES + spec.get("template", "MS_Variation")))
        set_takes(builder, takes)
        editor.build_to_asset(builder, "KBS", name, folder)
        asset = unreal.load_asset(path)  # build_to_asset returns the interface, not the asset
    configure(asset, spec)
    if not save(path):
        raise RuntimeError("save failed")


_counts = {"created": 0, "updated": 0, "skipped": 0, "refused": 0}
_lines = []
for _spec in args["wrappers"]:
    _path = normalize_package(_spec["path"])
    _takes = takes_of(_spec["takes"])
    _exists = asset_exists(_path)
    _refusal = guard(_path) or (refuse_existing(_path, args, "editing") if _exists else None)
    if _refusal:
        _counts["refused"] += 1
        _lines.append(_refusal)
    elif not _takes:
        _counts["skipped"] += 1
        _lines.append("SKIP %s: no takes for %s" % (_path, _spec["takes"]))
    else:
        if is_apply(args):
            make(_path, _takes, _spec)
        _counts["updated" if _exists else "created"] += 1
        _lines.append("%s%s: %d take(s), %s" % ("" if is_apply(args) else "WOULD ", _path, len(_takes), _spec["sound_class"]))
finish(args, _lines, _counts)
