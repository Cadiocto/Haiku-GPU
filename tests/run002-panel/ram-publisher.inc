// SPDX-License-Identifier: MIT
// Entry through the driver's own device hooks and the console. The service
// implements only the lease protocol, with no BCS operation in this binary.
static uint64_t lease;
static status_t modelStart(uint64_t publisher)
{
    assert(publisher==sPublisher && !held && !clones && cloneLive && !desktopStarts++);
    assert(owner->hold_display(&lease)==B_OK);
    assert(owner->release_display(lease,true)==B_OK);
    assert(owner->hold_display(&lease)==B_OK);
    assert(!owner->screen(lease,N150_SCREEN_TAKE,false));
    if (injection("cancel")) {
        assert(!owner->screen(lease,N150_SCREEN_FINISH,true));
        assert(owner->release_display(lease,true)==B_OK);
        return B_BAD_DATA;
    }
    assert(!owner->screen(lease,N150_SCREEN_CONFIRM,false));
    assert(owner->picture(lease,pixels.data()+1,false)==B_OK);
    assert(!owner->screen(lease,N150_SCREEN_KEEP_PCI,false));
    claim(lease);
    assert(owner->present(sPublisher,lease));
    return B_OK;
}
static status_t modelStop(uint64_t publisher)
{
    assert(publisher==sPublisher && held && !clones && desktopStarts==1);
    if (++desktopStops==1 && injection("stop-busy")) return B_BUSY;
    unclaim(lease);
    assert(!owner->screen(lease,N150_SCREEN_FINISH,true));
    return owner->release_display(lease,true);
}
int main(int argc,char** argv)
{
    assert(argc==2);
    const auto is=[&](const char* m){return !strcmp(m,argv[1]);};
    handoff=1;
    setup();
    n150_gate::inheritGop(phys,bytes);
    sConsole={9,1200,1920,32,4,4800,uintptr_t(gop)};
    desktopStub.start=modelStart;
    desktopStub.stop=modelStop;
    desktopStub.cloned=[](uint64_t publisher)->status_t {
        assert(publisher==sPublisher && held && !clones && !desktopClones++);
        return injection("bind-fail") ? B_BAD_DATA:B_OK;
    };
    void* file=nullptr;
    assert(device_open(name,0,&file)==B_OK && reserved && panelLive && !held);
    assert(!desktopGets && !desktopStarts && !desktopClones && !desktopStops);
    n150_mapping d{};
    auto clone=[&]{return device_ioctl(file,N150_CLONE_PANEL,&d,sizeof(d));};
    for (auto bad:{"node","args","path"}) {
        fault=bad;
        assert(clone()!=B_OK && !allocations);
    }
    fault=argv[1];
    if (is("clone-error") || is("copyout")) {
        assert(clone()!=B_OK && !clones && !cloneLive && freed==2 && !desktopGets);
        fault="";
        assert(device_free(file)==B_OK && !reserved && !refs);
        printf("RAM_PUBLISHER %s free=2 panel_clones=0 GPU=NOT_RUN\n",argv[1]);
        return 0;
    }
    assert(clone()==B_OK && d.area==30 && d.stride==4800 && client==image[0]);
    assert(clone()!=B_OK && !clones && !desktopGets && !n150_gate::canClone(17));
    n150_panel::State state{};
    auto query=[&]{return device_ioctl(file,n150_panel::Query,&state,sizeof(state));};
    assert(query()==B_OK && state.phase==n150_panel::Cpu && state.cloneStatus==B_OK);
    n150_panel::Request q{state.generation,0,0,0,0,0};
    auto call=[&](unsigned op){return device_ioctl(file,op,&q,sizeof(q));};
    auto send=[&](){return call(n150_panel::Publish);};
    auto start=[&](){return call(n150_panel::Start);};
    auto stop=[&](){return call(n150_panel::Stop);};
    assert(start()!=B_OK && stop()!=B_OK && !desktopGets);
    ++ramTeam; assert(query()!=B_OK); --ramTeam;
    for (auto bad:{"args","path","restart","image"}) {
        fault=bad;
        assert(query()!=B_OK && start()!=B_OK && send()!=B_OK);
    }
    fault=argv[1];
    for (unsigned i=0;i<words;++i) client[i]=i+0x11558833;
    q={state.generation,1,0,0,1,1};
    assert(send()!=B_OK && !spans);
    q.width=1200;
    q.height=1920;
    assert(send()==B_OK && !memcmp(gop,client,bytes) && spans==1920 && send()!=B_OK);
    assert(receipts.size()==1 && receipts[0].find(" seq=1 stage=boot x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end")!=std::string::npos);
    assert(start()!=B_OK && !desktopStarts);
    q.width=q.height=0;
    if (is("no-session")) fault="sid-missing";
    if (is("no-session") || is("revoke-error")) {
        if (is("no-session")) assert(start()!=B_OK && query()==B_OK && !desktopGets);
        const auto rc=device_free(file);
        if (is("revoke-error")) assert(rc==B_BUSY && !freed && panelLive && sRetained);
        else assert(rc==B_OK && freed==2);
        printf("RAM_PUBLISHER %s starts=0 panel_clones=0 GPU=NOT_RUN\n",argv[1]);
        return 0;
    }
    std::atomic<unsigned> winners{0};
    auto click=[&]{if (start()==B_OK) ++winners;};
    std::thread a(click),b(click);
    a.join();
    b.join();
    assert(query()==B_OK && state.cloneStatus==B_OK && !clones && desktopGets==1);
    if (is("no-module") || is("cancel") || is("bind-fail")) {
        assert(!winners && state.bindStatus!=B_OK);
        if (is("bind-fail")) assert(desktopStops==1 && state.startStatus==B_OK
            && state.stopStatus==B_OK && state.bindStatus==B_BAD_DATA);
        else assert(state.startStatus!=B_OK && !desktopStops && !desktopClones);
    } else {
        assert(winners==1 && state.startStatus==B_OK && state.bindStatus==B_OK);
        assert(state.phase==n150_panel::Online && state.completed==1 && held);
        assert(!owner->clone_ready(sPublisher) && !n150_gate::canClone(17));
        if (is("abrupt")) {
            ++ramTeam;
            assert(owner->panel->nativeBcs && device_free(file)==B_OK && !held && reserved && !panelLive && freed==2 && !refs);
            printf("RAM_PUBLISHER abrupt stop=1 panel_clones=0 GPU=NOT_RUN\n");
            return 0;
        }
        if (!is("zero-frames")) {
            ++client[words-1];
            q={q.generation,2,1199,1919,1,1};
            assert(send()==B_OK && !memcmp(gop,client,bytes) && spans==1921);
            q={q.generation,2,0,0,0,0};
        }
        if (is("stop-busy")) {
            assert(stop()==B_BUSY && held && query()!=B_OK && send()!=B_OK && !freed);
        }
        assert(stop()==B_OK && query()==B_OK && state.stopStatus==B_OK);
    }
    assert(!held && state.phase==n150_panel::Returned && !state.completed
        && state.generation>q.generation && state.resumeStatus==B_OK && !clones);
    assert(start()!=B_OK && stop()!=B_OK && send()!=B_OK);
    q={state.generation,1,0,0,1,1};
    assert(send()!=B_OK);
    memset(client,0x83,bytes);
    q.width=1200;
    q.height=1920;
    assert(send()==B_OK && !memcmp(gop,client,bytes));
    ++client[0];
    q={state.generation,2,0,0,1,1};
    assert(send()==B_OK && !memcmp(gop,client,bytes));
    assert(!n150_gate::canClone(17) && !(n150_gate::sample()&n150_gate::Shared));
    const unsigned active=is("live") || is("stop-busy");
    assert(receipts.size()==3+active);
    if (active) assert(receipts[1].find(" seq=2 stage=active x=1199 y=1919 w=1 h=1 pixels=1 CPU=1 end")!=std::string::npos);
    assert(receipts[1+active].find(" generation=2 seq=1 stage=full x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end")!=std::string::npos);
    assert(receipts[2+active].find(" generation=2 seq=2 stage=dirty x=0 y=0 w=1 h=1 pixels=1 CPU=1 end")!=std::string::npos);
    ++client[1];
    q={state.generation,3,1,0,1,1};
    assert(send()==B_OK && !memcmp(gop,client,bytes) && receipts.size()==3+active);
    const bool native=owner->panel->nativeBcs;
    assert(native==(desktopClones==1));
    assert(device_free(file)==B_OK && reserved==native && !panelLive && !refs && !cloneLive && freed==2);
    printf("RAM_PUBLISHER %s starts=%u binds=%u stops=%u returned=2304000 dirty=1 panel_clones=0 GPU=NOT_RUN\n",
        argv[1],desktopStarts,desktopClones,desktopStops);
}
