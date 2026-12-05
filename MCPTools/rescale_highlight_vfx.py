# Duplicates the Fab highlight Niagara systems into /Game/_KBS/VFX/Highlights/ and rescales them
# so the biggest ring is `ring_target` wide. Dry-run by default.
# Usage: args = {"ring_target": 200.0, "apply": True, "allow_existing": False}; exec(open(...).read())
# After apply: open each NS_Highlight_* in the Niagara editor, Compile + Save (no Python compile API),
# then point UGridConfig.HighlightNiagaraSystems at the copies.
import re
import unreal

_a = globals().get("args", {})
RING_TARGET = float(_a.get("ring_target", 200.0))
APPLY = bool(_a.get("apply", False))
ALLOW_EXISTING = bool(_a.get("allow_existing", False))

RING_AUTHORED = 450.0  # largest Uniform Sprite Size in the KTP Bottom systems
K = RING_TARGET / RING_AUTHORED
SRC = '/Game/Fab/VFX/KTP_Effect/Particles/Bottom/'
DST = '/Game/_KBS/VFX/Highlights/'
NAMES = ['Bottom06-01', 'Bottom06-02', 'Bottom02-01', 'Bottom16-01']
FLOATS = {'InitializeParticle.Uniform Sprite Size', 'InitializeParticle.Uniform Sprite Size Min',
          'InitializeParticle.Uniform Sprite Size Max', 'SphereLocation.Sphere Radius'}
VECS = {'InitializeParticle.Position Offset', 'BoxLocation.Box Size', 'BoxLocation.Box Offset',
        'SphereLocation.Offset', 'Collision.Analytical Collision Plane Position 2',
        'AddVelocity.Scale Added Velocity'}


def _scaled(param_type, value):
    if param_type == 'Float':
        return '%f' % (float(value) * K)
    parts = [float(x) for x in re.match(r'\(([^)]*)\)', value).group(1).split(',')]
    return '(' + ', '.join('%f' % (p * K) for p in parts) + ')'


def _edits(path):
    emitters = re.findall(r'^\[(.+?)\] Enabled', unreal.NiagaraService.debug_activation(path), re.M)
    for emitter in emitters:
        for p in unreal.NiagaraService.list_rapid_iteration_params(path, emitter):
            key = p.parameter_name.split('.', 2)[-1]
            if (key in FLOATS or key in VECS) and 'raw' not in p.value:
                yield emitter, p


for name in NAMES:
    dst = DST + 'NS_Highlight_' + name.replace('-', '_')
    exists = unreal.EditorAssetLibrary.does_asset_exist(dst)
    if exists and not ALLOW_EXISTING:
        print('SKIP (exists, pass allow_existing)', dst)
        continue
    planned = list(_edits(SRC + name))
    if not APPLY:
        print('WOULD duplicate %s -> %s, %d edits, K=%.4f' % (SRC + name, dst, len(planned), K))
        continue
    unreal.EditorAssetLibrary.make_directory(DST)
    if exists:
        unreal.EditorAssetLibrary.delete_asset(dst)
    assert unreal.EditorAssetLibrary.duplicate_asset(SRC + name, dst) is not None, name
    done = sum(1 for emitter, p in _edits(dst)
               if unreal.NiagaraService.set_rapid_iteration_param_by_stage(
                   dst, emitter, p.script_type, p.parameter_name, _scaled(p.parameter_type, p.value)))
    unreal.EditorAssetLibrary.save_asset(dst)
    print('SUMMARY', dst, 'edits applied:', done, 'of', len(planned))
