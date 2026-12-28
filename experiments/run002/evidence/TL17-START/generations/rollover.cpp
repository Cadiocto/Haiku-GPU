// SPDX-License-Identifier: MIT
// Linux-only CopyJob model. The isolated fixture owns each simulated lease.
#include "run002_job-fixture.inc"
#include <array>
#include <cstdlib>
#include <cstdint>
using namespace n150_copy;
using JS=JobStatus;
using Buf=std::array<uint8_t,kBacking>;
static_assert(kBcsMaxTag==2046);
constexpr uint64_t client=19;
struct Drain {
    uint64_t epoch=9, last=0;
    unsigned holds=0, parks=0, confirmed=0, probes=0, outstanding=0;
    bool closed=false, rotate=true, references=false, posted=false, stale=false;
    uint64_t expected=0;
};
static Drain& ctx(void* c) { return *static_cast<Drain*>(c); }
static JobPlatform fixture(Drain& d) {
    auto p=platform();
    p.cookie=&d;
    p.inspect=[](void* c,JobProof& proof){
        auto r=inspect(c,proof);
        proof.lease.cookie=ctx(c).epoch;
        return r;
    };
    p.reserveAndStage=[](void* c,const JobProof& proof,const GgttPlan& plan,
                         const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails) {
        auto& m=ctx(c);
        assert(!m.closed && !m.outstanding && proof.lease.cookie==m.epoch);
        g->done=false;
        if(!g->ggtt) return reserve(c,proof,plan,global,root,tails);
        assert(g->lease && g->area && global[0].cpu==reinterpret_cast<uint64_t*>(g->ring));
        assert(global[1].cpu==reinterpret_cast<uint64_t*>(g->hwsp));
        assert(global[2].cpu==reinterpret_cast<uint64_t*>(g->evidence));
        return root==0xc00000 && tails.normal==152 && tails.workaround==160;
    };
    p.syncCpu=[](void*,const PinnedCopyMemory&,bool){ return g->area && g->lease && g->dmaLive; };
    p.retainRetired=[](void* c,uint64_t epoch,uint32_t tag){
        auto& m=ctx(c);
        if(m.epoch!=epoch || !g->done || g->hwTag!=tag || m.outstanding) return false;
        ++m.holds; m.outstanding=tag;
        return true;
    };
    p.rearm=[](void* c,uint64_t epoch,uint32_t tag){
        auto& m=ctx(c);
        if(m.epoch!=epoch || m.closed || !g->done || g->hwTag!=tag || m.outstanding!=tag) return false;
        m.outstanding=0;
        return true;
    };
    p.parkRetired=[](void* c,uint64_t epoch){
        auto& m=ctx(c);
        if(m.epoch!=epoch || m.closed || !g->done || !g->ggtt) return false;
        m.closed=true; ++m.parks; m.outstanding=0;
        m.last=g->hwsp[0x100/4];
        return true;
    };
    p.proveDrained=[](void* c,uint64_t generation){
        auto& m=ctx(c);
        ++m.probes;
        // A test double, not a proof of device quiescence. It issues no commands.
        if(!m.closed || m.last!=generation || m.expected!=generation || m.stale ||
           m.outstanding || m.references || m.posted || !g->liveOwner || !g->dmaLive ||
           g->ggtt || g->area || g->lease || !g->done || g->hwTag!=kBcsMaxTag ||
           g->allocations!=g->deletes || g->releases!=g->deletes || g->drops!=g->deletes)
            return false;
        ++m.confirmed;
        if(m.rotate) ++m.epoch;
        m.closed=false;
        return true;
    };
    return p;
}
enum class Test { Normal, StaleGeneration, LateEvent, Reference, Lost, SameEpoch, BadPixels, Detach, Timeout, MissingDrain, OldEpoch, FailGgtt, FailDrop, FailDelete };
struct Evidence {
    uint32_t seq=0,nonce=0,pair=0;
    uint64_t in=0,out=0;
    static Evidence read(){
        auto* csb=reinterpret_cast<const uint64_t*>(g->hwsp)+kCsbRingOffset/8;
        return {g->hwsp[0x100/4],g->evidence[0],g->evidence[1],csb[1],csb[2]};
    }
    void install() const {
        g->hwsp[0x100/4]=seq; g->evidence[0]=nonce; g->evidence[1]=pair;
    }
};
static void run(bool proto,Test test) {
    Fake f; g=&f; f.nativeColorFill=f.blt=true;
    Drain drain;
    auto p=fixture(drain);
    if(test==Test::MissingDrain) p.proveDrained=nullptr;
    CopyJob job(p);
    assert(job.beginSeries(kBcsMaxTag));
    Buf a{},b{};
    for(unsigned i=0;i<kBacking;++i){ a[i]=uint8_t(i*7+1); b[i]=uint8_t(i*19+3); }
    Evidence first{};
    unsigned verified=0,stalePending=0;
    const unsigned stop=test==Test::Normal && proto ? 3*kBcsMaxTag : kBcsMaxTag+1;
    for(unsigned n=1;n<=stop;++n){
        const auto tag=1+(n-1)%kBcsMaxTag;
        const bool copy=n%3==2;
        const uint32_t off=copy ? 608:288;
        const uint32_t color=0xff000000u|(n*17);
        const BltRequest request{1,copy?2u:1u,1,32,22,copy?256u:0u,256,copy?288u:0u,off,
                                 copy?uint32_t(kBacking):0u,kBacking,copy?0u:color,0};
        f.bltRequest=request;
        Buf& dst=copy?b:a;
        const auto oldA=a,oldB=b;
        auto expected=dst;
        for(unsigned y=0;y<22;++y)
            for(unsigned x=0;x<128;++x)
                expected[off+y*256+x]=copy?a[288+y*256+x]:uint8_t(color>>(8*(x%4)));
        const auto prep=job.prepareBlt(client,request,copy?a.data():nullptr,dst.data());
        if(n==kBcsMaxTag+1 && (!proto || test==Test::SameEpoch || test==Test::OldEpoch)){
            assert(prep==(proto?JS::Blocked:JS::Exhausted));
            assert(f.writes==5*kBcsMaxTag && f.allocations==1 && !f.lease && !f.ggtt && !f.area);
            if(proto){
                ++drain.epoch;
                assert(job.prepareBlt(client,request,copy?a.data():nullptr,dst.data())==JS::Exhausted);
                assert(job.renew()==JS::Exhausted && drain.probes==1);
            }
            if(!proto) puts("PASS baseline CopyJob: 2046 verified, synthetic renew Ready, prepareBlt 2047 Exhausted");
            return;
        }
        assert(prep==JS::Ready && job.currentTag()==tag && f.ring[29]==n);
        if(n==kBcsMaxTag) assert(job.renew()==JS::Busy);
        const uint64_t deadline=f.ticks+500;
        assert(job.submit(client,deadline)==JS::Submitted && f.hwTag==tag);
        if(n==kBcsMaxTag) assert(job.renew()==JS::Busy);
        if(n==kBcsMaxTag && test==Test::Detach) assert(job.close(client)==JS::Pending);
        mockCompletion(false);
        Check result{};
        const auto proof=Evidence::read();
        if(n==1) first=proof;
        if(tag==1 && n>1){
            assert(first.in==proof.in && first.out==proof.out);
            assert(first.seq!=proof.seq && first.nonce!=proof.nonce && first.pair!=proof.pair);
            for(unsigned mask=1;mask<8;++mask){
                auto mixed=proof;
                if(mask&1) mixed.seq=first.seq;
                if(mask&2) mixed.nonce=first.nonce;
                if(mask&4) mixed.pair=first.pair;
                mixed.install();
                assert(job.poll(result)==JS::Pending && !job.proofClock());
                assert(job.receiptIssue()==CopyJob::ReceiptIssue::Data && a==oldA && b==oldB);
                assert(f.ggtt && f.lease && f.area);
                ++stalePending;
            }
            proof.install();
        }
        if(n==kBcsMaxTag && test==Test::BadPixels)
            bytes[kDestinationPage*kGpuPage+off]^=1;
        if(n==kBcsMaxTag && test==Test::Timeout) f.ticks=deadline;
        f.failGgtt=n==kBcsMaxTag && test==Test::FailGgtt;
        f.failDrop=n==kBcsMaxTag && test==Test::FailDrop;
        f.failDelete=n==kBcsMaxTag && test==Test::FailDelete;
        const auto rc=job.poll(result);
        if(f.failGgtt || f.failDrop || f.failDelete){
            assert(rc==JS::CleanupPending && !job.hasBorrowedSurface() && drain.parks==1);
            assert(f.area && f.ggtt==f.failGgtt && f.lease==!f.failDelete);
            assert(job.renew()==JS::Busy && !drain.probes && f.writes==n*5);
            return;
        }
        if(n==kBcsMaxTag && test==Test::Timeout){
            assert(rc==JS::Quarantine && f.ggtt && f.lease && f.area && !drain.parks);
            assert(job.renew()!=JS::Ready && !drain.probes && a==oldA && b==oldB);
            return;
        }
        if(n==kBcsMaxTag && (test==Test::Detach || test==Test::BadPixels)){
            assert(rc==(test==Test::Detach?JS::Verified:JS::Mismatch));
            assert(a==oldA && b==oldB && !f.ggtt && !f.area && !f.lease);
            assert(job.renew()==JS::Exhausted && !drain.probes);
            return;
        }
        assert(rc==JS::Verified && result.result==Result::Passed && job.proofClock());
        assert(dst==expected && (copy?a==oldA:b==oldB) && !job.hasBorrowedSurface());
        ++verified;
        if(tag!=kBcsMaxTag){
            assert(f.ggtt && f.area && f.lease && job.renew()==JS::Busy);
            continue;
        }
        assert(!f.ggtt && !f.area && !f.lease && drain.closed && drain.last==n);
        assert(f.writes==n*5 && f.allocations==n/kBcsMaxTag && f.allocations==f.deletes);
        if(n==stop) break;
        assert(job.prepareBlt(client,request,copy?a.data():nullptr,dst.data())==JS::Exhausted);
        drain.expected=test==Test::StaleGeneration?n-1:n;
        drain.posted=test==Test::LateEvent;
        drain.references=test==Test::Reference;
        f.liveOwner=test!=Test::Lost;
        drain.rotate=test!=Test::SameEpoch;
        const auto change=job.renew();
        if(test!=Test::Normal && test!=Test::SameEpoch && test!=Test::OldEpoch){
            assert(change==JS::Exhausted && !drain.confirmed && !f.ggtt);
            assert(job.prepareBlt(client,request,copy?a.data():nullptr,dst.data())==JS::Exhausted);
            assert(job.renew()==JS::Exhausted && drain.probes==(test==Test::MissingDrain?0u:1u));
            return;
        }
        assert(change==JS::Ready && drain.confirmed==n/kBcsMaxTag);
        if(test==Test::OldEpoch) drain.epoch-=2;
        assert(job.renew()==JS::Exhausted);
    }
    assert(test==Test::Normal && proto && verified==3*kBcsMaxTag && stalePending==14);
    assert(drain.parks==3 && drain.confirmed==2 && drain.holds==3*(kBcsMaxTag-1));
    assert(f.releases==3 && f.drops==3 && f.deletes==3);
    printf("PASS Linux prototype CopyJob: %u BLTs verified, tags 1..2046 x3, two synthetic renewals, %u stale mixtures pending, 3 releases\n",verified,stalePending);
}
int main(int argc,char** argv){
    assert(argc==2);
    const bool proto=!strcmp(argv[1],"prototype");
    run(proto,Test::Normal);
    if(proto){
        for(Test t:{Test::StaleGeneration,Test::LateEvent,Test::Reference,Test::Lost,
                    Test::SameEpoch,Test::BadPixels,Test::Detach,Test::Timeout,Test::MissingDrain,
                    Test::OldEpoch,Test::FailGgtt,Test::FailDrop,Test::FailDelete})
            run(true,t);
        puts("PASS 13 refusal cases at the 2046 boundary. CPU memory fixture only. No driver service or hardware.");
    }
}
