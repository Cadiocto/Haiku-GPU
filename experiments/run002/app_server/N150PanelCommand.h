// SPDX-License-Identifier: MIT
#pragma once
#include "N150Qualification.h"

// Extra, opt-in RAM suite only. No persistent port. The packaged tool
// queues one fixed operation before registering a separate BApplication.
// The server receives it from the owner of the actual application ports.
namespace n150_command {
constexpr char signature[]="application/x-vnd.RenkuOS-N150Panel";
constexpr char inboxName[]="n150.tl18.panel";
constexpr int32 sendCode=0x18750111, answerCode=0x18750112;
enum : uint32_t { Start=1, Stop=2 };
enum : uint32_t { Idle=0, Attempted=1, Returned=2 };
using n150_qualification::Request;
using n150_qualification::owner;
using n150_qualification::consume;
using n150_qualification::packaged;
using n150_qualification::lifetime;
using n150_qualification::tool;
using n150_qualification::server;

struct Answer {
    Request request;
    uint32_t ok,reserved;
};
static_assert(sizeof(Answer)==24,"RAM session receipt");

class Call {
    port_id inbox=-1;
    Request q{0,-1,0};
    bool sent=false;
public:
    Call()=default;
    Call(const Call&)=delete;
    Call& operator=(const Call&)=delete;
    ~Call()
    {
        if (inbox>=0) delete_port(inbox);
        if (q.reply>=0) delete_port(q.reply);
    }
    bool open(uint32_t op)
    {
        const auto now=system_time();
        if (inbox>=0 || (op!=Start && op!=Stop) || now<0 || now>INT64_MAX-lifetime
            || !packaged(getpid(),tool) || find_port(inboxName)>=0) return false;
        inbox=create_port(1,inboxName);
        if (inbox<0 || find_port(inboxName)!=inbox) return false;
        q={op,create_port(1,"n150.tl18.panel.reply"),now+lifetime};
        sent=q.reply>=0 && write_port_etc(inbox,sendCode,&q,sizeof(q),B_RELATIVE_TIMEOUT,0)==B_OK;
        return sent;
    }
    // A positive return certifies only the app_server method's result.
    // The persistent hardware evidence has separate, stricter checks.
    int poll()
    {
        if (!sent) return -1;
        const auto now=system_time();
        const int count=port_count(q.reply);
        if (!count && now>=0 && now<q.expiry) return 0;
        sent=false;
        port_message_info source{};
        Answer a{};
        if (now<0 || now>=q.expiry || count!=1
            || get_port_message_info_etc(q.reply,&source,B_RELATIVE_TIMEOUT,0)!=B_OK
            || !packaged(source.sender_team,server)
            || !consume(q.reply,source.sender_team,answerCode,a)
            || memcmp(&q,&a.request,sizeof(q)) || a.reserved || a.ok!=1) return -1;
        return 1;
    }
};

inline bool applicationPort(port_id id,team_id team)
{
    port_info pi{};
    return id>=0 && get_port_info(id,&pi)==B_OK && pi.port==id && pi.team==team;
}

// Called after AS_CREATE_APP succeeds, outside fApplicationsLock. The
// desktop looper serializes this state. Each desktop owns its own history.
template<class DesktopType>
void dispatch(DesktopType& desktop,uint32_t& phase,const char* appSignature,
    team_id team,port_id link,port_id looper)
{
    if (!appSignature || strcmp(appSignature,signature) || team<=0 || team==getpid()
        || link==looper || !applicationPort(link,team) || !applicationPort(looper,team)
        || !packaged(team,tool)) return;
    const auto port=find_port(inboxName);
    port_info pi{};
    if (port<0 || port==link || port==looper || get_port_info(port,&pi)!=B_OK
        || pi.team!=team || pi.port!=port || pi.capacity!=1 || pi.queue_count!=1
        || strcmp(pi.name,inboxName)) return;
    Request q{};
    if (!consume(port,team,sendCode,q) || (q.op!=Start && q.op!=Stop)
        || q.reply==port || q.reply==link || q.reply==looper) return;
    const auto current=[&] {
        const auto now=system_time();
        return now>=0 && now<q.expiry && q.expiry-now<=lifetime && owner(q.reply,team)
            && owner(port,team) && applicationPort(link,team) && applicationPort(looper,team)
            && packaged(team,tool);
    };
    if (!current()) return;
    bool ok=false;
    if (q.op==Start && phase==Idle) {
        const auto epoch=desktop.PendingCompositionEpoch();
        if (epoch && current()) {
            phase=Attempted;
            ok=desktop.VerifyBoundComposition(epoch);
        }
    } else if (q.op==Stop && phase==Attempted) {
        ok=desktop.StopBoundComposition();
        if (ok) phase=Returned;
    }
    const Answer answer{q,uint32_t(ok),0};
    const bool acknowledged=current() && write_port_etc(q.reply,answerCode,
        &answer,sizeof(answer),B_RELATIVE_TIMEOUT,0)==B_OK;
    // Do not leave an accepted session running if its launcher vanished.
    if (!acknowledged && ok && q.op==Start && desktop.StopBoundComposition())
        phase=Returned;
}
} // namespace n150_command
