#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inventory uninstalled RenkuOS outputs. This never runs target code."""
import hashlib
from pathlib import Path
import subprocess
import sys

KERNEL = "libn150_components.a"
DRAWING = "libasdrawing.a"
DRIVERS = {"n150_render": b"misc/n150_render", "n150_buffer_lab": b"misc/n150_buffer_lab"}
APPS = {"n150-render-client": b"/dev/misc/n150_render",
        "n150-buffer-lab-smoke": b"/dev/misc/n150_buffer_lab",
        "n150-area-check": b"PASS N150 area IPC",
        "n150-surface-check": b"synthetic RCS images, NV12/P010 queue",
        "app_server": b"/dev/misc/n150_render"}


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def run(*args):
    return subprocess.check_output(args, text=True, errors="replace", env={"LC_ALL": "C"})


def archive(path, out):
    name = path.name
    members = run("ar", "t", path).splitlines()
    count = len(members)
    expected = (["NativeRenderService", "CopyJob", "BcsDispatch", "PinnedCopyMemory",
                 "GgttReservation", "PpgttAddressSpace", "PinnedAddressSpace", "NativeCache",
                 "PinnedRcsMemory", "FrameRing", "NativeFrameArena", "NativeFrameRoute", "NativeVtdImage", "NativeRcsGgtt", "NativeRcsDma", "NativeRcsWindow", "Run002Rcs"] if name == KERNEL else
                ["BitmapDrawingEngine", "DrawingEngine", "N150RenderAdapter",
                 "N150TiledRenderer", "N150ScreenDamage"])
    for unit in expected:
        require(members.count(unit + ".o") == 1, f"{name}: missing or duplicate {unit}.o")
    if name == KERNEL:
        require(count == len(expected), f"unexpected kernel objects {members}")
    symbols = run("nm", "-C", "--defined-only", path)
    for fn in (["CopyJob::beginSeries(", "validateRcsRing(", "validateRcsFixedImage(", "validateRcsProofImage(", "validateRcsContext(", "PinnedRcsMemory::arm(",
                "PinnedRcsMemory::stageBound(", "PinnedRcsMemory::armBound(", "PinnedRcsMemory::retireBound(",
                "RcsEngineOwner::start(", "RcsEngineOwner::poll(", "RcsEngineOwner::close(",
                "RcsExeclist::submit(", "RcsExeclist::observe(", "RcsExeclist::detach(",
                "PinnedRcsMemory::readBound(", "NativeRcsGgtt::callbacks(",
                "NativeRcsDma::prepare(", "NativeRcsDma::refreshStatus(", "NativeRcsDma::drop(",
                "FrameRing::stage(", "FrameRing::observe(", "FrameRing::uncertain(",
                "NativeFrameArena::prepare(n150_copy::NativeTranslatedDma&",
                "NativeFrameArena::prepare(n150_copy::FrameDomain const&",
                "NativeFrameArena::stage(", "NativeFrameArena::close(", "NativeVtdImage::prepare(",
                "NativeRcsLaunch::submit(",
                "NativeRcsWindow::callbacks(", "planRcsWindow(",
                "matchesRcsVertices(", "PinnedAddressSpace::create(", "gN150RenderService"] if name == KERNEL else
               ["BitmapDrawingEngine::CopyRect(", "n150_try_offscreen_copy(",
                "n150_try_offscreen_solid_fill(", "TiledRenderer::copy(", "TiledRenderer::batch(", "ScreenDamage::present(", "DesktopQueue::reclaim(", "DesktopQueue::present(",
                "DesktopQueue::presentCompleted(", "DesktopQueue::tryBlt("]):
        require(fn in symbols, f"{name}: missing {fn}")
    (out / (name + ".members")).write_text("\n".join(members) + "\n")
    return count, symbols


def area_imports(symbols):
    # OS.h implements the three information calls as size-bearing macros.
    # A user application linked against the Linux mock must never qualify.
    needed = {"create_area", "clone_area", "set_area_protection", "delete_area",
              "_get_area_info", "create_port", "delete_port", "_get_port_info",
              "_get_port_message_info_etc", "read_port_etc", "write_port_etc"}
    imports = {row[7].partition("@")[0] for line in symbols.splitlines()
               if len(row := line.split()) >= 8 and row[6] == "UND"}
    require(needed <= imports, f"n150-area-check missing imports {sorted(needed - imports)}")


def desktop_producer(listing):
    # Match the complete method header without relying on target typedefs.
    markers = [line for line in listing.splitlines()
               if "<AccelerantHWInterface::TryDesktopBlt(" in line and line.endswith(")>:")]
    require(len(markers) == 1, "missing or ambiguous desktop drawing override")
    method = markers[0] + listing.split(markers[0], 1)[1].split("\n\n", 1)[0]
    # These methods live in a separate translation unit in the native build.
    # Require direct or tail calls, never names in data or branches to offsets.
    for route in ("prepareScroll", "advanceScroll", "tryBlt"):
        target = "<n150_render::DesktopQueue::" + route + "("
        require(any(target in line and any(op in line.split() for op in ("call", "jmp"))
                    and "+0x" not in line.partition(target)[2]
                    for line in method.splitlines()), "missing desktop queue call " + route)
    return method


