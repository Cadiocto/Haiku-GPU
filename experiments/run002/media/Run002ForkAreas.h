// SPDX-License-Identifier: MIT
// Bootstrap two worker processes before any threads or graphics contexts.
// Production users with separately started teams supply their own Endpoint.
#pragma once
#include "Run002AreaChannel.h"
#include <errno.h>
#include <sys/wait.h>

namespace n150_ipc {
namespace area {
template<class Producer,class Consumer>
bool runPair(Producer produce,Consumer consume)
{
    const team_id parent=getpid();
    const port_id input=create_port(2,"n150 frame input");
    if (input<0) return false;
    const uint64_t session=(uint64_t(parent)<<32)^uint64_t(system_time());
    const pid_t child=fork();
    if (child<0) {
        delete_port(input);
        return false;
    }
    if (child==0) {
        const port_id receipt=create_port(2,"n150 frame receipt");
        const Endpoint worker{receipt,input,parent,session};
        const bool ok=worker.valid()
            && send(input,parent,Hello,receipt,system_time()+5000000)
            && produce(worker);
        const bool closed=receipt>=0 && delete_port(receipt)==B_OK;
        _exit(ok && closed ? 0 : 1);
    }
    port_id receipt=-1;
    const bool ready=receive(input,child,Hello,receipt,system_time()+5000000);
    const Endpoint reader{input,receipt,child,session};
    const bool ok=ready && reader.valid() && consume(reader);
    const bool closed=delete_port(input)==B_OK;
    int status=0;
    pid_t waited;
    do { waited=waitpid(child,&status,0); } while (waited<0 && errno==EINTR);
    return ok && closed && waited==child && WIFEXITED(status) && WEXITSTATUS(status)==0;
}
}
}
