"""Places KBS Unit Sound notifies on unit attack / hit / death montages and walk sequences.

args = {"apply": False}; exec(open(P + "MCPTools/place_sound_markers.py", encoding="utf-8").read())

Only the KBS_Sound notify track is rewritten, so reruns are safe and hand edits on other tracks survive.
Walk clips that live in Fab are copied into /Game/Characters/ first and the AnimBPs are pointed at the copy.
"""
import re
import unreal

APPLY = bool(globals().get("args", {}).get("apply", False))
EAL = unreal.EditorAssetLibrary
ALIB = unreal.AnimationLibrary
POSE = unreal.AnimPoseExtensions
TRACK = "KBS_Sound"
UNITS_DATA = "/Game/_KBS/Data/Units"
BASE = "/Game/Characters/Base/Animations/Units/Animation/"
FAB = "/Game/Fab/"

SWING = "Audio.Unit.Attack.Melee.Swing"
RANGED = "Audio.Unit.Attack.Ranged"
CAST = "Audio.Unit.Cast"
HIT = "Audio.Unit.Reaction.Hit"
DEATH = "Audio.Unit.Reaction.Death"
STEP = "Audio.Unit.Step"

SWING_LEAD = 0.22   # swoosh starts this long before the fastest hand motion
STEP_DELAY = 0.10   # from "foot enters the lowest 15%" to the audible plant

# Fab walk clip -> (project copy, AnimBPs that play it)
FAB_WALKS = {
    FAB + "Environment/Characters/Medieval_infantryman/Demo_animations/Anim_Demo_ThirdPersonWalk":
        (BASE + "Humanoid/Movement/A_humanoid_walk",
         ["/Game/Characters/Base/Animations/Units/Anim_blueprints/Humanoids/ABP_humanoid_base"]),
    FAB + "Environment/Characters/UltimateHorsePack/Animations/A_Horse_Walk_Alternate":
        (BASE + "Horse/A_horse_walk",
         ["/Game/Characters/Base/Animations/Units/Anim_blueprints/Mounts/ABP_rig_horse"]),
    FAB + "Characters/Creatures/Animations/Wolf_Walk":
        (BASE + "Beast/A_wolf_walk",
         ["/Game/Characters/Base/Animations/Units/Anim_blueprints/Beast/ABP_wolf"]),
}
# Riders do not step; their horse does.
MOUNTED_ABPS = ("ABP_rig_rider", "ABP_empire_emperors_lightning")
# Rider and horse montages both run: reactions are marked on the rider only.
SKIP_SETS = ("DA_horse_animset",)

registry = unreal.AssetRegistryHelpers.get_asset_registry()


def data_assets(class_name):
    return [unreal.load_asset(str(a.package_name))
            for a in registry.get_assets_by_path(UNITS_DATA, recursive=True)
            if str(a.asset_class_path.asset_name) == class_name]


def package(obj):
    return obj.get_path_name().split(".")[0]


def first_sequence(montage):
    for track in montage.get_editor_property("slot_anim_tracks"):
        for segment in track.get_editor_property("anim_track").get_editor_property("anim_segments"):
            return segment.get_editor_property("anim_reference")
    return None


def bone_positions(sequence, *candidates):
    """(times, positions) of the first matching bone, or None."""
    length = sequence.get_play_length()
    count = int(length * 30)
    options = unreal.AnimPoseEvaluationOptions()
    poses = [POSE.get_anim_pose_at_time(sequence, length * i / count, options) for i in range(count + 1)]
    names = {str(n).lower().replace("mixamorig_", ""): n for n in POSE.get_bone_names(poses[0])}
    for candidate in candidates:
        bone = names.get(candidate.lower())
        if bone is not None:
            points = []
            for pose in poses:
                v = POSE.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD).translation
                points.append((v.x, v.y, v.z))
            return [length * i / count for i in range(count + 1)], points
    return None


def hand_peaks(sequence):
    sampled = bone_positions(sequence, "righthand", "hand_r")
    if not sampled:
        return []
    times, pts = sampled
    speeds = [(times[i], sum((pts[i + 1][k] - pts[i - 1][k]) ** 2 for k in range(3)) ** 0.5
               / (times[i + 1] - times[i - 1])) for i in range(1, len(times) - 1)]
    peaks = []
    for time, speed in sorted(speeds, key=lambda s: -s[1]):
        if all(abs(time - other) > 0.3 for other, _ in peaks):
            peaks.append((time, speed))
        if len(peaks) == 3:
            break
    return [time for time, _ in peaks]


def impact_time(montage):
    for event in ALIB.get_animation_notify_events(montage):
        notify = event.get_editor_property("notify")
        if notify and notify.get_class().get_name() == "AnimNotify_PlayMontageNotify":
            # the event's own time is the last LinkValue, the first belongs to EndLink
            return float(re.findall(r"LinkValue=([\d.]+)", event.export_text())[-1])
    return None


def attack_marker(montage):
    name = montage.get_name().lower()
    if re.search("scream|fireball|magic", name):
        return 0.0, CAST
    impact = impact_time(montage)
    if re.search("bow|shot", name):
        # the Impact notify is where the projectile leaves
        return impact or 0.0, RANGED
    peaks = hand_peaks(first_sequence(montage))
    before = [t for t in peaks if impact is None or impact <= 0.0 or t <= impact + 0.1]  # the peak may sit on the impact frame
    if not before:
        return 0.0, SWING
    swing = max(before) if impact else before[0]
    return max(0.0, swing - SWING_LEAD), SWING


