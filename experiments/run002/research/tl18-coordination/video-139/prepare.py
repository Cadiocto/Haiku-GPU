#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a self-contained Live decode corpus with the runner's ffmpeg/ffprobe."""
import argparse
from decimal import Decimal
import hashlib
import io
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import zipfile

WIDTH, HEIGHT, COUNT = 256, 144, 8
CASES = (
    ("h264-ip", "h264", "High", 8),
    ("hevc-main", "hevc", "Main", 8),
    ("hevc-main10", "hevc", "Main 10", 10),
    ("vp9-8", "vp9", "Profile 0", 8),
    ("vp9-10", "vp9", "Profile 2", 10),
    ("av1-8", "av1", "Main", 8),
    ("av1-10", "av1", "Main", 10),
)
ENCODERS = {
    "h264": ["libx264", "-profile:v", "high", "-x264-params",
             "ref=1:weightp=2:bframes=0:slices=2:cabac=1:keyint=19:scenecut=0"],
    "hevc": ["libx265", "-x265-params",
             "log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:"
             "bframes=0:scenecut=0:open-gop=0:keyint=19"],
    "vp9": ["libvpx-vp9", "-deadline", "realtime", "-speed", "8",
            "-lag-in-frames", "0", "-auto-alt-ref", "0"],
    "av1": ["libaom-av1", "-cpu-used", "8", "-tiles", "1x1",
            "-lag-in-frames", "0", "-auto-alt-ref", "0"],
}
FF = ["ffmpeg", "-nostdin", "-loglevel", "error", "-xerror", "-y", "-threads", "1",
      "-filter_threads", "1"]


def require(condition, detail):
    if not condition:
        raise ValueError(detail)


def frame_pixels(path, depth):
    return subprocess.check_output(FF + ["-i", path, "-fps_mode", "passthrough",
                                         "-pix_fmt", "nv12" if depth == 8 else "p010le",
                                         "-threads", "1", "-f", "rawvideo", "-"])


def append_repeat(codec, depth, source, target):
    # Same presentation-only packet as tests/run002-tile-program/show-existing.py.
    # Trace the encoder rather than assuming a particular reference-slot policy.
    ivf = source.with_suffix(".ivf")
    trace = subprocess.run(FF + ["-loglevel", "info", "-i", source, "-c", "copy", "-bsf:v",
                                 "trace_headers", "-f", "ivf", ivf], check=True,
                           stderr=subprocess.PIPE, text=True).stderr
    masks = re.findall(r"\brefresh_frame_flags\s+[01]+ = (\d+)", trace)
    require(len(masks) == COUNT - 1, (codec, masks))
    slots = [1] * 8
    for frame, mask in enumerate(map(int, masks), 2):
        require(mask <= 255, mask)
        for i in range(8):
            if mask & (1 << i):
                slots[i] = frame
    previous = max(x for x in slots if x < COUNT)
    slot = slots.index(previous)
    if codec == "vp9":
        packet = bytes([(0x88 if depth == 8 else 0x98) | slot])
    else:
        require(not re.search(r"(?:decoder_model_info_present_flag|frame_id_numbers_present_flag|"
                              r"reduced_still_picture_header)\s+1 = 1", trace), "AV1 extra syntax")
        packet = bytes([0x12, 0, 0x1a, 1, 0x88 | (slot << 4)])
    data = bytearray(ivf.read_bytes())
    require(data[:4] == b"DKIF" and data[8:12] == (b"VP90" if codec == "vp9" else b"AV01"),
            "IVF header")
    pos, pts = 32, []
    while pos < len(data):
        size, stamp = struct.unpack_from("<IQ", data, pos)
        require(size and (not pts or stamp > pts[-1]), "IVF packet")
        pos += size + 12
        pts.append(stamp)
    require(pos == len(data) and len(pts) == COUNT and pts[0] == 0, pts)
    struct.pack_into("<I", data, 24, COUNT + 1)
    data += struct.pack("<IQ", len(packet), pts[-1] + pts[1]) + packet
    ivf.write_bytes(data)
    subprocess.run(FF + ["-i", ivf, "-c", "copy", "-fflags", "+bitexact", target], check=True)
    return previous


def unpack(dump):
    # Ignore the printable column, including colons and whitespace inside it.
    return b"".join(bytes.fromhex(row.split(": ", 1)[1][:39])
                    for row in dump.splitlines() if row.strip())


