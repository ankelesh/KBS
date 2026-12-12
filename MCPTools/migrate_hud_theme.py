"""One-off: copy the HUD look from DA_HudVisual into DA_TacticalHudTheme and the *Config properties.
args = {"apply": True} to write, {"verify": True} to only compare old and new values."""
exec(open(r"E:/Projects/unreal_projects/KBS/MCPTools/_common.py").read())

require_tools()
args = globals().get("args", {})
SOURCE = "/Game/_KBS/Data/HUD/DA_HudVisual"
THEME = "/Game/_KBS/Data/HUD/DA_TacticalHudTheme"

# whole values, same property name on both assets
THEME_COPIES = [
    "panel_text", "unit_name_text", "info_card_brush", "details_card_brush", "mechanic_card_brush",
    "popup_card_brush", "square_portrait_material", "status_indicators", "medallion", "armour", "weapon",
    "statline", "team_panel", "health_overlay", "effect_semaphore", "turn_queue", "action_history",
    "combat_log", "ability_tip",
]
# config property -> (old struct, fields)
CONFIG_COPIES = {
    "medallion_config": ("medallion", ["low_health_threshold", "medium_health_threshold"]),
    "armour_config": ("armour", ["slot_order", "quarter_thresholds"]),
    "weapon_config": ("weapon", ["target_labels"]),
    "turn_queue_config": ("turn_queue", ["collapsed_by_default", "turn_caption", "collapse_glyph", "expand_glyph"]),
    "team_panel_config": ("team_panel", ["ally_team_name", "enemy_team_name"]),
    "combat_log_config": ("combat_log", ["collapsed_by_default", "collapse_caption", "expand_caption"]),
    "ability_tip_config": ("ability_tip", ["collapsed_by_default"]),
}
ACT_COLORS = ["cannot_act_color", "acted_color", "can_act_color", "flanking_color"]


def migrate(source, theme):
    for name in THEME_COPIES:
        theme.set_editor_property(name, source.get_editor_property(name))

    for config_name, (old_name, fields) in CONFIG_COPIES.items():
        old = source.get_editor_property(old_name)
        config = source.get_editor_property(config_name)
        for field in fields:
            config.set_editor_property(field, old.get_editor_property(field))
        source.set_editor_property(config_name, config)

    medallion = source.get_editor_property("medallion")
    act = theme.get_editor_property("act_state_colors")
    for field in ACT_COLORS:
        act.set_editor_property(field, medallion.get_editor_property(field))
    theme.set_editor_property("act_state_colors", act)

    damage = theme.get_editor_property("damage_sources")
    damage.set_editor_property("colors", source.get_editor_property("armour").get_editor_property("source_colors"))
    theme.set_editor_property("damage_sources", damage)

    types = source.get_editor_property("action_history").get_editor_property("action_types")
    history = theme.get_editor_property("action_history")
    history.set_editor_property("action_icons", {tag: types[tag].get_editor_property("icon") for tag in types})
    theme.set_editor_property("action_history", history)
    names = source.get_editor_property("action_history_config")
    names.set_editor_property("action_names", {tag: types[tag].get_editor_property("name") for tag in types})
    source.set_editor_property("action_history_config", names)

    source.set_editor_property("theme", theme)


def text_of(asset_path, prop):
    result = LIB.get_property_text(asset_path, prop)
    if not result.success:
        raise RuntimeError("%s %s: %s" % (asset_path, prop, result.message))
    return str(result.value)


def pairs():
    """(old path on SOURCE, new asset, new path)"""
    for name in THEME_COPIES:
        yield name, THEME, name
    for config_name, (old_name, fields) in CONFIG_COPIES.items():
        for field in fields:
            yield "%s.%s" % (old_name, field), SOURCE, "%s.%s" % (config_name, field)
    for field in ACT_COLORS:
        yield "medallion.%s" % field, THEME, "act_state_colors.%s" % field
    yield "armour.source_colors", THEME, "damage_sources.colors"


def verify():
    bad = []
    count = 0
    for old_path, asset, new_path in pairs():
        count += 1
        old, new = text_of(SOURCE, old_path), text_of(asset, new_path)
        if old != new:
            bad.append("DIFF %s -> %s\n  %s\n  %s" % (old_path, new_path, old[:300], new[:300]))

    source = unreal.EditorAssetLibrary.load_asset(SOURCE)
    theme = unreal.EditorAssetLibrary.load_asset(THEME)
    types = source.get_editor_property("action_history").get_editor_property("action_types")
    icons = theme.get_editor_property("action_history").get_editor_property("action_icons")
    names = source.get_editor_property("action_history_config").get_editor_property("action_names")
    for tag in types:
        count += 1
        if icons.get(tag) != types[tag].get_editor_property("icon") or str(names.get(tag)) != str(types[tag].get_editor_property("name")):
            bad.append("DIFF action %s" % tag.export_text())
    if len(icons) != len(types) or len(names) != len(types):
        bad.append("DIFF action count: types=%d icons=%d names=%d" % (len(types), len(icons), len(names)))
    if source.get_editor_property("theme") != theme:
        bad.append("DIFF theme reference not set")
    emit(bad + ["VERIFY: %d values compared, %d differences, %d action types" % (count, len(bad), len(types))])


if args.get("verify"):
    verify()
elif not is_apply(args):
    print("DRY RUN")
    print("WOULD %s %s" % ("update" if asset_exists(THEME) else "create", THEME))
    for old_path, asset, new_path in pairs():
        print("WOULD copy %s -> %s:%s = %s" % (old_path, asset.rsplit("/", 1)[-1], new_path, text_of(SOURCE, old_path)[:80]))
    print("WOULD split action_history.action_types into theme action_icons and config action_names")
    print("WOULD set %s theme" % SOURCE)
else:
    theme_asset = None
    if asset_exists(THEME):
        theme_asset = unreal.EditorAssetLibrary.load_asset(THEME)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.TacticalHudTheme)
        folder, name = THEME.rsplit("/", 1)
        theme_asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.TacticalHudTheme, factory)
    migrate(unreal.EditorAssetLibrary.load_asset(SOURCE), theme_asset)
    print("APPLIED; saved theme=%s definition=%s" % (save(THEME), save(SOURCE)))
    verify()
