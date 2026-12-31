#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise actual staged private-player terminal handlers with host endpoints.
Usage: python3 check-terminal-lifecycle.py STAGED_PRIVATE_SOURCE
Uses real extracted methods; Media Roster, looper and track objects are models.
"""
from pathlib import Path
import subprocess as sp
import tempfile
import sys

app = Path(sys.argv[1]) / 'src/apps/mediaplayer'
node = (app/'media_node_framework/NodeManager.cpp').read_text()
prod = (app/'media_node_framework/video/VideoProducer.cpp').read_text()
ctrl = (app/'Controller.cpp').read_text()
head = (app/'media_node_framework/video/VideoProducer.h').read_text()

def method(s, name):
    start = s.index(name)
    return s[start:s.index('\n}\n', start)+2]+'\n'

# Keep the real producer's selected-error body, final path, atomic getter,
# and START/STOP handlers rather than copying the proposed logic into tests.
branch = prod[prod.index('if (err == n150_direct::streamFailure) {'):prod.index('// Only if everything went fine', prod.index('if (err == n150_direct::streamFailure) {'))]
tail = prod[prod.index('// A private terminal stream must not be reported'):]
assert tail.rstrip().endswith('return result;\n}')
assert 'if (!fManager->OwnsVideoProducer(this))' in prod
assert 'fManager->RetireVideoProducer(this)' in tail
getter = head[head.index('PrivateFailure() const'):head.index('SynchronizePrivateFailure();')].split('\n\t\t\tstatus_t')[0]
producer = '\n'.join(method(prod, m) for m in ['void\nVideoProducer::_HandleStart(', 'void\nVideoProducer::_HandleStop(', 'status_t\nVideoProducer::SynchronizePrivateFailure('])
manager = '\n'.join(method(node, m) for m in ['status_t\nNodeManager::InitCheck(', 'status_t\nNodeManager::PrivateVideoFailure(', 'void\nNodeManager::RetireVideoProducer(', 'void\nNodeManager::MessageReceived(', 'status_t\nNodeManager::StopFailedPlayback(', 'void\nNodeManager::VideoStreamFailed(', 'status_t\nNodeManager::_TearDownNodes(', 'void\nNodeManager::_StopNodes('])
controller = '\n'.join(method(ctrl, m) for m in ['status_t\nController::SetTo(', 'void\nController::VideoStreamFailed(', 'void\nController::Stop(', 'void\nController::Play(', 'void\nController::NotifyStopFrameReached('])
# Timer creation/removal ordering is part of the production lifecycle.
assert 'BMessageRunner(BMessenger(this),\n\t\t&poll, 100000)' in node
assert node.index('delete fVideoFailurePoll;',node.index('NodeManager::_TearDownNodes()')) < node.index('fVideoProducer->Release();',node.index('NodeManager::_TearDownNodes()'))
fixture = Path(__file__).with_name('terminal-lifecycle.cpp').read_text()
with tempfile.TemporaryDirectory() as d:
    w = Path(d)
    (w/'N150DirectSlot.h').write_bytes((app/'media_node_framework/video/N150DirectSlot.h').read_bytes())
    for name,value in [('getter',getter),('branch',branch),('tail',tail),('producer',producer),('manager',manager),('controller',controller)]:
        (w/(name+'.inc')).write_text(value)
    (w/'probe.cpp').write_text(fixture)
    sp.run(['g++','-std=c++17','-O2','-Wall','-Wextra','-Werror','-Wno-multichar','-Wno-unused-parameter','-fsanitize=undefined','-fno-sanitize-recover=all','-I'+d,str(w/'probe.cpp'),'-o',str(w/'probe')],check=True)
    sp.run([w/'probe'],check=True)
