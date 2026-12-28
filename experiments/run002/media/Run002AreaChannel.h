// SPDX-License-Identifier: MIT
// Serialized worker-to-worker transport for cooperating same-UID RenkuOS
// teams. OS.h ports are not capabilities. Use one reader per private port,
// an out-of-band session identifier and a preselected peer team. Neither
// endpoint may run in app_server's drawing or input loop.
#pragma once
#include "Run002PlaneProtocol.h"
#include <OS.h>
#include <string.h>
#include <unistd.h>

namespace n150_ipc {
namespace area {
enum : int32 { Hello=0x59415600, Offer, Cloned, Detached, Released };

inline bool owner(port_id port,team_id who)
{
    port_info i{};
    return port>=0 && who>0 && get_port_info(port,&i)==B_OK
        && i.port==port && i.team==who && i.capacity>0;
}

template<class T>
bool send(port_id port,team_id dst,int32 code,const T& value,bigtime_t deadline)
{
    return owner(port,dst) && system_time()<deadline
        && write_port_etc(port,code,&value,sizeof(value),B_ABSOLUTE_TIMEOUT,deadline)==B_OK;
}

template<class T>
bool receive(port_id port,team_id src,int32 expected,T& out,bigtime_t deadline)
{
    port_message_info info{};
    if (!owner(port,getpid()) || src<=0 || src==getpid() || system_time()>=deadline
        || get_port_message_info_etc(port,&info,B_ABSOLUTE_TIMEOUT,deadline)!=B_OK
        || info.size!=sizeof(T) || info.sender_team!=src || info.sender!=geteuid())
        return false;
    // The port API can truncate an incoming message. Also check the
    // envelope actually read, even after the single-reader peek.
    unsigned char bytes[sizeof(T)+1];
    int32 code=0;
    if (read_port_etc(port,&code,bytes,sizeof(bytes),B_ABSOLUTE_TIMEOUT,deadline)
        !=ssize_t(sizeof(T)) || code!=expected) return false;
    memcpy(&out,bytes,sizeof(T));
    return true;
}

struct Packet {
    uint64_t session;
    Frame frame;
    area_id source;
    uint32_t reserved;
};
static_assert(sizeof(Packet)==112,"unexpected area protocol ABI");

struct Endpoint {
    port_id inbox,outbox;
    team_id peer;
    uint64_t session;

    bool valid() const {
        return session && peer!=getpid() && inbox!=outbox
            && owner(inbox,getpid()) && owner(outbox,peer);
    }
    bool confirm(int32 code,const Packet& expected,bigtime_t deadline) const {
        Packet reply{};
        return receive(inbox,peer,code,reply,deadline)
            && !memcmp(&reply,&expected,sizeof(reply));
    }
};

inline size_t pageBytes(uint32_t bytes)
{
    return (size_t(bytes)+B_PAGE_SIZE-1)/B_PAGE_SIZE*B_PAGE_SIZE;
}

// The original area becomes cloneable only after the writer has finished.
// Never expose the clone until the writer has detached its original.
inline bool mapping(area_id id,team_id team,const Frame& f,bool original,void* address)
{
    area_info i{};
    const uint32 flags=B_READ_AREA|B_WRITE_AREA|B_EXECUTE_AREA|B_STACK_AREA|B_CLONEABLE_AREA;
    const uint32 expected=B_READ_AREA|(original?B_CLONEABLE_AREA:0);
    return id>=0 && get_area_info(id,&i)==B_OK && i.area==id && i.team==team
        && i.size==pageBytes(f.bytes) && (i.protection&flags)==expected
        && i.address && (!address || address==i.address);
}

class Object {
    area_id local=-1;
    void* memory=nullptr;
    Packet packet{};
    n150_media::LinearSurface storage{};
    enum class Phase { Empty, Pending, Filled, Reading, Done };
    Phase phase=Phase::Empty;
    Endpoint bound{};

    bool drop() {
        if (local<0 || delete_area(local)!=B_OK) return false;
        local=-1;
        memory=nullptr;
        return true;
    }
public:
    Object()=default;
    Object(const Object&)=delete;
    Object& operator=(const Object&)=delete;
    ~Object() { if (local>=0) delete_area(local); }

