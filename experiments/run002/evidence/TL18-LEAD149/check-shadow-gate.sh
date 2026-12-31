#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# RAM fixture only. Invoke as bash check-shadow-gate.sh PATH_TO_HAIKU_GPU
# on the 06472b28 source. No modified checkout or actual driver execution.
set -euo pipefail
ulimit -c 0
repo=$(realpath "${1:?pass Haiku-GPU root}")
run="$repo/experiments/run002"
t="$repo/tests/run002-panel"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# Dot's inert startup patch goes only into the disposable mock build.
patch --silent --batch -o DisplayPublisher.inc "$run/owner/DisplayPublisher.inc" \
    < "$run/evidence/TL18-16/PASSIVE-SAFETY-ONLY.patch"
bash "$repo/tests/run002-probe-stack/prepare-probe-mock.sh" "$repo"
cp -R "$repo/src/add-ons/kernel/drivers/graphics/intel_extreme" candidate
cp "$run"/owner/{ScanoutGate.h,NativeDisplayOwner.h,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} candidate/
cp DisplayPublisher.inc candidate/
python3 -B "$t/prepare.py" "$run/owner/stage-display-candidate.sh"
python3 -B "$t/passive-fixture.py" "$t/panel.cpp" shadow.cpp
# Reuse the official fixture up to (but excluding) the first real clone.
python3 -B - <<'PY'
from pathlib import Path
p=Path("shadow.cpp")
s=p.read_text()
anchor="    // The CPU scanout is still usable via the genuine checked clone path."
assert s.count(anchor)==1
p.write_text(s[:s.index(anchor)])
PY
cat >>shadow.cpp <<'CPP'
    // Synthetic UI updates a disjoint RAM surface. No new area, physical
    // mapping or user-visible panel address is created in this fixture.
    const char* mode=std::getenv("CASE");
    assert(mode && !clones && !n150_gate::canClone(17));
    uint32_t logical[4*1920]{},tile[16]{};
    for (unsigned y=0;y<4;++y) for (unsigned x=0;x<4;++x)
        logical[1920*y+x]=1+4*y+x;
    Run002StageQuarterTurn(reinterpret_cast<uint8_t*>(logical+3),1920*4,-4,4,4,tile,4);
    {
        n150_gate::Writer writer;
        assert(writer.active() && !n150_gate::Writer().active());
        // Model the existing kernel GOP writer in host memory only.
        // On Haiku each short store span also requires n150_gate::StoreSpan.
        for (unsigned y=0;y<4;++y)
            Run002StoreFrontRow(reinterpret_cast<uint8_t*>(gop+(1916+y)*1200),tile+y*4,4);
    }
    for (unsigned y=0;y<4;++y) for (unsigned x=0;x<4;++x)
        assert(gop[(1916+y)*1200+x]==logical[x*1920+3-y]);
    assert(!(n150_gate::sample()&(n150_gate::Shared|n150_gate::Writing)));
    const bool shortReq=!strcmp(mode,"short-clone");
    const bool failedCopy=!strcmp(mode,"copyout");
    if (shortReq || failedCopy) {
        n150_mapping d{};
        if (failedCopy) fault="copyout";
        assert(device_ioctl(a,N150_CLONE_PANEL,&d,shortReq ? 0:sizeof d)!=B_OK);
        assert(!cloneLive && (n150_gate::sample()&n150_gate::Shared));
        assert(clones==unsigned(failedCopy));
    }
    // Boundary only. No UI protocol, actual optical output, engine, GGTT
    // allocation, present(), service start or client binding is simulated.
    uint64_t lease=0;
    assert(owner->hold_display(&lease)==B_OK && lease);
    if (shortReq || failedCopy) {
        assert(owner->screen(lease,N150_SCREEN_TAKE,false)==N150_GATE_ALIAS);
        printf("case=%s no_live_clone=1 shared=1 TAKE=ALIAS\n",mode);
    } else if (!strcmp(mode,"writer")) {
        n150_gate::Writer writer;
        assert(writer.active());
        assert(owner->screen(lease,N150_SCREEN_TAKE,false)==N150_GATE_WRITER);
        printf("case=busy_writer TAKE=WRITER\n");
    } else {
        assert(!strcmp(mode,"shadow"));
        assert(owner->screen(lease,N150_SCREEN_TAKE,false)==N150_GATE_OK);
        assert(!n150_gate::Writer().active() && !n150_gate::canClone(17));
        assert(owner->screen(lease,N150_SCREEN_CONFIRM,false)==N150_GATE_OK);
        assert(owner->picture(lease,pixels.data()+1,false)==B_OK);
        assert(owner->picture(lease,pixels.data()+1,true)==B_OK);
        assert(!owner->clone_ready(sPublisher));
        assert(owner->screen(lease,N150_SCREEN_FINISH,true)==N150_GATE_OK);
        assert(n150_gate::Writer().active() && !n150_gate::canClone(17));
        printf("case=shadow rotated_pixels=16 clone=0 TAKE=OK CONFIRM=OK PICTURE=OK FINISH=OK\n");
    }
    assert(owner->release_display(lease,true)==B_OK);
    assert(device_free(b)==B_OK && device_free(a)==B_OK);
    assert(!reserved && !refs && !held && !panelLive && !cloneLive && !desktopStarts);
}
CPP
cxx=("${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all
    -DN150_DESKTOP_SESSION -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci"
    -Icandidate -I"$run/boot" -I"$run/owner" -I"$run/kernel" -I"$run/render" -I"$t")
"${cxx[@]}" -c "$run/owner/NativeDisplayOwner.cpp" -o owner.o
"${cxx[@]}" -c "$run/owner/NativeScanout.cpp" -o scan.o
"${cxx[@]}" shadow.cpp owner.o scan.o -o test
for variant in shadow writer short-clone copyout; do
    CASE="$variant" ./test passive valid
done
echo 'SHADOW_BOUNDARY=PASS HOST_RAM_ONLY=1 DEVICE=NOT_RUN SERVICE=NOT_RUN GPU=NOT_RUN'