def desktop_routes(listing):
    # Only direct calls and tail calls inside the queue producer count.
    # An unused batch implementation in the static archive is insufficient.
    name = "<n150_render::DesktopQueue::tryBlt("
    labels = [line for line in listing.splitlines()
              if name in line and line.endswith(")>:")]
    require(len(labels) == 1, "desktop queue method is missing or ambiguous")
    body = labels[0] + listing.split(labels[0], 1)[1].split("\n\n", 1)[0]
    for route in ("batch", "draw", "copy", "fill"):
        callee = "<n150_render::TiledRenderer::" + route + "("
        require(any(callee in line and any(op in line.split() for op in ("call", "jmp"))
                    and "+0x" not in line.partition(callee)[2]
                    for line in body.splitlines()), "missing desktop route " + route)
    return body


def inventory(generated, out):
    release = generated / "objects/haiku/x86_64/release"
    require(release.is_dir(), f"missing release tree {release}")
    outputs = {}
    for name in [KERNEL, DRAWING, *DRIVERS, *APPS]:
        matches = [p for p in release.rglob(name) if p.is_file() and not p.is_symlink()]
        require(len(matches) == 1, f"expected one {name} under {release}, found {matches}")
        outputs[name] = matches[0]
    for path in outputs.values():
        (out / path.relative_to(generated)).parent.mkdir(parents=True, exist_ok=True)
    with (out / "OUTPUTS.sha256").open("x") as hashes:
        for name, path in outputs.items():
            data = path.read_bytes()
            info = run("readelf", "-h", path)
            count = 1
            if name in (KERNEL, DRAWING):
                count, symbols = archive(path, out)
            else:
                symbols = run("readelf", "-Ws", path)
                defined = {fields[7] for line in symbols.splitlines() if len(fields := line.split()) >= 8
                           and fields[4] == "GLOBAL" and fields[6] != "UND"}
                needed = run("readelf", "-d", path)
                if name in DRIVERS:
                    required = {"init_hardware", "init_driver", "uninit_driver", "publish_devices",
                                "find_device", "api_version"}
                    require(required <= defined, f"{name}: missing driver hooks {required - defined}")
                    require(DRIVERS[name] in data, f"wrong driver {name}")
                else:
                    require("main" in defined and "[libroot.so]" in needed, f"wrong application ABI {name}")
                    require(APPS[name] in data, f"missing payload in {name}")
                if name == "n150_render":
                    require(b"generic/n150_offscreen_review/render_service/v3\0" in data,
                            "driver does not reference the owner-lifetime interface")
                    require(b"generic/n150_offscreen_review/vcs_avc_idr/v1\0" in data,
                            "driver does not reference the private AVC IDR interface")
                if name == "n150-area-check":
                    area_imports(symbols)
                if name == "n150-render-client":
                    require(b"--batch" in data and b"render_batch=PASS" in data,
                            "missing batch self-test")
                    require(b"--desktop-window" in data and b"render_window=READY" in data,
                            "missing bounded client handoff")
                if name == "n150-surface-check":
                    require(b"CPU RCS readback, dual rotation and nested producer checks passed" in data,
                            "missing updated isolated surface checks")
                    listing = run("objdump", "-dC", path)
                    for callee in ("n150_copy::checkRcsProof(", "n150_render::DesktopQueue::present("):
                        require(any("call" in line and "<"+callee in line for line in listing.splitlines()),
                                "missing isolated call " + callee)
                if name == "app_server":
                    require(b"app_server TL16 batches=120" in data
                            and b"app_server TL16 queue_total" in data,
                            "missing compositor wait timing or cumulative desktop counters")
                    listing = run("objdump", "-dC", path)
                    marker = "<AccelerantHWInterface::_CopyBackToFront(BRegion&)>:"
                    require(listing.count(marker) == 1, "missing accelerated desktop consumer")
                    body = listing.split(marker)[1].split("\n\n", 1)[0]
                    require(any("call" in line and "<n150_render::DesktopQueue::presentCompleted("
                                in line for line in body.splitlines()), "missing desktop queue call")
                    require("<HWInterface::_CopyBackToFront(" in body, "missing desktop CPU fallback")
                    (out / "desktop-call.txt").write_text(marker + body + "\n")
                    (out / "desktop-drawing.txt").write_text(desktop_producer(listing) + "\n")
                    (out / "desktop-routes.txt").write_text(desktop_routes(listing) + "\n")
                (out / (name + ".dynamic")).write_text(needed)
            require(info.count("ELF64") == count and info.count("X86-64") == count,
                    f"wrong ELF architecture in {name}")
            (out / (name + ".headers")).write_text(info)
            (out / (name + ".symbols")).write_text(symbols)
            # Preserve the exact bytes that passed validation, independently of
            # the lifetime of the runner's disposable source checkout.
            with (out / path.relative_to(generated)).open("xb") as target:
                target.write(data)
            hashes.write(f"{hashlib.sha256(data).hexdigest()}  {path.relative_to(generated)}\n")
            print(f"Verified {name} ({len(data)} bytes)")


if __name__ == "__main__":
    inventory(Path(sys.argv[1]), Path(sys.argv[2]))
