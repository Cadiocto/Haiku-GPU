// SPDX-License-Identifier: MIT
// Real processes and pipes stand in for the Interface Kit transport.
// The launcher, two requests and both RGB comparisons are production code.
#include <cstdlib>
#include <csignal>
#include <cstring>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <poll.h>
#include <thread>
#include <atomic>

static int sender;
#include "kit.inc"

struct team_info { int team,parent; };

static int get_team_info(int id,team_info* info) {
    // Only the two participants in this test, our actual parent or our sender.
    assert(id==getppid() || id==sender);
    char path[80];
    snprintf(path,sizeof(path),"/proc/%d/status",id);
    FILE* f=fopen(path,"r");
    if (!f) return B_ERROR;
    char line[256];
    int p=0;
    while (fgets(line,sizeof(line),f)) if(sscanf(line,"PPid: %d",&p)==1) break;
    fclose(f);
    if (!p) return B_ERROR;
    *info={id,p};
    return B_OK;
}

// Draw only after the launcher yields, including after Hide/Show.
static void snooze(int us)
{
    assert(us==10000 && visible && pendingDraw && instance && instance->view);
    pendingDraw=false;
    instance->view->Draw({0,0,95,63});
}
struct Request { int owner,pid,parent; uint32_t what; };
struct Answer { uint32_t what; int team,thread; uint64_t old,next; };
int BMessenger::SendMessage(BMessage* m,BMessage* reply,int send,int receive)
{
    assert(send>0 && receive>send);
    const int inbound=atoi(getenv("INCOMING"));
    const int outbound=atoi(getenv("OUTGOING"));
    Request q{target,getpid(),getppid(),m->what};
    Answer a{};
    if (write(outbound,&q,sizeof(q))!=sizeof(q) || read(inbound,&a,sizeof(a))!=sizeof(a)) return B_ERROR;
    reply->what=a.what;
    reply->fields["team"]=a.team;
    reply->fields["thread"]=a.thread;
    reply->fields["old"]=a.old;
    reply->fields["new"]=a.next;
    return B_OK;
}
#include "N150RetainedWindow.h"
constexpr char guard[]="guard";
constexpr char script[]="run.sh";
static int dialog=1;
static int reports=0;
static std::atomic<bool> confirmed{false};
static bool readyScreen() { return true; }
static bool occupied() { return false; }
static int report(int code,bool existing) { assert(!visible && !windows && !existing); ++reports; return code; }
static int notice(const char*,bool confirm,bool error=false) {
    if (confirm) {
        assert(visible && windows==1 && samples==1);
        confirmed=true;
    }
    else assert(error);
    return dialog;
}
#include "launch.inc"

int main(int argc,char** argv) {
    alarm(20);
#include "commands.inc"
    assert(argc==1);
    int in[2],out[2];
    assert(pipe(in)==0 && pipe(out)==0);
    assert(setenv("INCOMING",std::to_string(out[0]).c_str(),1)==0);
    assert(setenv("OUTGOING",std::to_string(in[1]).c_str(),1)==0);
    for (const int choice : {0,-1,1}) {
        for (auto mode : {Good,BadReturn,FailBound}) {
            if (choice!=1 && mode!=Good) continue;
            n150_retained::Session s;
            fault=mode;
            confirmed=false;
            dialog=choice;
            samples=shows=reports=0;
            int rc=-1,steps=0;
            std::atomic<bool> done{false};
            std::thread worker([&] {rc=launch(s); done=true;});
            while(!done) {
                pollfd pending{in[0],POLLIN,0};
                if (poll(&pending,1,25)!=1) continue;
                Request q{};
                assert(read(in[0],&q,sizeof(q))==sizeof(q));
                assert(confirmed.load());
                sender=q.pid;
                assert(q.owner==getpid() && q.pid!=getpid() && q.pid!=q.parent && q.parent!=getpid());
                team_info child{};
                assert(get_team_info(sender,&child)==0 && child.parent==q.parent);
                BMessage query(q.what),reply;
                answer=&reply;
                const bool first=steps++==0;
                assert(q.what==(first?n150_retained::active:n150_retained::returned));
                assert(windows==1 && visible==first);
                assert(s.dispatch(&query) && !visible);
                answer=nullptr;
                Answer a{reply.what,reply.GetInt32("team",0),reply.GetInt32("thread",0),
                    reply.GetUInt64("old",0),reply.GetUInt64("new",0)};
                assert(write(out[1],&a,sizeof(a))==sizeof(a));
            }
            worker.join();
            assert(!windows && !visible && access(guard,F_OK)<0);
            if (choice==1) {
                assert(steps==(mode==FailBound?1:2) && reports==1 && rc==(mode==Good?0:1));
                assert(samples==(mode==FailBound?3:5));
                printf("LAUNCH stage=%s child_steps=%d samples=%d status=%d hidden=1\n",
                    mode==Good?"normal":mode==FailBound?"active_error":"return_error",steps,samples,rc);
            } else {
                assert(steps==0 && !reports && rc==(choice==0?130:1));
                printf("LAUNCH dialog=%d child_steps=0 samples=%d status=%d hidden=1\n",choice,samples,rc);
            }
        }
    }
    for (const int fd : {in[0], in[1], out[0], out[1]}) assert(close(fd)==0);
}
