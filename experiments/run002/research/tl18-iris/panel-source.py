#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Enqueue the client's texture and panel workloads on the CPU-only Mesa shim."""
from pathlib import Path
import sys


def between(text, begin, end):
    if text.count(begin) != 1:
        raise ValueError('client drift at '+begin)
    start = text.index(begin)
    return text[start:text.index(end, start)]


def generate(server, client):
    # The independent five-frame client-wait experiment stays mandatory.
    # This experiment orders via the alternate server wait header only.
    if server.count('#include "SeriesExchange.h"') != 1:
        raise ValueError('missing server waits')
    prefix = server[:server.index('static bool capture(')]
    submit = between(server, 'static bool capture(', '                if(seq==first+15)')
    cleanup = between(client, '\tcheck(adapter(software),"lost texture writer");',
                      '\n}\n\n// Run the actual desktop shader')
    panel = between(client, 'void panelFrames(', '\nbool cycle(')
    setup = between(panel, '\tconstexpr int width=1200,height=1920,bytes=', '\t\tRcsReceipt before')
    draw = between(panel, '\t\tglDrawArrays(GL_TRIANGLES,0,3);', '\t\treadFrame(image,')
    finish = between(panel, '\tstd::free(bg);', '\tif (query) check(hardware.end()')
    tail = between(server, '#ifdef __HAIKU__\n#error Linux CPU test driver only', '    const bool layers=!std::strcmp')
    if 'submitReader(exchange, t, 128, 128);' not in submit or 'glReadPixels(' not in prefix:
        raise ValueError('missing reader')
    # The only omitted operations are hardware receipt queries, CPU waits,
    # CPU maps, pixel comparison and reporting. No completion is injected.
    src = prefix + submit + r"""
            } else return false;
        }
""" + cleanup + r"""
        std::fprintf(stderr,"PANEL_BEGIN first=%u GPU=NOT_RUN\n",first);
        {
""" + setup + draw + r"""
        submitReader(image,t,width,height);
        use(writer);
        check(image.reclaim(t),"panel consumer fence");
        std::fprintf(stderr,"PANEL_ENQUEUED first=%u bits=%d width=%d height=%d GPU=NOT_RUN\n",
            first,ten?10:8,width,height);
    }
""" + finish + r"""
        }
        check(glGetError()==GL_NO_ERROR,"panel GL");
        close();
        std::fprintf(stderr,"PANEL_CLOSE first=%u GPU=NOT_RUN\n",first);
        return true;
    }
    return false;
}
}
}
""" + tail + r"""
    if (std::strcmp(argv[1],"panel") || !std::getenv("N150_PANEL_METADATA")
            || !std::getenv("N150_RENEW_UPLOADS") || !std::getenv("N150_CAPTURE_READER")
            || !std::getenv("N150_CAPTURE_CONTEXTS") || !std::getenv("N150_SERVER16")
            || std::getenv("N150_CAPTURE_DRAW") || std::getenv("N150_CAPTURE_INPUTS")) return 77;
    if (!n150_gl::loadClient()) return 1;
    for (unsigned first=1;first<=17;first+=16) {
        std::fprintf(stderr,"PANEL_OPEN first=%u GPU=NOT_RUN\n",first);
        if (!n150_gl::capture(false,true,first,false,false,false)) return 1;
    }
    std::fprintf(stderr,"PANEL_QUEUE opens=2 waits=server pixels=UNMEASURED GPU=NOT_RUN\n");
    return 0;
}
"""
    if 'glClientWaitSync(' in src or 'glMapBufferRange(' in src or 'query(&receipt' in src[len(prefix):]:
        raise ValueError('unexpected host result operation')
    return src


if __name__ == '__main__':
    source = Path(sys.argv[1])/'iris-client.cpp'
    Path('panel-source.cpp').write_text(generate(Path('server-source.cpp').read_text(), source.read_text()))
