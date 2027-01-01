#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Patch only the disposable Jam overlay used by build-direct.sh."""
from pathlib import Path
import sys
import subprocess

HERE = Path(__file__).resolve().parents[2] / "integration"
APP = "src/apps/mediaplayer/"
KIT = "src/kits/media/"
PIN = {
    APP+"MainApp.cpp": "127c9f68bbdac3e8bb16b43d9c601e689bcf879564e9a37e8f513aabc1d2334a",
    APP+"MediaPlayer.rdef": "9b237dbab893b3f7571c3ff657e125102f465bc2a3448bf5e83abef4becb97eb",
    APP+"settings/Settings.h": "924e42ec0b1e76eea0990802bf2aaaa65f40688af75190791b1310e21993bfc4",
    KIT+"MediaRoster.cpp": "cd293c1ec8925360461e40610469c0c3e5e1046a77e0c667b2b9db9c46b6c98e",
    APP+"supplier/MediaFileTrackSupplier.cpp": "101c037124f21e8854cbac38a3ccc86164e155f58949ebe5419ce0762a3f3209",
    APP+"supplier/MediaTrackVideoSupplier.cpp": "5e5146def2893328ff42b23b9e61a718256447adef435abb7081a4cc2f4fa4f5",
    KIT+"PluginManager.cpp": "a2e82e01ee4c897dde07ef76ac424f62442c140768babdafc65ce2ff606d6a4c",
    APP+"Controller.cpp": "0180f2acf61425a7d4e1c58d24722361b1e00aab17e56f3a2584d2d84cbf5fde",
    APP+"media_node_framework/NodeManager.cpp": "82bda1b62c8f69adad0966324cf480ef766710abda0a5fa166db3b8c6a30f478",
    APP+"media_node_framework/NodeManager.h": "9f1b8f51507d55523b96499458f39704e6fce38ab257e441b983b8dc0da460d7",
    APP+"media_node_framework/PlaybackManager.cpp": "459b146c04488c26662af3354fd8e90c8c357dc2a669139984dd10ae82deac5e",
    APP+"media_node_framework/PlaybackManager.h": "91213a7b2d3976ec429d38a7ab82d958bcbd609e898bc1a291adc6a089d2b337",
    APP+"media_node_framework/audio/AudioFormatConverter.cpp": "00f670bb0b089c128bebbc16822d215bdc09fb2de965cf1918b28afb7b2a119d",
    APP+"media_node_framework/audio/SampleBuffer.h": "e430d32cc4261b07b1bc1861d94e2ce5e39ec39cfe039e8ad9094d76181d4baa",
    APP+"media_node_framework/audio/AudioResampler.h": "b16abee8129da16dd10f7aca12c882575cadce55d9a2aaf1ceea392b6cd64869",
    APP+"media_node_framework/audio/AudioResampler.cpp": "25d363801cbb4d03919650740e5bb7b2788a1d7615a84db263ccc4aa8f0582c5",
    APP+"media_node_framework/audio/AudioVolumeConverter.cpp": "38111756d52b83745edcc7e3b04c1235cc4b2697ad8b09d55f22bb6d256d0998",
    APP+"media_node_framework/audio/AudioProducer.cpp": "381185444a155465e56ca395f4dff8150e106f4c30e569677fb1648048e44fcf",
    APP+"media_node_framework/audio/AudioProducer.h": "6fa8a3fa9a5437085576f203a793efc9773a857a766ed0378e480d390ad2c964",
    APP+"media_node_framework/video/VideoConsumer.cpp": "ccd2544401902213cfa163742544b9318c936c0809902ec6611a5e54f192b40e",
    APP+"media_node_framework/video/VideoConsumer.h": "94d30605c2d70c916e75fe0c5eebec9c1edf7a5d61e7f47bb52bb627359ae154",
    APP+"media_node_framework/video/VideoProducer.cpp": "59a7ad740b98f06c70ca02cb299f5413e55a9be224a243172021ec5f293560f1",
    APP+"media_node_framework/video/VideoProducer.h": "1d57ca51bb31ac4e32b463148ccd8beceac4282be08f71ac04b67769a728a461",
    APP+"playlist/PlaylistItem.h": "97c87a9fd57dca950d1adf8f5de1d7f48d2b1c9e51f9a8738dafde13b3e42119",
    APP+"supplier/AudioTrackSupplier.h": "0606e14d9d3c03e05ef6d7f1316990a8e4e597bb9c8b315aead5f121d1bad4a6",
    APP+"supplier/MediaTrackAudioSupplier.cpp": "32a0630ce26a78cbbf0cf4dde544b362b57b551d0ecced90482fcd42873c9347",
    APP+"supplier/MediaTrackAudioSupplier.h": "91647381b26476ec162196de8e7b13125169419b8cff436cb0c5998334cc78e4",
    APP+"supplier/ProxyAudioSupplier.cpp": "14202ac06462faf60acec4dd5aba1fcafa4db6b0ae678625ce3a4d52d70cac46",
    KIT+"Jamfile": "04d6fb6d2c45451414a8d4b5f572745e8c2754de58253c27d8ae570aac501f20",
}
START = r'''	if (argc >= 2 && argv != NULL && argv[1] != NULL
		&& strcmp(argv[1], "--verify-private-loader") == 0)
		return argc == 2 ? n150CheckPlayer() : 2;

	// Require the app-local Media Kit before enabling the private add-on.
	typedef const char* (*DirectPath)();
	DirectPath directPath = reinterpret_cast<DirectPath>(
		dlsym(RTLD_DEFAULT, "n150_direct_plugin_path_v1"));
	if (directPath == NULL || strcmp(directPath(),
			"/boot/system/data/n150-direct/ffmpeg") != 0) {
		fprintf(stderr, "N150Player: private Media Kit missing\n");
		return 1;
	}
	if (argc >= 2 && argv != NULL && argv[1] != NULL
		&& strcmp(argv[1], "--suite-window") == 0)
		return argc == 3 ? n150_player::run(argv[2]) : 2;
	if (argc >= 2 && argv != NULL && argv[1] != NULL
		&& strcmp(argv[1], "--suite-av") == 0)
		return argc == 2 ? n150_av::run() : 1;
	if (argc >= 2 && argv != NULL && argv[1] != NULL) {
		if (strcmp(argv[1], "--suite-av24") == 0)
			return argc == 2 ? n150_av::run(24) : 1;
		if (strcmp(argv[1], "--suite-av30") == 0)
			return argc == 2 ? n150_av::run(30) : 1;
		if (strcmp(argv[1], "--capture-av60-vld") == 0)
			return argc == 2 ? n150_av::run(60, true) : 1;
		if (strcmp(argv[1], "--suite-av60") == 0)
			return argc == 2 ? n150_av::run(60) : 1;
	}
	if (getenv("RENKU_N150_PRIVATE_VA") == NULL
		&& setenv("RENKU_N150_PRIVATE_VA", "auto-direct", 1) != 0)
		return 1;

'''


