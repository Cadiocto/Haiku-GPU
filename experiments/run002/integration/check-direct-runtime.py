#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Audit the standalone player and the existing private runtime, without running target code."""
import argparse
import mmap
from pathlib import Path
import runpy
import sys
import tempfile

import direct_payload as app

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent/"boot/media"))
import private_va as va
import private_mesa as mesa
import probes
from anyboot_hpkg import require, sha

CHECK = runpy.run_path(str(HERE/"verify-direct.py"))
HISTORICAL = {
    # Direct, Iris and Mesa manifests, respectively. Their client predates
    # the surfaceless Core change. Never compare it to a newer checkout.
    "207445979a8cfdb780d714878ea48e0efc840ba4": (
        "7577d71a93ae1d72f46d05539591da7806bf1e0cf0fdb3dbb84d4c5f01077711",
        "f41e459c7b957fde991ee900c4cef45e4b27aa9aeb7f0e112fb516f3e526852a",
        "a2481cb1fe63c0fdd49ad0df921c6eedae38c02285d61c4000ec23b71a535af9"),
    "09d01f803e53f2d320b766a0626863e031137cce": (
        "4d849db57e5832209cca8d02554cc23e8aeff846b25a5fecc4422386b66c0a12",
        "c678ba7b80945c1992e21159bef83ed466bd3983a33c426d582e3306f4f3216f",
        "daaf9ae337d5aa2e980c06737c2f2102387274e37384af3a9e7fe400e303576a"),
}
# #133 and #134 used a pbuffer for draw. Keep the complete Direct
# checks for their generation. Pin only graphics inputs in this offline
# comparison. Live always checks the candidate's actual sources.
REFERENCE_GRAPHICS = {key: value[1:] for key, value in HISTORICAL.items()}
REFERENCE_GRAPHICS.update({
    "1e28e9525d37d0c0ed6231e871a2c7baeccd8743": (
        "4e7fb61382d263befa1ba72a443e2b79f4b87898c57831770ffe7ce3294d2cf2",
        "19ec6142be656df7e646ddb8358eaa23438c47550fb11cc33dfe919c6a027890"),
    "1b47c9406b11940ab64c69883e980210b35fa1f4": (
        "ca46443388a3369860ede0d2bace40dcae23c7a7e2e2b83eb326f0cbd0e18ef3",
        "4a67656aca08b40f4430da16d2e5f38d2d4ba9c6a5d76bc8ffcd20a20b6d886d"),
})
EGL = {"eglGetCurrentSurface", "eglQuerySurface", "eglSwapBuffers", "eglSwapInterval"}
TRANSFER = {"vaCreateImage", "vaDestroyImage", "vaGetImage", "vaMapBuffer",
            "vaUnmapBuffer", "vaSyncSurface2", "vaQueryVendorString", "vaQueryConfigProfiles"}
FFMPEG = {va.UTIL, va.CODEC, "libavfilter.so.9", "libavformat.so.60",
          "libswscale.so.7", "libswresample.so.4"}


def direct(root, candidate, scratch):
    folder, media = root/"native-direct", root/"native-components/media"
    digest = app.read(folder/"DIRECT.sha256")
    old = candidate in HISTORICAL
    if old:
        require(sha(digest) == HISTORICAL[candidate][0], "historical Direct fingerprint")
    index = app.manifest(digest)
    require(index.keys() == {f.name for f in folder.iterdir() if f.name != "DIRECT.sha256"},
            "unexpected Direct artifact contents")
    for name, value in index.items():
        require(sha(app.read(folder/name)) == value, "bad Direct digest "+name)
    require(app.read(folder/"inputs.txt").decode().splitlines()[:3] == [
            "CANDIDATE="+candidate, "RENKUOS_SOURCE="+va.OS_PIN, "COMPILER="+va.IMAGE],
            "Direct provenance")
    if old:
        app.check_sources(folder, media, worker=False, kit=False)
    else:
        app.verify(app.payload(folder, media), app.read(folder/app.HPKG))
    payload = {}
    for member, source in app.FILES.items():
        if old and member in (app.KIT, app.WORKER):
            continue
        data = payload[member] = app.read(folder/source)
        (scratch/source).write_bytes(data)
    if old:
        CHECK["verify_pair"](scratch, media, historical=True)
        print("HISTORICAL_PAIR_ONLY=1 DIRECT_WINDOW_WORKER=ABSENT APP_LOCAL_KIT=ABSENT")
    else:
        CHECK["verify"](scratch, media)
    return payload


