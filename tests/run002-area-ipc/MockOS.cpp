// SPDX-License-Identifier: MIT
// Linux-only implementation of the OS.h subset under test. Two known
// ports, one backing file per test, one live area per process. The sender
// waits for the last release before the next ftruncate. Metadata is only
// read across processes between corresponding socket messages.
#include "Run002AreaChannel.h"
#include <assert.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <time.h>

namespace {
using namespace n150_ipc;
using namespace n150_ipc::area;
struct Shared {
    team_id team[2];
    area_info area[2];
};
struct Host {
    Shared* shared;
    int pipes[2][2];
    int fd;
    const char* fault=getenv("N150_AREA_FAULT");
    Host()
    {
        shared=static_cast<Shared*>(mmap(nullptr,sizeof(Shared),PROT_READ|PROT_WRITE,
            MAP_SHARED|MAP_ANONYMOUS,-1,0));
        assert(shared!=MAP_FAILED);
        for (auto& pair:pipes)
            assert(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,pair)==0);
        fd=memfd_create("mock area",MFD_CLOEXEC);
        assert(fd>=0);
    }
    ~Host()
    {
        for (auto& pair:pipes) for (auto f:pair) close(f);
        close(fd);
        munmap(shared,sizeof(Shared));
    }
    bool inject(const char* type) const { return fault && !strcmp(fault,type); }
} host;
struct Message {
    int32 code;
    team_id from;
    size_t bytes;
    unsigned char data[sizeof(Packet)];
};
bool valid(port_id p) { return p==1 || p==2; }
bool ready(port_id p,uint32 flags,bigtime_t deadline)
{
    if (!valid(p) || flags!=B_ABSOLUTE_TIMEOUT || host.shared->team[p-1]!=getpid())
        return false;
    auto us=deadline-system_time();
    if (us<=0) return false;
    if (host.fault && us>250000) us=250000;
    pollfd in{host.pipes[p-1][0],POLLIN,0};
    return poll(&in,1,(us+999)/1000)==1 && (in.revents&POLLIN);
}
}

extern "C" bigtime_t system_time()
{
    timespec t{};
    assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);
    return bigtime_t(t.tv_sec)*1000000+t.tv_nsec/1000;
}

extern "C" port_id create_port(int32 capacity,const char*)
{
    if (capacity!=2) return B_BAD_VALUE;
    const int slot=host.shared->team[0]!=0;
    if (host.shared->team[slot]) return B_ERROR;
    host.shared->team[slot]=getpid();
    return slot+1;
}

extern "C" status_t delete_port(port_id p)
{
    if (!valid(p) || host.shared->team[p-1]!=getpid()) return B_BAD_PORT_ID;
    host.shared->team[p-1]=0;
    return B_OK;
}

extern "C" status_t _get_port_info(port_id p,port_info* i,size_t size)
{
    if (!valid(p) || size!=sizeof(*i)) return B_BAD_PORT_ID;
    i->port=p;
    i->team=host.shared->team[p-1];
    if (p==2 && i->team!=getpid() && host.inject("port-owner")) ++i->team;
    i->capacity=2;
    return B_OK;
}

extern "C" status_t write_port_etc(port_id p,int32 code,const void* bytes,size_t size,
    uint32 flags,bigtime_t deadline)
{
    Message m{};
    if (flags!=B_ABSOLUTE_TIMEOUT || deadline<=system_time() || !valid(p)
        || size>sizeof(m.data)) return B_BAD_VALUE;
    m.code=code;
    m.from=getpid();
    m.bytes=size;
    memcpy(m.data,bytes,size);
    if (code!=Hello) {
        Packet q{};
        assert(size==sizeof(q));
        memcpy(&q,bytes,sizeof(q));
        if (code==Offer) {
            if (host.inject("port-sender")) ++m.from;
            if (host.inject("port-size")) ++m.bytes;
            if (host.inject("port-code")) m.code=Cloned;
            if (host.inject("session")) ++q.session;
            if (host.inject("generation")) ++q.frame.tag.generation;
            if (host.inject("serial-gap")) ++q.frame.tag.serial;
            if (host.inject("short-pitch")) q.frame.yPitch=2;
            if (host.inject("bad-crop")) q.frame.left=q.frame.width;
            if (host.inject("format")) q.frame.format=0;
            if (host.inject("reservation")) ++q.reserved;
        }
        if (code==Cloned && host.inject("clone-ack")) ++q.source;
        if (code==Detached && host.inject("detached-ack")) ++q.frame.tag.serial;
        if (code==Released && host.inject("release-ack")) ++q.frame.tag.ptsUs;
        if (code==Released && host.inject("lost-release")) return B_TIMED_OUT;
        memcpy(m.data,&q,sizeof(q));
    }
    return ::send(host.pipes[p-1][1],&m,sizeof(m),MSG_NOSIGNAL)==ssize_t(sizeof(m))
        ? B_OK : B_ERROR;
}

