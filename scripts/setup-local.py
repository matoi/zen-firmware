#!/usr/bin/env python3
"""Clone only missing ZEN dependencies, never reset or update existing checkouts."""
from pathlib import Path
import subprocess
import yaml

zen = Path(__file__).resolve().parents[1]
manifest = yaml.safe_load((zen / 'config/west.yml').read_text())['manifest']
modules = zen / '.local/modules'
modules.mkdir(parents=True, exist_ok=True)
for project in manifest['projects']:
    if project.get('remote') != 'sekigon-gonnoc':
        continue
    target = modules / project['name']
    url = f'https://github.com/sekigon-gonnoc/{project["name"]}.git'
    if target.exists():
        if not (target / 'zephyr/module.yml').is_file():
            raise SystemExit(f'Incomplete module at {target}; inspect it manually (left untouched)')
        print(f'Keeping existing {target}')
        continue
    subprocess.run(['git', 'clone', '--depth', '1', '--branch', project['revision'], url, str(target)], check=True)