def build(out, scratch, name, codec, profile, depth):
    fmt = "yuv420p" if depth == 8 else "yuv420p10le"
    path = out / (name + ".mkv")
    tiled = codec in ("vp9", "av1")
    source = scratch / "source.mkv" if tiled else path
    subprocess.run(FF + ["-f", "lavfi", "-i", f"testsrc2=size={WIDTH}x{HEIGHT}:rate=30,format={fmt}",
                          "-frames:v", str(COUNT), "-c:v", *ENCODERS[codec], "-threads", "1",
                          "-pix_fmt", fmt, "-color_range", "tv", "-colorspace", "bt709",
                          "-color_primaries", "bt709", "-color_trc", "bt709", "-fflags", "+bitexact",
                          source], check=True)
    n = WIDTH * HEIGHT * 3 // (1 if depth == 10 else 2)
    original = frame_pixels(source, depth)
    require(len(original) == COUNT * n and
            len({original[i:i+n] for i in range(0, len(original), n)}) == COUNT, name)
    repeat = append_repeat(codec, depth, source, path) if tiled else 0
    count = COUNT + bool(repeat)
    pixels = frame_pixels(path, depth) if repeat else original
    if repeat:
        require(pixels == original + original[(repeat-1)*n:repeat*n], (name, repeat))

    # Matroska packets are contiguous in these short, video-only, non-laced
    # files. Store a validated byte index so Direct needs no new libavformat.
    desc = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-show_data", "-show_entries",
        "stream=codec_name,profile,width,height,pix_fmt,extradata,extradata_size:"
        "packet=flags,pts_time,dts_time,pos,size,data", "-of", "json", path]))
    stream, = desc["streams"]
    require([stream[k] for k in ("codec_name", "profile", "width", "height", "pix_fmt")]
            == [codec, profile, WIDTH, HEIGHT, fmt], (name, stream))
    extra = unpack(stream.get("extradata", ""))
    require(len(extra) == stream.get("extradata_size", 0) <= 65536, name)
    packets = desc["packets"]
    require(len(packets) == count, name)
    if not tiled:
        frames = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-show_entries", "frame=pict_type", "-of", "json", path]))
        require([f["pict_type"] for f in frames["frames"]] == ["I"] + ["P"]*(COUNT-1), name)
    file = path.read_bytes()
    require(len(file) <= 262144, name)
    metadata = bytearray(struct.pack("<4s7I", b"NVP1", list(ENCODERS).index(codec) + 1, depth,
                                     WIDTH, HEIGHT, count, repeat, len(extra)))
    end = 0
    for i, p in enumerate(packets):
        data = unpack(p["data"])
        pos = int(p["pos"])
        offset = file.find(data, pos)
        pts = int(Decimal(p["pts_time"]) * 1000000)
        require(0 < len(data) == int(p["size"]) <= 65536 and end <= pos <= offset <= pos + 16
                and ("K" in p["flags"]) == (i == 0) and p["pts_time"] == p["dts_time"]
                and abs(30*pts-i*1000000) <= 30000, (name, i, pos, offset, pts, p["flags"]))
        end = offset + len(data)
        metadata += struct.pack("<3I", offset, len(data), pts)
    path.with_suffix(".nvp").write_bytes(metadata + extra + pixels)
    print(f"{name} {profile} {fmt} frames={count} repeat={repeat} bytes={len(file)}")


def names(group):
    return [case[0] + ext for case in group for ext in (".mkv", ".nvp")]


def archive(out, group):
    # Fixed ZIP metadata so the same ffmpeg, encoders and zlib yield identical bytes.
    data = io.BytesIO()
    with zipfile.ZipFile(data, "w") as z:
        for name in names(group):
            z.writestr(zipfile.ZipInfo(name), (out/name).read_bytes(), zipfile.ZIP_DEFLATED,
                       compresslevel=9)
    return data.getvalue()


def extract(out, path, group):
    with zipfile.ZipFile(path) as z:
        require(z.namelist() == names(group), path)
        for info in z.infolist():
            require(0 < info.file_size < 1048576, info.filename)
            (out/info.filename).write_bytes(z.read(info))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--generate", action="store_true", help="use host ffmpeg/ffprobe")
    parser.add_argument("--archives", type=Path, help="write new archives here with --generate")
    args = parser.parse_args()
    require(args.generate or not args.archives, "use --archives with --generate")
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    require(not any(out.iterdir()), "expected an empty video staging directory")
    here = Path(__file__).resolve().parent
    if args.generate:
        with tempfile.TemporaryDirectory() as tmp:
            for case in CASES:
                build(out, Path(tmp), *case)
    for index, group in enumerate((CASES[:4], CASES[4:]), 1):
        name = f"clips-{index}.zip"
        if args.archives:
            args.archives.mkdir(parents=True, exist_ok=True)
            data = archive(out, group)
            require(len(data) < 830000, name)
            with (args.archives/name).open("xb") as f:
                f.write(data)
        elif not args.generate:
            extract(out, here/name, group)
    hashes = "".join(f"{hashlib.sha256((out/path).read_bytes()).hexdigest()}  {path}\n"
                     for path in sorted(names(CASES)))
    if args.archives:
        with (args.archives/"clips.sha256").open("x", encoding="ascii") as f:
            f.write(hashes)
    elif not args.generate:
        require(hashes == (here/"clips.sha256").read_text(encoding="ascii"), "clip SHA256 mismatch")
    shutil.copyfile(here/"run.sh", out/"run.sh")
    (out/"run.sh").chmod(0o755)
    (out/"SHA256SUMS").write_text(hashes + hashlib.sha256((out/"run.sh").read_bytes()).hexdigest()
                                 + "  run.sh\n", encoding="ascii")
    size = sum(path.stat().st_size for path in out.iterdir())
    require(size < 8 * 1024**2, size)
    print(f"N150_VIDEO_CORPUS bytes={size} clips={len(CASES)} source=CPU GPU=NOT_RUN")


if __name__ == "__main__":
    main()