extern "C" status_t _get_port_message_info_etc(port_id p,port_message_info* info,size_t size,
    uint32 flags,bigtime_t deadline)
{
    Message m{};
    if (size!=sizeof(*info) || !ready(p,flags,deadline)
        || recv(host.pipes[p-1][0],&m,sizeof(m),MSG_PEEK)!=ssize_t(sizeof(m)))
        return B_TIMED_OUT;
    info->size=m.bytes;
    info->sender_team=m.from;
    info->sender=geteuid();
    if (m.code==Offer && host.inject("port-uid")) ++info->sender;
    return B_OK;
}

extern "C" ssize_t read_port_etc(port_id p,int32* code,void* out,size_t size,
    uint32 flags,bigtime_t deadline)
{
    Message m{};
    if (!ready(p,flags,deadline)
        || recv(host.pipes[p-1][0],&m,sizeof(m),0)!=ssize_t(sizeof(m)))
        return B_TIMED_OUT;
    *code=m.code;
    assert(m.bytes<=sizeof(m.data));
    if (size>m.bytes) size=m.bytes;
    memcpy(out,m.data,size);
    if (m.code==Offer && host.inject("read-size")) return size+1;
    return size;
}

extern "C" area_id create_area(const char*,void** p,uint32 spec,size_t bytes,uint32 lock,uint32 prot)
{
    if (spec!=B_ANY_ADDRESS || lock!=B_NO_LOCK || bytes%4096
        || prot!=(B_READ_AREA|B_WRITE_AREA) || host.shared->area[0].area
        || host.shared->area[1].area || ftruncate(host.fd,bytes)) return B_ERROR;
    *p=mmap(nullptr,bytes,PROT_READ|PROT_WRITE,MAP_SHARED,host.fd,0);
    if (*p==MAP_FAILED) return B_ERROR;
    auto& a=host.shared->area[0];
    a.address=*p;
    a.size=bytes;
    a.team=getpid();
    a.protection=prot;
    return a.area=1;
}

extern "C" status_t set_area_protection(area_id id,uint32 prot)
{
    auto& a=host.shared->area[0];
    if (host.inject("header")) static_cast<unsigned char*>(a.address)[0]^=1;
    if (id!=1 || a.team!=getpid() || prot!=(B_READ_AREA|B_CLONEABLE_AREA)
        || mprotect(a.address,a.size,PROT_READ)) return B_ERROR;
    a.protection=prot;
    return B_OK;
}

extern "C" area_id clone_area(const char*,void** p,uint32 spec,uint32 prot,area_id id)
{
    auto& src=host.shared->area[0];
    if (id!=1 || src.area!=id || src.team==getpid() || spec!=B_ANY_ADDRESS
        || prot!=B_READ_AREA || src.protection!=(B_READ_AREA|B_CLONEABLE_AREA)
        || host.inject("clone-error")) return B_ERROR;
    *p=mmap(nullptr,src.size,PROT_READ,MAP_SHARED,host.fd,0);
    if (*p==MAP_FAILED) return B_ERROR;
    auto& a=host.shared->area[1];
    a.address=*p;
    a.size=src.size;
    a.team=getpid();
    a.protection=prot;
    return a.area=2;
}

extern "C" status_t _get_area_info(area_id id,area_info* out,size_t bytes)
{
    if ((id!=1 && id!=2) || bytes!=sizeof(*out)) return B_BAD_VALUE;
    *out=host.shared->area[id-1];
    if (out->area!=id)
        return host.inject("still-mapped") ? B_OK : B_BAD_TEAM_ID;
    if (out->team!=getpid()) {
        if (host.inject("area-owner")) ++out->team;
        if (host.inject("area-size")) ++out->size;
        if (host.inject("area-writable")) out->protection|=B_WRITE_AREA;
        if (host.inject("area-executable")) out->protection|=B_EXECUTE_AREA;
    }
    if (id==2 && host.inject("clone-writable")) out->protection|=B_WRITE_AREA;
    return B_OK;
}

extern "C" status_t delete_area(area_id id)
{
    if (id!=1 && id!=2) return B_BAD_VALUE;
    auto& a=host.shared->area[id-1];
    if (a.team!=getpid() || munmap(a.address,a.size)) return B_ERROR;
    a={};
    return B_OK;
}
