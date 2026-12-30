#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the alternate GPU-ordered GL queue. Does not report frame completion."""
from pathlib import Path
import sys


def replace(text, old, new):
    if text.count(old)!=1:
        raise ValueError('client drift at '+old[:60])
    return text.replace(old, new)


src = Path(sys.argv[1])
# Use a private header for the reference program, never stage it as
# RcsGlExchange.h in an OS image. The PBO is overwritten only on the
# reader's own ordered GL stream. There is deliberately no CPU map.
header = (src/'RcsGlExchange.h').read_text()
start = header.index('const auto result=glClientWaitSync(fConsumed,0,0);')
end = header.index('glDeleteSync(fProduced);',start)
header = header[:start]+'''glWaitSync(fConsumed,0,GL_TIMEOUT_IGNORED);
		if (glGetError()!=GL_NO_ERROR) return lost();
		'''+header[end:]
Path('SeriesExchange.h').write_text(header)
text = replace(Path('series-source.cpp').read_text(), '#include "RcsGlExchange.h"',
               '#include "SeriesExchange.h"')
a = text.index('const auto arrived=glClientWaitSync(ready,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);')
b = text.index('glDeleteSync(ready);',a)
text = text[:a]+'glFlush();\n    '+text[b:]
text = replace(text, 'SERIES_SOURCE workload=%s first=%u frames=5 wait=shim',
               'SERVER_SOURCE workload=%s first=%u enqueued=5 wait=server')
if text.count('SERIES_FRAME seq=')!=2:
    raise ValueError('expected two submit loops')
text = text.replace('SERIES_FRAME seq=', 'SERVER_ENQUEUED seq=')

# The original five-frame program is still generated and run separately.
# Keep the loops, graphics operations and resize conditions from the client.
if sys.argv[2:]:
    if sys.argv[2:] != ['--sixteen'] or text.count('if(seq==first+4) return true;') != 2 or (
            text.count('for (unsigned seq=first;seq<first+16;++seq)') != 2):
        raise ValueError('server loop drift')
    text = text.replace('if(seq==first+4) return true;', 'if(seq==first+15) return true;')
    text = replace(text, 'enqueued=5 wait=server', 'enqueued=16 wait=server')
    marker = r'"SERVER_ENQUEUED seq=%u GPU=NOT_RUN\n",seq'
    dims = r'"SERVER_ENQUEUED seq=%u width=%d height=%d GPU=NOT_RUN\n",seq,'
    for pair in ('128, 128', 'width, height'):
        start = text.index('submitReader(exchange, t, '+pair+');')
        at = text.index(marker, start)
        text = text[:at]+dims+pair+text[at+len(marker):]
    # Fresh texture storage on the writer. Keep the existing shared
    # target, producer and consumer syncs, readers and PBO untouched.
    upload = 'glActiveTexture(GL_TEXTURE0+layer);'
    a = text.index('const auto upload=[&](unsigned layer,auto& pixels)')
    b = text.index('upload(0,bg);', a)
    text = text[:a] + replace(text[a:b], upload, """glActiveTexture(GL_TEXTURE0+layer);
            if (seq!=first && std::getenv("N150_RENEW_UPLOADS")) {
                GLuint replacement=0;
                glGenTextures(1,&replacement);
                check(replacement && replacement!=layers[layer],"replacement texture");
                glBindTexture(GL_TEXTURE_2D,replacement);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
                glDeleteTextures(1,&layers[layer]);
                layers[layer]=replacement;
            }""") + text[b:]
Path('server-source.cpp').write_text(text)
