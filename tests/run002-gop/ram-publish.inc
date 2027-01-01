// SPDX-License-Identifier: MIT
#include <initializer_list>
// Calls the compiled console's own installed kernel table. Only VM allocation,
// translation and scanout memory are modeled. No app_server, device or GPU.
static void ramPublish(const char* mode)
{
    using namespace n150_gate;
    auto* r=ramService;
    assert(r && r->version==1 && r->size==sizeof(*r));
    n150_cpu_update q{{10,41,panel,47},1,1,{{0,0,1200,1920}}};
    auto& b=q.binding;
    int32_t id=-1;
    const auto open=[&](){return r->open(b,&id);};
    const auto publish=[&](){return r->publish(q);};
    const auto pause=[&](){return r->pause(b);};
    const auto resume=[&](uint64_t t,uint64_t e){return r->resume(b,42,t,e);};
    const auto close=[&](){return r->close(b);};
    const int initial=ranges;
    ++ramTeam; assert(open()!=B_OK); --ramTeam;
    ++b.panel; assert(open()!=B_OK); --b.panel;
    assert(!ramAlloc && id==-1 && publish()!=B_OK && close()!=B_OK);
    if (!strcmp(mode,"ram-faults")) {
        for (auto f:{Fault::NoArea,Fault::Team,Fault::Shared,Fault::ReadOnly,
                Fault::Unlock,Fault::Size,Fault::Address,Fault::Page,Fault::Zero,
                Fault::Align,Fault::Short,Fault::High,Fault::SelfAlias,Fault::Alias,Fault::Panel}) {
            fault=f;
            ramAlloc=ramFrees=ramMaps=0;
            assert(open()!=B_OK && id==-1 && ramAlloc==2 && ramFrees==(f==Fault::NoArea ? 1u:2u));
            assert(!get(state.ramPublisher) && ranges==initial && !sample() && publish()!=B_OK);
        }
        puts("PASS RAM setup 15 refusals including last page alias, no leaked areas");
        return;
    }
    assert(open()==B_OK && id==81 && ramMaps==4500 && !canClone(panel));
    assert(open()==B_BUSY && pause()!=B_OK && take()==N150_GATE_BUSY);
    assert(service->share(panel)==N150_GATE_BUSY && !sample());
    ramInfo[0].protection|=B_SHARED_AREA; // The RAM source, never the snapshot.
    fault=Fault::Shared; assert(publish()!=B_OK); fault=Fault::None;
    ++ramTeam; assert(publish()!=B_OK); --ramTeam;
    ++b.publisher; assert(publish()!=B_OK); --b.publisher;
    ++b.team; assert(publish()!=B_OK); --b.team;
    ++b.generation; assert(publish()!=B_OK); --b.generation;
    ++b.panel; assert(publish()!=B_OK); --b.panel;
    q.rect[0].width=1199; assert(publish()!=B_OK); q.rect[0].width=1200;
    assert(ranges==initial);
    memset(ramBytes[0],0x41,kLength);
    status_t rc=B_ERROR;
    std::thread writing([&]{ stopAtSpan=true; rc=publish(); });
    {
        std::unique_lock<std::mutex> l(eventLock);
        changed.wait(l,[]{return blocked;});
        assert(pause()==B_BUSY && close()==B_BUSY && take()==N150_GATE_BUSY);
        assert(publish()==B_BUSY && ranges==initial+1);
        // Change the whole source after the first store, including the last row.
        memset(ramBytes[0],0x9b,kLength);
        released=true;
        changed.notify_all();
    }
    writing.join();
    assert(rc==B_OK && publish()!=B_OK && ranges==initial+1920);
    for (auto p:pixels) assert(p==0x41);
    if (!strcmp(mode,"ram-release")) {
        fault=Fault::Abandon;
        assert(close()==B_BUSY && ramFrees==1 && open()==B_BUSY && publish()!=B_OK);
        assert(take()==N150_GATE_BUSY && service->share(panel)==N150_GATE_BUSY);
        puts("PASS RAM failed release retained, no TAKE or re-open");
        return;
    }
    assert(pause()==B_OK && pause()!=B_OK && publish()!=B_OK);
    if (!strcmp(mode,"ram-cancel")) {
        assert(resume(0,0)==B_OK && take()==N150_GATE_BUSY);
    } else {
        assert(service->acquire(12,11,kBase,kLength,gop,panel,&inventory,&token)==N150_GATE_BUSY);
        if (!strcmp(mode,"ram-early")) assert(take()==0);
        else hold();
        assert(close()!=B_OK && resume(0,0)!=B_OK && resume(token,11)!=B_OK);
        assert(service->finish(token)==N150_GATE_OK);
        assert(resume(0,0)!=B_OK && resume(token,12)!=B_OK && resume(token+1,11)!=B_OK);
        assert(resume(token,11)==B_OK && take()==N150_GATE_BUSY && sample()==Generation);
    }
    assert(publish()!=B_OK && ranges==initial+1920);
    b.generation=42;
    q.rect[0]={0,0,1,1};
    assert(publish()!=B_OK && ranges==initial+1920);
    q.rect[0]={0,0,1200,1920};
    assert(publish()==B_OK && !memcmp(ramBytes[0],pixels,kLength));
    q.sequence=2;
    memset(ramBytes[0],0xe8,kLength);
    q.count=2;
    q.rect[0]={2,1,3,7};
    q.rect[1]={1199,1919,2,1};
    assert(publish()==B_BAD_VALUE && ranges==initial+3840);
    q.rect[1].width=1;
    assert(publish()==B_OK && ranges==initial+3848);
    for (unsigned y=0;y<1920;++y) for (unsigned x=0;x<1200;++x) {
        const bool changedPixel=(y>=1 && y<=7 && x>=2 && x<=4) || (x==1199 && y==1919);
        for (unsigned c=0;c<4;++c)
            assert(pixels[y*4800+4*x+c]==(changedPixel ? 0xe8:0x9b));
    }
    assert(!canClone(panel) && ramMaps==4500 && close()==B_OK && ramFrees==2);
    assert(publish()!=B_OK && open()!=B_OK && close()!=B_OK);
    printf("PASS %s RAM pages=4500 frozen=9216000 after=full+2 retired=2 GPU=NOT_RUN\n",mode);
}
