#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Read-only GitHub downloads. No workflow dispatch, checkout or guest execution.
set -euo pipefail
export LC_ALL=C
unset PYTHONOPTIMIZE
dir=${1:?new directory}
live=${2:?Live Actions run id}
component=${3:?components Actions run id}
[[ $live =~ ^[0-9]+$ && $component =~ ^[0-9]+$ ]]
mkdir "$dir"
cd "$dir"
project=repos/Cadiocto/Haiku-GPU/actions
fetch() {
    local id=$1 prefix=$2
    gh api "$project/runs/$id" --jq '{id,name,head_branch,head_sha,run_number,run_attempt,event,status,conclusion,run_started_at,created_at,updated_at,html_url,path,referenced_workflows,repository:(.repository|{id,full_name}),head_repository:(.head_repository|{id,full_name})}' >"${prefix}run.json"
    gh api "$project/runs/$id/jobs?per_page=100" --jq '{total_count,jobs:[.jobs[]|{id,run_id,run_attempt,head_sha,name,status,conclusion,steps}]}' >"${prefix}jobs.json"
    gh api "$project/runs/$id/artifacts?per_page=100" >"${prefix}artifacts.json"
    python3 -B - "$prefix" "$id" >"${prefix}downloads" <<'PY'
import json,sys
prefix,rid=sys.argv[1:]
run=json.load(open(prefix+'run.json'))
assert run['id']==int(rid) and run['conclusion']=='success'
n=str(run['run_number'])
wanted = {'N150-native-components-'+n:'components.zip'} if prefix else {
    'RenkuOS-N150-BCS0-Live-'+n:'live.zip','CP37D-BCS0-offline-evidence-'+n:'diagnostics.zip'}
for a in json.load(open(prefix+'artifacts.json'))['artifacts']:
    assert type(a['id']) is int and not a['expired']
    print(a['id'],wanted.pop(a['name']))
assert not wanted
PY
    while read -r artifact name; do
        gh api "$project/artifacts/$artifact/zip" >"$name"
    done <"${prefix}downloads"
    rm "${prefix}downloads"
}
fetch "$live" ''
fetch "$component" component-