    template<class Fill>
    bool make(const Frame& f,Fill fill)
    {
        if (phase!=Phase::Empty || !f.layout(storage)) return false;
        phase=Phase::Pending;
        local=create_area("n150 output",&memory,B_ANY_ADDRESS,pageBytes(f.bytes),
            B_NO_LOCK,B_READ_AREA|B_WRITE_AREA);
        if (local<0 || !memory) return false;
        // The entire page-aligned extent is readable by the recipient.
        memset(memory,0,pageBytes(f.bytes));
        memcpy(memory,&f,sizeof(f));
        auto* p=static_cast<uint8_t*>(memory);
        if (!fill(p+storage.yOffset,p+storage.uvOffset)
            || set_area_protection(local,B_READ_AREA|B_CLONEABLE_AREA)!=B_OK
            || !mapping(local,getpid(),f,true,memory)) return false;
        packet.frame=f;
        packet.source=local;
        phase=Phase::Filled;
        return true;
    }

    // One absolute system_time() deadline for the entire transfer,
    // including the consumer's presentation fence. Failure after take()
    // leaves this order busy. Tear down the session, never retry in place.
    bool publish(const Endpoint& port,Order& order,bigtime_t deadline)
    {
        if (phase!=Phase::Filled || !port.valid() || !order.take(packet.frame.tag))
            return false;
        phase=Phase::Pending;
        packet.session=port.session;
        if (!send(port.outbox,port.peer,Offer,packet,deadline)
            || !port.confirm(Cloned,packet,deadline) || !drop()
            || !send(port.outbox,port.peer,Detached,packet,deadline)
            || !port.confirm(Released,packet,deadline) || !order.release(packet.frame.tag))
            return false;
        phase=Phase::Done;
        return true;
    }

    bool acquire(const Endpoint& port,Order& order,bigtime_t deadline)
    {
        if (phase!=Phase::Empty || !port.valid() || order.busy()) return false;
        phase=Phase::Pending;
        bound=port;
        auto& f=packet.frame;
        if (!receive(port.inbox,port.peer,Offer,packet,deadline)
            || packet.session!=port.session || packet.reserved || !f.layout(storage)
            || !order.take(f.tag) || !mapping(packet.source,port.peer,f,true,nullptr))
            return false;
        local=clone_area("n150 input",&memory,B_ANY_ADDRESS,B_READ_AREA,packet.source);
        if (!mapping(local,getpid(),f,false,memory) || !memory
            || !mapping(packet.source,port.peer,f,true,nullptr)
            || !send(port.outbox,port.peer,Cloned,packet,deadline)
            || !port.confirm(Detached,packet,deadline)) return false;
        area_info old{};
        // Renku's AddressSpaceReadLocker::SetFromArea returns B_BAD_TEAM_ID
        // for an absent ID, B_BAD_VALUE if it vanished while locking.
        const auto status=get_area_info(packet.source,&old);
        if ((status!=B_BAD_TEAM_ID && status!=B_BAD_VALUE)
            || !mapping(local,getpid(),f,false,memory) || memcmp(memory,&f,sizeof(f)))
            return false;
        phase=Phase::Reading;
        return true;
    }

    const Frame& frame() const { return packet.frame; }
    const n150_media::LinearSurface& layout() const { return storage; }
    const uint8_t* pixels() const {
        return phase==Phase::Reading ? static_cast<const uint8_t*>(memory) : nullptr;
    }
    // Call only after all readers (including GL) have completed. A lost
    // acknowledgement is terminal for this generation and its two ports.
    bool release(Order& order,const Tag& done,bigtime_t deadline)
    {
        if (phase!=Phase::Reading || !done.equals(packet.frame.tag) || !order.owns(done))
            return false;
        phase=Phase::Pending;
        if (!drop() || !send(bound.outbox,bound.peer,Released,packet,deadline)
            || !order.release(done)) return false;
        phase=Phase::Done;
        return true;
    }
};
}
}
