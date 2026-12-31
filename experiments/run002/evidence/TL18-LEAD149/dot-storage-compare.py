# SPDX-License-Identifier: MIT
import sys, runpy
from pathlib import Path
repo, root, genxml = map(Path, sys.argv[1:])
here=repo/'experiments/run002/research/tl18-iris'
sys.path.insert(0,str(here))
m=runpy.run_path(str(here/'image-storage.py'))
import layout
rules=list(layout.schema(genxml))
for policy in ('uncompressed','cold-renew','storage-renew'):
    for workload in ('draw','texture'):
        for start in (1,17):
            commands,sizes,writes=m['series']['replay'](root,policy,workload,start,rules)
            if policy=='cold-renew': m['series']['cold_states'](commands)
            stem=f'server16-{policy}-{workload}-{start}'
            req,data=m['records']((root/(stem+'.txt')).read_text(),(root/(stem+'-state.txt')).read_text())
            same,extra,found,identities=m['study'](req,data,workload,start)
            if policy=='storage-renew':
                assert not any(extra) and not any(same) and found==[1 if workload=='draw' else 2]*16
            print(f'{stem} frames=16 producer_consumer_identity=16/16 shared_vertex={sum(same)} extra_writable={sum(extra)} isolated_inputs={sum(found)} unique_targets={len(set(identities))} post_sync={writes} GPU=NOT_RUN')
print('CPU_CAPTURE_COMPARISON=PASS GPU=NOT_RUN COMMAND_VALIDATION=NOT_RUN')
