// SPDX-License-Identifier: MIT
// Staged MediaTrackAudioSupplier methods, including Haiku's PCM silence values.
// Only Media Kit list and lock primitives and synchronous I/O are simulated.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "N150PlaybackTrace.h"

using std::max;
using std::min;
using uchar=unsigned char;
using int32=int32_t;
using int64=int64_t;
using bigtime_t=int64;
using status_t=int;
enum { B_OK=0, B_ERROR=-1, B_DO_NOT_RESCHEDULE=2 };
#define TRACE(...) ((void)0)
struct media_raw_audio_format {
    enum { B_AUDIO_SIZE_MASK=15, B_AUDIO_FLOAT=36, B_AUDIO_INT=4, B_AUDIO_SHORT=2,
           B_AUDIO_UCHAR=17, B_AUDIO_CHAR=1 };
    unsigned format=B_AUDIO_SHORT, channel_count=2, frame_rate=48000;
};

struct BList {
    void* data[32]{};
    int n=0;
    static inline unsigned additions=0;
    explicit BList(int) {}
    void MakeEmpty() { n=0; }
    void AddItem(void* p) { assert(n<32); data[n++]=p; ++additions; }
    int32 CountItems() const { return n; }
    void* ItemAt(int32 i) const { return i>=0 && i<n ? data[i] : nullptr; }
    void SortItems(int (*cmp)(const void*,const void*)) { qsort(data,n,sizeof(void*),cmp); }
};
struct BAutolock {
    bool& lock;
    explicit BAutolock(bool& b):lock(b) { assert(!lock); lock=true; }
    ~BAutolock() { lock=false; }
};
struct AudioReader {
    struct { struct { media_raw_audio_format raw_audio; } u; } fFormat;
    void* SkipFrames(void*,int64) const;
    void* ReadSilence(void*,int64) const;
};
struct MediaTrackAudioSupplier : AudioReader {
    struct Buffer;
    BList fBuffers{10};
    bool fCacheLock=false;
    int fReadAheadThread=1, fReadAheadSem=2, wakes=0;
    int64 fPlayPosition=0, fOutOffset=0, fCountFrames=0;
    int64 syncStart=-1, syncLength=-1;
    int InitCheck() const { return B_OK; }
    void release_sem_etc(int sem,int count,int flags) {
        assert(!fCacheLock && sem==2 && count==1 && flags==B_DO_NOT_RESCHEDULE);
        ++wakes;
    }
    Buffer* _BufferAt(int32) const;
    Buffer* _FindBufferContaining(int64) const;
    void _CopyFrames(void*,int64,void*,int64,int64,int64) const;
    void _GetBuffersFor(BList&,int64,int64) const;
    void _ReadCachedFrames(void*&,int64&,int64&,bigtime_t);
    status_t _ReadUncachedFrames(void* dst,int64 pos,int64 count,bigtime_t) {
        assert(fReadAheadThread<0 && !fCacheLock && syncLength<0);
        syncStart=pos; syncLength=count;
        ReadSilence(dst,count);
        return B_ERROR;
    }
    status_t Read(void*,int64,int64);
};
#include "cache.inc"

template<typename Sample>
static unsigned test(unsigned type, Sample silence, int64 base)
{
    constexpr unsigned pieces=10, chunk=48, count=pieces*chunk;
    // Unsorted point cache, split reads with cropping at both edges.
    Sample source[2*count], out[2*count+4];
    for (unsigned i=0;i<2*count;++i) source[i]=Sample(1+i%113);
    MediaTrackAudioSupplier::Buffer part[pieces+1]{};
    for (unsigned i=0;i<pieces;++i)
        part[i]={source+2*i*chunk,base+int64(i*chunk),chunk,0};
    part[pieces]={source+2*(chunk-5),base+chunk-5,chunk+10,0};
    unsigned mismatches=0;
    for (unsigned mask=0;mask<=1u<<pieces;++mask) {
        MediaTrackAudioSupplier track;
        track.fFormat.u.raw_audio.format=type;
        for (unsigned j=0;j<pieces;++j) {
            unsigned i=(j*7+3)%pieces;
            if (mask==1u<<pieces || mask&(1u<<i)) track.fBuffers.AddItem(&part[i]);
        }
        if (mask==1u<<pieces) track.fBuffers.AddItem(&part[pieces]);
        std::fill_n(out,2*count+4,Sample(121));
        N150PlaybackTrace::CacheMiss()=false;
        N150PlaybackTrace::AudioFrame()=-1;
        assert(track.Read(out+2,base+1,count-2)==B_OK);
        assert(track.fPlayPosition==base+count-1 && track.wakes==1 && track.syncLength<0);
        assert(N150PlaybackTrace::AudioFrame()==base+1);
        assert(out[0]==121 && out[1]==121 && out[2*count-2]==121 && out[2*count-1]==121);
        bool bad=N150PlaybackTrace::CacheMiss()!=(mask<(1u<<pieces)-1);
        for (unsigned i=2;i<2*count-2;++i) {
            const bool hit=mask==1u<<pieces || mask&(1u<<(i/(2*chunk)));
            if (out[i]!=(hit ? source[i] : silence)) bad=true;
        }
        mismatches+=bad;
    }
    return mismatches;
}

int main()
{
    using PCM=media_raw_audio_format;
    N150PlaybackTrace::Suite()=true;
    unsigned bad=test<short>(PCM::B_AUDIO_SHORT,0,48000)
        +test<uchar>(PCM::B_AUDIO_UCHAR,128,24000)
        +test<float>(PCM::B_AUDIO_FLOAT,0,0);
    unsigned longBad=test<short>(PCM::B_AUDIO_SHORT,0,int64(INT32_MAX)-127);

    // One uncached prefix before three adjacent hits. Offline fallback
    // should read exactly the hole, then mark the failed synchronous refill.
    MediaTrackAudioSupplier track;
    short source[384],out[384];
    std::fill_n(source,384,short(43));
    MediaTrackAudioSupplier::Buffer part[3];
    for (int i=0;i<3;++i) {
        part[i]={source+96*(i+1),48*(i+1),48,0};
        track.fBuffers.AddItem(&part[i]);
    }
    track.fReadAheadThread=-1;
    N150PlaybackTrace::CacheMiss()=false;
    assert(track.Read(out,0,192)==B_OK && track.syncStart==0 && !track.wakes);
    const bool miss=N150PlaybackTrace::CacheMiss();
    bool preserved=true;
    for (int i=0;i<384;++i) if (out[i]!=(i<96 ? 0 : 43)) preserved=false;

    // Consecutive hits inside one cached block need no transient list.
    track.fReadAheadThread=1;
    BList::additions=0;
    for (unsigned i=0;i<4096;++i) {
        assert(track.Read(out,48+48*(i%3),48)==B_OK);
        for (int j=0;j<96;++j) assert(out[j]==43);
    }
    const bool ok=!bad && !longBad && track.syncLength==48 && preserved && miss
        && N150PlaybackTrace::CacheMiss() && !BList::additions;
    printf("HOST_PCM_CACHE=%s stereo_cases=3075 mismatched=%u long_position_cases=1025 "
        "long_mismatched=%u sync_refill=%lld/48 error_reported=%u suffix_intact=%u "
        "hits=4096 temporary_list_adds=%u mixer=MOCK speaker=UNMEASURED\n",
        ok ? "PASS":"FAIL",bad,longBad,(long long)track.syncLength,
        unsigned(miss),unsigned(preserved),BList::additions);
    return ok ? 0:1;
}
