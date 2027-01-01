#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the private playback clock and interval selectors, with fixture states."""
from pathlib import Path
import sys

app = Path(sys.argv[1]) / 'src/apps/mediaplayer'
nodes = app / 'media_node_framework'
header = (nodes/'PlaybackManager.h').read_text()
manager = (nodes/'PlaybackManager.cpp').read_text()
proxy = (app/'supplier/ProxyAudioSupplier.cpp').read_text()
audio = (nodes/'audio/AudioProducer.cpp').read_text()
video = (nodes/'video/VideoProducer.cpp').read_text()


def section(text, start, stop):
    where = text.index(start)
    return text[where:text.index(stop, where+len(start))]


# The pinned GUI does not expose a continuous speed control. Exercise
# its actual forward/paused/reverse states, not the disabled speed branch.
assert '#define SUPPORT_SPEED_CHANGES 0' in manager
track = (app/'supplier/MediaTrackAudioSupplier.cpp').read_text()
pieces = {
    'tail': section(track, '// Fill the frames after the end of the track', 'TRACE("  after eliminating'),
    'modes': section(header, 'enum {\n\tMODE_PLAYING_FORWARD', 'enum {\n\tMSG_PLAYBACK_'),
    'clock': section(header, '// playing frame/time/interval info', '// conversion: (performance)')
             + section(header, '// conversion: Playist frame', '// to be called')
             + section(header, 'int32\t\t\t\t_IndexForFrame', 'static\tint64\t\t\t\t_NextFrameInRange'),
    'methods': section(manager, '#define SUPPORT_SPEED_CHANGES 0', '#if SUPPORT_SPEED_CHANGES')
             + section(manager, 'int64\nPlaybackManager::PlaylistFrameAtFrame(',
                       'void\nPlaybackManager::SetCurrentAudioTime(')
             + section(manager, 'int32\nPlaybackManager::_IndexForFrame(',
                       'int64\nPlaybackManager::_PlayingStartFrameFor(')
             + section(manager, 'int64\nPlaybackManager::_FrameForRangeFrame(',
                       '/*!\tGiven an arbitrary Playlist frame'),
    'proxy': section(proxy, 'struct PlayingInterval {', 'ProxyAudioSupplier::ProxyAudioSupplier(')
             + section(proxy, 'status_t\nProxyAudioSupplier::GetFrames(', 'void\nProxyAudioSupplier::SetFormat(')
             + section(proxy, 'int64\nProxyAudioSupplier::_AudioFrameForTime(',
                       'int64\nProxyAudioSupplier::_VideoFrameForTime(')
             + proxy[proxy.index('void\nProxyAudioSupplier::_ReadSilence('):],
    'audio': section(audio, 'bigtime_t startTime = bigtime_t(double(fFramesSent)', 'if (fSupplier == NULL'),
    'silence': section(audio, 'if (fSupplier == NULL || fSupplier->InitCheck() != B_OK\n\t\t|| fSupplier->GetFrames(', 'duration = endTime - startTime;'),
    'video': section(video, 'performanceTime = fManager->TimeForFrame(fFrame);', 'BTimeSource* clock')
             + section(video, 'bool newPlayingState;', 'if (newPlayingState && fTiming.IsSet())'),
}
source = Path(__file__).with_suffix('.cpp.in').read_text()
for name, text in pieces.items():
    marker = '// @' + name + '@'
    assert source.count(marker) == 1
    source = source.replace(marker, text)
Path(sys.argv[2]).write_text(source)