def runtime(components, candidate, scratch):
    require(("CANDIDATE_SHA="+candidate) in app.read(components/"BUILD.txt").decode().splitlines(),
            "component mismatch")
    bins = va.checked_files(components/"media", "MEDIA.sha256", va.NAMES)
    images = {}
    for name, data in bins.items():
        leaf = va.NAMES[name]
        images[leaf] = va.inspect_elf(data, leaf, scratch)
    payload = {va.member(va.NAMES[name]): data for name, data in bins.items()}
    if candidate in REFERENCE_GRAPHICS:
        iris = components.parent/"native-iris"
        require(sha(app.read(iris/"IRIS.sha256")) == REFERENCE_GRAPHICS[candidate][0] and
                sha(app.read(components.parent/"native-mesa/MESA.sha256")) == REFERENCE_GRAPHICS[candidate][1],
                "historical graphics fingerprint")
        fields = probes.files(iris, probes.CLIENT[0], probes.CLIENT[1:], va)
        probes.verify(probes.IRIS, fields[probes.IRIS], scratch, va)
        clients = {va.BASE+probes.IRIS: fields[probes.IRIS]}
    else:
        clients = probes.collect(components, candidate, va)
    payload.update(mesa.collect(components, candidate, clients, va))
    for leaf in mesa.LIBS:
        images[leaf] = va.closure.read_image(payload[va.BASE+leaf], leaf, scratch)
    require(EGL <= images[mesa.EGL].exports, ("window EGL dispatch", EGL-images[mesa.EGL].exports))
    require(TRANSFER <= images[va.VA].exports, ("VA transfer API", TRANSFER-images[va.VA].exports))
    require(b"RenkuOS N150 native VLD\0" in bins[va.DRIVER], "normal VA vendor")
    ip = "vaGetDisplayRenkuN150IP"
    available = ip in images[va.VA].exports
    selected = ip in images[va.UTIL].imports
    require(not selected or (available and b"renku-ip\0" in bins["libavutil.so"]),
            "unresolved opt-in VA IP transport")
    if available:
        require(b"RenkuOS N150 AVC High IP subset\0" in bins[va.DRIVER], "IP vendor")
    if candidate not in HISTORICAL:
        require(available and selected, "missing explicit renku-ip connection")
    # The optional FFmpeg connection is independent of Direct's modes.
    # A worker may inline or remove the unused HEVC branch at link time.
    hcp = va.check_hcp(images[va.VA], images[va.UTIL], bins)
    print("PRIVATE_HCP_ABI=%d HCP_EXECUTED=0" % hcp)
    print("DIRECT_DISPATCH=PASS WINDOW_EGL=%d VA_TRANSFER=%d IP_API=%d IP_FFMPEG=%d DIRECT_IP_DEFAULT=0" %
          (len(EGL), len(TRANSFER), available, selected))
    return payload


def reference(iso, tree, scratch):
    with iso.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        print("REFERENCE_ISO="+sha(raw)+" MIXED_REVISION_MODEL=1")
        bfs = va.BFS(raw)
        active, _ = va.closure.inspect_bfs(bfs)
        for key, ino in active.items():
            package = va.Package(bfs.stream(ino))
            tree.add(key, package, scratch)
            package.chunk.cache_clear()
    require(not tree.closure()[1], "reference dependencies")
    require("ffmpeg6" in tree.packages and "haiku" in tree.packages, "reference runtime")


def routes(payload, tree, scratch, reference_iso):
    for name, data in payload.items():
        if not data.startswith(b"\x7fELF"):
            continue
        tree.images[name] = va.closure.read_image(data, name, scratch)
        tree.files[name] = 0o755
    for link, dest in va.aliases(payload).items():
        tree.links["/boot/system/"+link] = dest
        tree.files[link] = 0o777
    va.private_edges(tree)
    # #131 and #132 have no child. In that case only model its search path
    # using the adjacent executable and test the extra dynamic entry points.
    program = app.WORKER if app.WORKER in payload else va.BASE+va.SMOKE
    for leaf in va.libraries(payload):
        require(tree.provider(program, leaf, program) == va.BASE+leaf, "private alias "+leaf)
    egl = va.BASE+mesa.EGL
    require(tree.provider(egl, mesa.DRM, program) == va.BASE+mesa.DRM, "wrong Mesa DRM")
    require(not tree.resolve("/boot/system/lib/"+mesa.EGL), "global N150 EGL")
    require(FFMPEG <= set(tree.images[app.PLUGIN].needed), "missing system plugin FFmpeg library")
    if app.KIT in payload:
        for target in (app.PLAYER, app.PLUGIN):
            require(tree.provider(target, "libmedia.so", app.PLAYER) == app.KIT, "wrong private kit")
    if app.WORKER in payload:
        worker = tree.images[program]
        exports = set().union(*(tree.images[va.BASE+lib].exports for lib in va.PRIVATE))
        missing = {name for name in worker.imports-exports if name.startswith(("va", "av"))}
        require(not missing, ("unresolved worker imports", sorted(missing)))
        require(b"RenkuOS N150 native VLD\0" in payload[program]
                and b"RenkuOS N150 AVC High IP subset\0" in payload[program]
                and b"renku-ip\0" in payload[program], "missing explicit Direct IP mode")
    if reference_iso:
        for lib in FFMPEG:
            target = tree.provider(app.PLUGIN, lib, app.PLAYER)
            require(target.startswith("lib/") and tree.file_owner[target].startswith("ffmpeg6-"),
                    "wrong system FFmpeg "+target)
        require(tree.provider("apps/MediaPlayer", "libmedia.so", "apps/MediaPlayer")
                == "lib/libmedia.so", "Live Media Kit changed")
        edges, errors = tree.closure()
        require(not errors, ("mixed closure", sorted(errors)[:8]))
        print("MODEL_CLOSURE=PASS IMAGES=%d EDGES=%d STOCK_FFMPEG=%d" %
              (len(tree.images), len(edges), len(FFMPEG)))
    else:
        print("SYSTEM_SYMBOLS=DEFERRED_TO_ISO")
    print("PRIVATE_DEPENDENCIES=PASS ALIASES=%d TARGET_EXECUTION=0" % len(va.aliases(payload)))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("artifact", type=Path)
    cli.add_argument("--reference-iso", type=Path)
    args = cli.parse_args()
    first = app.read(args.artifact/"source.txt").decode().splitlines()[0]
    require(first.startswith("CANDIDATE="), "missing artifact identity")
    candidate = first.split("=", 1)[1]
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        staged = direct(args.artifact, candidate, scratch)
        staged.update(runtime(args.artifact/"native-components", candidate, scratch/"lib"))
        tree = va.closure.Tree()
        if args.reference_iso:
            reference(args.reference_iso, tree, scratch/"target")
        routes(staged, tree, scratch/"target", args.reference_iso)
