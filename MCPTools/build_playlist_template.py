"""Builds Templates/MS_Playlist: shuffles `Waves`, plays a track, takes the next when it ends. Never finishes.

args = {"apply": False}

Building over an existing asset fails silently in the engine, so an existing template is left alone.
"""
import unreal; exec(open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "MCPTools/_common.py", encoding="utf-8").read())

PATH = "/Game/_KBS/Audio/Templates/MS_Playlist"
OK = unreal.MetaSoundBuilderResult.SUCCEEDED


def check(result, what):
    if result != OK:
        raise RuntimeError("%s failed" % what)


def build():
    system = unreal.get_engine_subsystem(unreal.MetaSoundBuilderSubsystem)
    builder, on_play, _, outputs, result = system.create_source_builder(
        "MS_Playlist", unreal.MetaSoundOutputAudioFormat.STEREO, False)
    check(result, "create builder")

    def node(namespace, name, variant):
        handle, result = builder.add_node_by_class_name(unreal.MetasoundFrontendClassName(namespace, name, variant), 1)
        check(result, "add " + name)
        return handle

    def pin(handle, name, output=False):
        find = builder.find_node_output_by_name if output else builder.find_node_input_by_name
        found, result = find(handle, name)
        check(result, "pin " + name)
        return found

    def connect(source, target):
        check(builder.connect_nodes(source, target), "connect")

    shuffle = node("Array", "Shuffle", "WaveAsset:Array")
    player = node("UE", "Wave Player", "Stereo")
    literal = system.create_object_array_meta_sound_literal([])
    literal = literal[0] if isinstance(literal, tuple) else literal
    waves, result = builder.add_graph_input_node("Waves", "WaveAsset:Array", literal)
    check(result, "add Waves input")

    connect(waves, pin(shuffle, "In Array"))
    # MetaSound rejects cycles, even trigger ones: "finished" goes through a variable read one block late.
    any_trigger = node("TriggerAny", "Trigger Any (2)", "")
    check(builder.add_graph_variable("Finished", "Trigger", system.create_bool_meta_sound_literal(False)[0]),
          "add variable")
    set_finished, result = builder.add_graph_variable_set_node("Finished")
    check(result, "add set node")
    finished_delayed, result = builder.add_graph_variable_get_delayed_node("Finished")
    check(result, "add delayed get node")

    connect(on_play, pin(any_trigger, "In 0"))
    connect(pin(finished_delayed, "Value", True), pin(any_trigger, "In 1"))
    connect(pin(any_trigger, "Out", True), pin(shuffle, "Next"))
    connect(pin(shuffle, "On Next", True), pin(player, "Play"))
    connect(pin(shuffle, "Value", True), pin(player, "Wave Asset"))
    connect(pin(player, "On Finished", True), pin(set_finished, "Value"))
    connect(pin(player, "Out Left", True), outputs[0])
    connect(pin(player, "Out Right", True), outputs[1])

    folder, name = PATH.rsplit("/", 1)
    unreal.get_editor_subsystem(unreal.MetaSoundEditorSubsystem).build_to_asset(builder, "KBS", name, folder)
    if not save(PATH):
        raise RuntimeError("save failed")


_counts = {"created": 0, "skipped": 0, "refused": 0}
_lines = []
if asset_exists(PATH):
    _counts["skipped"] += 1
    _lines.append("SKIP %s: already exists" % PATH)
else:
    if is_apply(args):
        build()
    _counts["created"] += 1
    _lines.append(("" if is_apply(args) else "WOULD create ") + PATH)
finish(args, _lines, _counts)