def stage(root):
    import hashlib
    src = {}
    for name, digest in PIN.items():
        path = root / name
        if path.is_symlink() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError("unexpected staged blob " + name)
        src[name] = path.read_text()
    if not (root/"src/apps/n150-va-direct/integration/NativeDirectWorker.cpp").is_file():
        raise ValueError("stage the isolated window worker first")
    header = root / KIT / "N150PrivatePlugin.h"
    check = root / APP / "N150PlayerCheck.h"
    window = root / APP / "N150PlayerWindow.h"
    scene = root / APP / "N150DesktopRun.h"
    action = root / APP / "N150AVPlayback.h"
    stats = root / APP / "N150AVStats.h"
    minute = root / APP / "N150AVMinute.h"
    trace = root / APP / "media_node_framework/N150PlaybackTrace.h"
    if any(p.is_symlink() or p.exists() for p in (header, check, window, scene, trace, action, stats, minute)):
        raise ValueError("overlay exists")
    def patch(name, before, after):
        if src[name].count(before) != 1:
            raise ValueError((name, before))
        src[name] = src[name].replace(before, after)
    for name in (APP+"MainApp.cpp", APP+"MediaPlayer.rdef"):
        patch(name, "application/x-vnd.Haiku-MediaPlayer", "application/x-vnd.RenkuOS-N150Player")
    app = APP+"MainApp.cpp"
    patch(app, '#include "EventQueue.h"', '#include "EventQueue.h"\n#include "N150PlayerCheck.h"\n#include "N150PlayerWindow.h"\n#include "N150AVPlayback.h"')
    patch(app, "int\nmain()", "int\nmain(int argc, char** argv)")
    patch(app, "MediaPlayer Current Playlist", "N150Player Current Playlist")
    patch(app, "\t_InstallPlaylistMimeType();", "")
    patch(app, "\tEventQueue::CreateDefault();", START+"\tEventQueue::CreateDefault();")
    patch(APP+"settings/Settings.h", 'SETTINGS_FILENAME "MediaPlayer"', 'SETTINGS_FILENAME "N150Player"')
    resource = APP+"MediaPlayer.rdef"
    begin, end = (src[resource].index("resource "+key) for key in ("file_types", "vector_icon"))
    patch(resource, src[resource][begin:end], "")
    patch(resource, "x-vnd.Haiku-MediaPlayer:System name:MediaPlayer",
          "x-vnd.RenkuOS-N150Player:System name:N150Player")
    patch(resource, 'short_info = "MediaPlayer"', 'short_info = "N150Player"')
    manager = KIT+"PluginManager.cpp"
    patch(manager, '#include <image.h>', '#include <image.h>\n#include <Entry.h>\n#include "N150PrivatePlugin.h"')
    patch(manager, 'id = load_add_on(p.Path());', 'id = n150LoadRegisteredPlugin(ref, p.Path());')
    # Hash-locked zero-context patch on the already staged private GUI.
    # This leaves the stock player and the fixed suite-window flow alone.
    apply = ["git", "-C", str(root.resolve()), "apply", "--unidiff-zero",
             "--whitespace=error-all", str(HERE/"private-playback.patch")]
    subprocess.run(apply + ["--check"], check=True)
    for name, body in src.items():
        if name != KIT+"Jamfile":
            (root/name).write_text(body)
    for item in (header, check, window, trace, action, stats, minute):
        item.write_bytes((HERE/item.name).read_bytes())
    scene.write_bytes((HERE.parent/"app_server"/scene.name).read_bytes())
    subprocess.run(apply, check=True)
    routes = apply[:-1]+[str(HERE/"private-routes.patch")]
    subprocess.run(routes+["--check"], check=True)
    subprocess.run(routes, check=True)
    audio = apply[:-1]+[str(HERE/"private-audio.patch")]
    subprocess.run(audio+["--check"], check=True)
    subprocess.run(audio, check=True)
    # Verify the exact post-route source before the terminal lifecycle patch.
    terminal_pin = {
        APP+"Controller.cpp": "0ae3e35fb4ecb92b0231d42e27210cb98f14a81f529c690396da1a9485de0162",
        APP+"Controller.h": "5ffc55494bef4437c9aacb2d8634388c4c4d7e857ce2343f91b2557be047e000",
        APP+"media_node_framework/NodeManager.cpp": "2df4fb429e13c88e19ab8aa5dc10b9fc4e8b417fb66b51490cd16af79b48a4f0",
        APP+"media_node_framework/NodeManager.h": "9c2433fed2e41e27247d880f106157d32c0fcaff52a63dd3f87c6f1e7dcd3ae9",
        APP+"media_node_framework/video/VideoProducer.cpp": "4fe6cad4622138abd680224342989a99340f14dd0b7979cf69f70988c12a5429",
        APP+"media_node_framework/video/VideoProducer.h": "af4d0102e68aeb517fd297cffb8ddd2982491aeef40ffc8cbdaacd4d1cc8fcd1",
    }
    for name, digest in terminal_pin.items():
        path = root / name
        if path.is_symlink() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError("unexpected terminal lifecycle blob " + name)
    terminal = apply[:-1]+[str(HERE/"private-terminal.patch")]
    subprocess.run(terminal+["--check"], check=True)
    subprocess.run(terminal, check=True)
    # Interval fixes apply to the exact post-playback sources.
    interval_pin = {
        APP+"media_node_framework/PlaybackManager.cpp": "ef4cde077f27b644adc0ca9e5ce5c58923e35600c5f1fe99004e12b2cc98936c",
        APP+"supplier/ProxyAudioSupplier.cpp": "5d5ce46b44433c5ae72751557d33b28a2a9aaf1c679d376c8ae542a1be05f379",
        APP+"media_node_framework/audio/AudioProducer.cpp": "2da13ed37c677290b4464a9dd6636e98b22dc3b1f27b0f50d3ab9c4bd1aaac6d",
    }
    for name, digest in interval_pin.items():
        path = root / name
        if path.is_symlink() or hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError("unexpected A/V interval blob " + name)
    interval = apply[:-1]+[str(HERE/"private-interval.patch")]
    subprocess.run(interval+["--check"], check=True)
    subprocess.run(interval, check=True)
    print("DIRECT_APP_STAGING=PASS PRIVATE_KIT=1 SYSTEM_HANDLERS=0")


if __name__ == "__main__":
    stage(Path(sys.argv[1]))
