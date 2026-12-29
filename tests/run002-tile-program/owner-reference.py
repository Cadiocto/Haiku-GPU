# SPDX-License-Identifier: MIT
"""Compile pinned Intel size functions in the disposable test directory."""
from pathlib import Path
import sys

avp, hcp = map(Path, sys.argv[1:])
av = (avp / 'mhw_vdbox_avp_g12_X.cpp').read_text()
vp = (hcp / 'mhw_vdbox_hcp_g12_X.cpp').read_text()
h = (avp / 'mhw_vdbox_avp_interface.h').read_text()
start = h.index('enum MhwVdboxAvpInternalBufferType')
end = h.index('};', h.index('static const uint8_t CodecAv1BufferSizeExt')) + 2
out = h[start:end]


def body(source, name):
    start = source.index('{', source.index('::' + name + '('))
    return source[start:source.index('\n}', start)+2]


out += '''
#define MHW_FUNCTION_ENTER
#define MHW_MI_CHK_NULL(a) assert(a)
#define MHW_ASSERT(a) assert(a)
#define MHW_ASSERTMESSAGE(a) abort()
#define MHW_CACHELINE_SIZE 64
#define MOS_PAGE_SIZE 4096
#define MOS_ALIGN_CEIL(n,a) (((n)+(a)-1)&~((a)-1))
#define MOS_STATUS int
#define MOS_STATUS_SUCCESS 0
#define MOS_STATUS_INVALID_PARAMETER -1
struct Params {
    unsigned m_picWidth,m_picHeight,m_tileWidth,m_bitDepthIdc,m_isSb128x128;
    unsigned m_curFrameTileNum,m_numTileCol,m_numOfActivePipes,m_bufferSize;
};
int av1Size(MhwVdboxAvpInternalBufferType bufferType, Params* avpBufSizeParam)
'''
out += body(av, 'GetAv1BufferSize')
vpbody = body(vp, 'GetVp9BufferSize')
# No scalability or CABAC stream-out is used. Retain the single-pipe
# implementation verbatim and remove dependencies of the disabled cases.
vpbody = vpbody[:vpbody.index('//scalable mode')] + vpbody[vpbody.index('default:'):]
vpbody = '\n'.join(line for line in vpbody.splitlines()
                   if not any(k in line for k in ('InMinCb', 'maxFrameSize', 'intraPredMultiplier')))
out += '''
enum HCP_CHROMA_FORMAT_IDC { HCP_CHROMA_FORMAT_YUV420, HCP_CHROMA_FORMAT_YUV444 };
enum HType {
    MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_LINE,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_TILE_LINE,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_TILE_COL,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_META_LINE,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_META_TILE_LINE,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_META_TILE_COL,
    MHW_VDBOX_VP9_INTERNAL_BUFFER_HVD_LINE,
    MHW_VDBOX_VP9_INTERNAL_BUFFER_HVD_TILE,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_CURR_MV_TEMPORAL,
    MHW_VDBOX_HCP_INTERNAL_BUFFER_COLL_MV_TEMPORAL,
    MHW_VDBOX_VP9_INTERNAL_BUFFER_SEGMENT_ID,
};
struct HParams {
    unsigned ucMaxBitDepth,dwPicWidth,dwPicHeight,ucChromaFormat,dwBufferSize;
};
int vp9Size(HType bufferType, HParams* hcpBufSizeParam)
'''
out += vpbody
Path('intel-sizes.inc').write_text(out)
src = Path('main.cpp')
text = src.read_text()
needle = '#include "program.inc"'
assert text.count(needle) == 1
text = text.replace(needle, needle + '''
void tileOwner(const renku_vld_request&,const Gen12Defaults&,const uint32_t*,unsigned);
static void withOwner(const renku_vld_request& request)
{
    auto& d=*TransportDriver::endpoint;
    uint32_t ids[64]{};
    for (unsigned i=0;i<d.allocated;++i) ids[i]=d.targets[i].id;
    tileOwner(request,entropy::defaults,ids,d.allocated);
    program::inspectFrame(request);
}''')
assert text.count('driver.inspect=program::inspectFrame;') == 1
for old, new in [
    ('struct Consumer {', '#include "file-client.inc"\nstruct Consumer {'),
    ('slot.read!=slot.tag;', 'slot.read!=slot.tag && (!driver.route || tileFileImage(frame));'),
    ('VAProfileVP9Profile0,ten);\n\tcreateOriginal=', 'VAProfileVP9Profile0,ten,false,false,'
     'getenv("N150_TILE_FILE") ? tileFileRoute:nullptr);\n\tcreateOriginal='),
    ('driver.inspect=program::inspectFrame;', 'driver.inspect=driver.route ? program::inspectFrame:withOwner;'),
    ('assert(!driver.reads && decoder.closeSurfaces()',
     'assert(driver.reads==(driver.route ? received:0) && decoder.closeSurfaces()'),
]:
    assert text.count(old) == 1, old
    text = text.replace(old, new)
src.write_text(text)