def step_times(sequence):
    bones = (("leftfoot", "foot_l"), ("rightfoot", "foot_r"))
    if bone_positions(sequence, "fingers_l", "fingers1_l"):  # quadruped: four paws / hooves
        bones = (("toes1_l",), ("toes1_r",), ("fingers_l", "fingers1_l"), ("fingers_r", "fingers1_r"))
    result = []
    for candidates in bones:
        times, pts = bone_positions(sequence, *candidates)
        heights = [p[2] for p in pts[:-1]]  # the last frame repeats the first
        threshold = min(heights) + (max(heights) - min(heights)) * 0.15
        onsets = [times[i] for i in range(len(heights)) if heights[i] <= threshold < heights[i - 1]]
        if onsets:  # one plant per loop; a bounce gives a second onset, keep the last
            result.append((onsets[-1] + STEP_DELAY) % sequence.get_play_length())
    return sorted(result)


def montage_plan():
    plan = {}
    for anim_set in data_assets("UnitAnimationSet"):
        if anim_set.get_name() in SKIP_SETS:
            continue
        for key, montage in anim_set.get_editor_property("montages").items():
            tag = key.export_text()[10:-2]
            if not montage or not tag:
                continue
            if tag == "Animation.Death":
                marker = (0.0, DEATH)
            elif tag == "Animation.HitReaction":
                marker = (0.0, HIT)
            else:
                marker = attack_marker(montage)
            plan[package(montage)] = [marker]
    return plan


def walk_sequences():
    """Walk clips played by the rig AnimBPs, with Fab originals replaced by their project copies."""
    walks = set()
    options = unreal.AssetRegistryDependencyOptions()
    for rig in data_assets("UnitRigDefinition"):
        anim_class = rig.get_editor_property("animation_class")
        if not anim_class:
            continue
        abp = anim_class.get_path_name().split(".")[0]
        if abp.rsplit("/", 1)[-1] in MOUNTED_ABPS:
            continue
        for dependency in registry.get_dependencies(abp, options) or []:
            path = str(dependency)
            name = path.rsplit("/", 1)[-1]
            if "walk" in name.lower() and path.startswith("/Game/"):
                walks.add(path)
    copies = {copy: fab for fab, (copy, _) in FAB_WALKS.items()}
    return sorted({FAB_WALKS[w][0] if w in FAB_WALKS else w for w in walks}), copies


def repoint_walk(fab_path, copy_path, abps):
    if not EAL.does_asset_exist(copy_path):
        print("COPY", fab_path, "->", copy_path)
        if APPLY:
            EAL.duplicate_asset(fab_path, copy_path)
            copy = unreal.load_asset(copy_path)
            # the Fab notifies play Fab sounds (the horse rider jingle); ours replace them
            for track in ALIB.get_animation_notify_track_names(copy):
                ALIB.remove_animation_notify_events_by_track(copy, track)
    for abp_path in abps:
        blueprint = unreal.load_asset(abp_path)
        changed = False
        for node in unreal.ObjectIterator(unreal.AnimGraphNode_SequencePlayer):
            if not node.get_path_name().startswith(abp_path + ".") or ":AnimGraph." not in node.get_path_name():
                continue
            settings = node.get_editor_property("node")
            current = settings.get_editor_property("sequence")
            if current and package(current) == fab_path:
                print("REPOINT", abp_path.rsplit("/", 1)[-1], "->", copy_path.rsplit("/", 1)[-1])
                if APPLY:
                    node.modify()
                    settings.set_editor_property("sequence", unreal.load_asset(copy_path))
                    node.set_editor_property("node", settings)
                    changed = True
        if changed:
            unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
            EAL.save_loaded_asset(blueprint, False)


def write_markers(path, markers):
    if not path.startswith("/Game/Characters/"):
        print("REFUSED", path)
        return False
    print(path.replace("/Game/Characters/", ""),
          " ".join("%.2f:%s" % (t, tag.replace("Audio.Unit.", "")) for t, tag in markers))
    if not APPLY:
        return True
    asset = unreal.load_asset(path)
    if TRACK in [str(n) for n in ALIB.get_animation_notify_track_names(asset)]:
        ALIB.remove_animation_notify_events_by_track(asset, TRACK)
    else:
        ALIB.add_animation_notify_track(asset, TRACK)
    for time, tag in markers:
        notify = ALIB.add_animation_notify_event(asset, TRACK, time, unreal.AnimNotify_UnitSound)
        value = unreal.GameplayTag()
        value.import_text('(TagName="%s")' % tag)
        notify.set_editor_property("sound_tag", value)
    # Sequences need 0.5 so blends don't double steps. Montages need 0: their weight is still low on the
    # first frame, so a marker near the start would be dropped.
    threshold = "0.0" if isinstance(asset, unreal.AnimMontage) else "0.5"
    for index, event in enumerate(ALIB.get_animation_notify_events(asset)):
        notify = event.get_editor_property("notify")
        if notify and isinstance(notify, unreal.AnimNotify_UnitSound):
            result = unreal.KBSAssetToolsLibrary.set_property_text(
                path, "notifies[%d].trigger_weight_threshold" % index, threshold, True, False)
            if not result.success:
                raise RuntimeError(result.message)
    EAL.save_loaded_asset(asset, False)
    return True


print("APPLIED" if APPLY else "DRY RUN")
written = 0
for fab_path, (copy_path, abps) in FAB_WALKS.items():
    repoint_walk(fab_path, copy_path, abps)
for path, markers in sorted(montage_plan().items()):
    written += write_markers(path, markers)
walks, originals = walk_sequences()
for path in walks:
    # before the copy exists the dry run reads the times from the original
    source = path if EAL.does_asset_exist(path) else originals[path]
    markers = [(t, STEP) for t in step_times(unreal.load_asset(source))]
    written += write_markers(path, markers)
print("SUMMARY: %d animations" % written)
