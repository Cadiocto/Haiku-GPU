// SPDX-License-Identifier: MIT
// Linux-only tests. The prefix of tests/run002_job.cpp provides the same
// simulated OS and held device as the submitted tests. No target code runs.
#include "run002_job-fixture.inc"
#include "rcs/RcsStage.h"
#include <array>
static unsigned missed=0;
static void test(const char* label,bool ok) {
    printf("%s %s\n",ok?"PASS":"FAIL",label);
    if(!ok) ++missed;
}
static bool drained(void*,uint64_t n) {
    return n && !g->ggtt && !g->lease && !g->area && g->allocations==g->deletes;
}
static void series() {
    Fake f;g=&f;JobPlatform p=platform();p.proveDrained=drained;
    CopyJob job(p);Check c{};
    for (unsigned epoch=0;epoch<2;epoch++){
        for(unsigned k=1;k<=2046;k++) {
            f.done=false;
            assert(job.prepare(47,{k%2==0,0x793eff42})==JobStatus::Ready);
            assert(job.submit(47,f.ticks+500)==JobStatus::Submitted);
            assert(f.ring[29]==epoch*2046+k);
            assert(job.close(47)==JobStatus::Pending);
            mockCompletion(true);
            assert(job.poll(c)==JobStatus::Pending && f.area && f.lease && f.ggtt);
            mockCompletion(false);
            assert(job.poll(c)==JobStatus::Verified && c.result==Result::Passed);
        }
        assert(job.prepare(47)==JobStatus::Exhausted);
        assert(job.renew()==JobStatus::Ready);
    }
    test("4092 simulated jobs across two series, full owner cleanup",
        f.allocations==4092 && f.deletes==4092 && f.releases==4092 && f.drops==4092);
}
static void coverage(){
    constexpr int xy[][2]={{8,8},{56,8},{56,56},{8,56}};
    const Completion ok{18,18,79,~79u,true,true};
    unsigned strict=0,ties=0,bad=0;
    for(unsigned v=0;v<4;v++){
        std::array<uint32_t,1024> target;
        std::array<bool,1024> edge{};
        for(int i=0;i<1024;i++){
            int x=2*(i%32)+1,y=2*(i/32)+1;
            bool inside=true,tie=false;
            for(unsigned k=0;k<3;++k) {
                auto a=xy[(v+k)%4], b=xy[(v+(k+1)%3)%4];
                int cross=(b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);
                inside &= cross>=0; tie |= cross==0;
            }
            edge[i]=inside&&tie;
            target[i]=inside?kRcsColor:kRcsPoison;
        }
        auto match=[&](){return checkRcsPixels(target.data(),1024,v,79,ok)==RcsCheck::PixelMatch;};
        assert(match());
        for(int i=0;i<1024;i++){
            uint32_t saved=target[i];target[i]=saved==kRcsColor?kRcsPoison:kRcsColor;
            if(edge[i]){ties++;bad+=!match();}else{strict++;bad+=match();}
            target[i]=0x12345678;bad+=match();
            target[i]=saved;
        }
    }
    test("RCS 8192 mutations, 4000 strict + 96 diagonal positions across four triangles",!bad&&strict==4000&&ties==96);
}
static unsigned timerReads;
static uint64_t backstep(void*) {
    return timerReads++==0?100:++g->ticks;
}
static void clocks(){
    Fake f;g=&f;auto p=platform();p.broker.nowUs=backstep;CopyJob j(p);
    assert(j.prepare(47)==JobStatus::Ready);
    JobStatus attempt=j.submit(47,400);
    printf("start clock=100, next=1, simulated writes=%u\n",f.writes);
    test("clock rollback on entry to dispatch prevents all publication",attempt!=JobStatus::Submitted&&!f.writes);
    Fake d;g=&d;CopyJob other(platform()); Check c{};
    assert(other.prepare(47)==JobStatus::Ready);
    assert(other.submit(47,200)==JobStatus::Submitted);
    const auto prior=d.ticks;
    assert(prior>5);
    d.ticks=4;
    mockCompletion(false);
    const auto status=other.poll(c);
    printf("last dispatch clock=%llu, poll=5, Verified=%d, deletes=%u\n",
        (unsigned long long)prior,int(status==JobStatus::Verified),d.deletes);
    test("clock rollback at first poll preserves quarantine",status==JobStatus::Quarantine
        &&d.area&&d.lease&&d.ggtt&&!d.drops&&!d.releases&&!d.deletes);
}
static unsigned inspections;
static Preflight partial(void* who,JobProof& p) {
    if(inspections++==0)return inspect(who,p);
    // Misbehaving provider fills everything except the protected DMA range.
    const auto previous=p.excluded;
    const auto count=p.excludedCount;
    auto r=inspect(who,p);
    p.excluded=previous;p.excludedCount=count;
    return r;
}
static void stale(){
    Fake f;g=&f;auto p=platform();p.inspect=partial;CopyJob j(p);
    assert(j.prepare(47)==JobStatus::Ready);
    assert(j.close(47)==JobStatus::Cancelled);
    auto s=j.prepare(48);
    printf("second inspection omitted exclusions, total allocations=%u\n",f.allocations);
    test("a partial owner report cannot borrow an earlier exclusion list",
        s==JobStatus::Blocked&&f.allocations==1&&!f.lease&&!f.ggtt&&!f.area);
}
int main(){
    puts("Host-only mock device. No GPU or physical clock used.");
    series();coverage();clocks();stale();
    printf("Unmet checks=%u\n",missed);
    return missed?1:0;
}
