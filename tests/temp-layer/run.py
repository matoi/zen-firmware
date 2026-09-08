#!/usr/bin/env python3
"""Host regression test of the actual local ZMK temp-layer source with fake RTOS APIs."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
source = Path(sys.argv[1]).resolve() / 'app/src/pointing/input_processor_temp_layer.c'
with tempfile.TemporaryDirectory(prefix='zen-temp-layer-') as directory:
    tmp = Path(directory)
    for name in re.findall(r'#include <([^>]+)>', source.read_text()):
        header = tmp / name
        header.parent.mkdir(parents=True, exist_ok=True)
        header.write_text('#include "stubs.h"\n')
    binary = tmp / 'test'
    subprocess.run(['cc','-std=c99','-I',str(here),'-I',str(tmp),f'-DTEMP_LAYER_SOURCE="{source}"',str(here/'test.c'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
    # Exercise the actual conditional macros for one and multiple DT instances.
    definitions = '\n'.join(line for line in source.read_text().splitlines() if line.startswith('#define NEEDS_'))
    for count in [0,1,2,3]:
        for enabled in [0,1]:
            content = definitions + f'\n#define DT_INST_PROP_HAS_IDX(...) {enabled}\n#define DT_INST_PROP_OR(...) {enabled}\n'
            content += '#define DT_INST_FOREACH_STATUS_OKAY(fn) ' + ' '.join(f'fn({i})' for i in range(count)) + '\n'
            for kind in ['POSITION','KEYCODE']:
                content += f'#if (0 DT_INST_FOREACH_STATUS_OKAY(NEEDS_{kind}_HANDLERS)) != {int(count>0 and enabled>0)}\n#error subscription selection failed\n#endif\n'
            subprocess.run(['cc','-E','-x','c','-'], input=content, text=True, stdout=subprocess.DEVNULL, check=True)
    print('PASS: subscription macros for 0/1/2/3 instances, with and without handlers')
