// SPDX-License-Identifier: MIT
#include "N150PanelCommand.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace n150_command;
struct Tool {
    int link,looper;
    Call call;
    Tool() {
        porttest::self=11;
        link=create_port(100,"app");
        looper=create_port(100,"looper");
        assert(link>0 && looper>0);
    }
    ~Tool() {
        delete_port(link);
        delete_port(looper);
    }
    template<class D> void send(D& d,uint32_t& phase) {
        porttest::self=21;
        dispatch(d,phase,signature,11,link,looper);
    }
    int poll() {
        porttest::self=11;
        return call.poll();
    }
};
}

#ifdef RAM_PANEL_BRIDGE
bool panelRequest(bool start,void* context,uint64_t (*pending)(void*),
    bool (*verify)(void*,uint64_t),bool (*stop)(void*))
{
    static uint32_t phase=Idle;
    struct Delegate {
        void* context;
        uint64_t (*pending)(void*);
        bool (*verify)(void*,uint64_t);
        bool (*stop)(void*);
        uint64_t PendingCompositionEpoch() { return pending(context); }
        bool VerifyBoundComposition(uint64_t e) { return verify(context,e); }
        bool StopBoundComposition() { return stop(context); }
    } d{context,pending,verify,stop};
    const int prior=porttest::self;
    Tool t;
    assert(t.call.open(start ? Start:Stop));
    t.send(d,phase);
    const int answer=t.poll();
    assert(answer!=0 && t.poll()<0);
    porttest::self=prior;
    return answer==1;
}
#else
struct Session {
    uint64_t epoch=42;
    unsigned starts=0,stops=0;
    bool accepted=true,lost=false,draining=false;
    uint64_t PendingCompositionEpoch() { return epoch; }
    bool VerifyBoundComposition(uint64_t e) {
        assert(e && e==epoch);
        ++starts;
        if (lost) porttest::tick+=lifetime;
        return accepted;
    }
    bool StopBoundComposition() { ++stops; return !draining; }
};
int main()
{
    using namespace porttest;
    uint32_t phase=Idle;
    Session d;
    for (int fault=1;fault<=7;++fault) {
        Tool t;
        invalid=fault;
        assert(!t.call.open(Start));
        invalid=0;
        assert(t.call.open(Start));
        invalid=fault;
        t.send(d,phase);
        invalid=0;
        assert(!d.starts && phase==Idle && t.poll()==0);
    }
    for (int f=0;f<16;++f) {
        Tool t;
        assert(t.call.open(Start));
        Call second;
        assert(!t.call.open(Stop) && !second.open(Start));
        auto& c=ports[find_port(inboxName)];
        Request q;
        memcpy(&q,c.data,sizeof(q));
        if (f==0) c.message.sender_team=22;
        if (f==1) ++c.message.sender;
        if (f==2) ++c.code;
        if (f==3) --c.message.size;
        if (f==4) q.op=3;
        if (f==5) q.reply=t.link;
        if (f==6) q.reply=t.looper;
        if (f==7) q.reply=c.port.port;
        if (f==8) q.expiry=tick;
        if (f==9) ++q.expiry;
        if (f==10) ++ports[q.reply].port.team;
        if (f==11) ++ports[t.link].port.team;
        if (f==12) ++ports[t.looper].port.team;
        if (f==13) ++c.port.team;
        if (f==14) ++c.port.capacity;
        if (f==15) ++c.port.queue_count;
        memcpy(c.data,&q,sizeof(q));
        t.send(d,phase);
        assert(!d.starts && !d.stops && phase==Idle && t.poll()==0);
    }
    auto invoke=[&](uint32_t op,bool ok) {
        Tool t;
        assert(t.call.open(op) && !t.poll());
        self=21;
        dispatch(d,phase,"application/x-vnd.Other",11,t.link,t.looper);
        assert(t.poll()==0);
        t.send(d,phase);
        assert(t.poll()==(ok ? 1:-1) && t.poll()<0);
    };
    invoke(Stop,false);
    d.epoch=0;
    invoke(Start,false);
    assert(!d.starts && phase==Idle);
    d.epoch=19;
    invoke(Start,true);
    invoke(Start,false);
    assert(d.starts==1 && phase==Attempted);
    d.draining=true;
    invoke(Stop,false);
    d.draining=false;
    invoke(Stop,true);
    invoke(Stop,false);
    assert(d.stops==2 && phase==Returned);
    d={}; phase=Idle;
    d.accepted=false;
    invoke(Start,false);
    invoke(Stop,true);
    assert(d.starts==1 && d.stops==1 && phase==Returned);
    d={}; phase=Idle;
    d.lost=true;
    invoke(Start,false);
    assert(d.starts==1 && d.stops==1 && phase==Returned);
    for (int f=0;f<6;++f) {
        Tool t;
        assert(t.call.open(Start));
        Session tmp;
        phase=Idle;
        t.send(tmp,phase);
        assert(tmp.starts==1);
        auto& r=ports[find_port("n150.tl18.panel.reply")];
        Answer a{};
        memcpy(&a,r.data,sizeof(a));
        if (f==0) ++a.request.expiry;
        if (f==1) ++a.reserved;
        if (f==2) ++a.ok;
        if (f==3) ++r.message.sender_team;
        if (f==4) ++r.code;
        if (f==5) --r.message.size;
        memcpy(r.data,&a,sizeof(a));
        assert(t.poll()<0);
    }
    puts("PANEL_COMMAND=PASS package_cases=7 requests_refused=16 replies_refused=6 duplicate=1 lost=1 devices=NONE");
}
#endif
