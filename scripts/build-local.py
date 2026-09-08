#!/usr/bin/env python3
"""Build an exact build.yaml entry in the existing ZMK workspace."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import yaml

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--workspace', type=Path, required=True)
parser.add_argument('--modules', required=True)
parser.add_argument('--pristine', default='')
parser.add_argument('--check', action='store_true')
parser.add_argument('artifact', nargs='?')
args = parser.parse_args()
args.modules = ';'.join(str(Path(p).resolve()) for p in args.modules.split(';'))
zen = Path(__file__).resolve().parents[1]
workspace = args.workspace.resolve()
west = workspace / '.venv/bin/west'
if not west.is_file():
    parser.error(f'Missing existing west environment: {west}')
for module in args.modules.split(';'):
    if not (Path(module) / 'zephyr/module.yml').is_file():
        parser.error(f'Missing module: {module}; run setup-zen for ZEN dependencies')
subprocess.run([str(west), 'topdir'], cwd=workspace, check=True)
entries = yaml.safe_load((zen / 'build.yaml').read_text())['include']
if args.check:
    print(f'ZEN: {len(entries)} build variants; existing workspace and module paths OK')
    raise SystemExit(0)
entry = next((e for e in entries if e.get('artifact-name', e['shield']) == args.artifact), None)
if entry is None:
    parser.error(f'Unknown ZEN artifact: {args.artifact}')
build_dir = workspace / 'app/build' / ('zen_' + args.artifact if args.artifact == 'settings_reset' else args.artifact)
command = [str(west), 'build']
if args.pristine == 'pristine':
    command += ['-p', 'always']
command += ['-d', str(build_dir), '-b', entry['board']]
for snippet in entry.get('snippet', '').split():
    command += ['-S', snippet]
command += ['--', f'-DZMK_CONFIG={zen / "config"}', f'-DSHIELD={entry["shield"]}', f'-DZMK_EXTRA_MODULES={args.modules}']
env = os.environ.copy()
env['PATH'] = str(workspace / '.venv/bin') + os.pathsep + env.get('PATH', '')
env['VIRTUAL_ENV'] = str(workspace / '.venv')
# Keep the build cache in the module's local area; honor caller overrides.
env.setdefault('CCACHE_DIR', str(zen / '.local/ccache'))
subprocess.run(command, cwd=workspace / 'app', env=env, check=True)
source = build_dir / 'zephyr/zmk.uf2'
if not source.is_file() or source.stat().st_size == 0:
    raise SystemExit(f'Build did not produce a non-empty UF2: {source}')
out = workspace / 'firmware' / (args.artifact + '.uf2')
out.parent.mkdir(exist_ok=True)
shutil.copy2(source, out)
print(f'Built {out}')
