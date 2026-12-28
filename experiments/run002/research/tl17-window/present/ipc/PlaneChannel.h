// SPDX-License-Identifier: MIT
// Linux reference transport. One serialized producer and one compositor
// on an inherited SOCK_SEQPACKET pair. Metadata and both YUV planes live
// in the same immutable object. No process-specific addresses or GL names.
#pragma once
#include "../../../../media/Run002PlaneProtocol.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace n150_ipc {
constexpr int seals=F_SEAL_SHRINK|F_SEAL_GROW|F_SEAL_WRITE|F_SEAL_SEAL;

inline bool sendObject(int socket,const Frame& frame,int fd)
{
    alignas(cmsghdr) unsigned char c[CMSG_SPACE(sizeof(int))]{};
    iovec iov{const_cast<Frame*>(&frame),sizeof(frame)};
    msghdr m{};
    m.msg_iov=&iov;
    m.msg_iovlen=1;
    m.msg_control=c;
    m.msg_controllen=sizeof(c);
    auto* a=CMSG_FIRSTHDR(&m);
    a->cmsg_level=SOL_SOCKET;
    a->cmsg_type=SCM_RIGHTS;
    a->cmsg_len=CMSG_LEN(sizeof(fd));
    memcpy(CMSG_DATA(a),&fd,sizeof(fd));
    ssize_t n;
    do { n=sendmsg(socket,&m,MSG_NOSIGNAL); } while (n<0 && errno==EINTR);
    return n==ssize_t(sizeof(frame));
}

class PlaneObject {
    int fd=-1;
    void* data=MAP_FAILED;
    Frame head{};
    n150_media::LinearSurface storage{};
public:
    PlaneObject()=default;
    PlaneObject(const PlaneObject&)=delete;
    PlaneObject& operator=(const PlaneObject&)=delete;
    ~PlaneObject() { if (data!=MAP_FAILED) munmap(data,head.bytes); if (fd>=0) close(fd); }

    // Fill borrows the writable mapping only during construction. Publish
    // becomes possible only after the mapping is gone and seals are set.
    template<class Fill>
    bool make(const Frame& f,Fill fill) {
        if (fd!=-1 || !f.layout(storage)) return false;
        fd=memfd_create("n150-frame",MFD_CLOEXEC|MFD_ALLOW_SEALING);
        if (fd<0 || ftruncate(fd,f.bytes)) return false;
        auto* p=mmap(nullptr,f.bytes,PROT_WRITE|PROT_READ,MAP_SHARED,fd,0);
        if (p==MAP_FAILED) return false;
        memcpy(p,&f,sizeof(f));
        const bool ok=fill(static_cast<uint8_t*>(p)+storage.yOffset,
                           static_cast<uint8_t*>(p)+storage.uvOffset);
        if (munmap(p,f.bytes) || !ok || fcntl(fd,F_ADD_SEALS,seals)) return false;
        head=f;
        return true;
    }
    bool publish(int socket,Order& order) const {
        return fd>=0 && head.abi==version && order.take(head.tag) && sendObject(socket,head,fd);
    }
    bool receive(int socket,Order& order) {
        if (fd!=-1 || data!=MAP_FAILED) return false;
        Frame f{};
        iovec iov{&f,sizeof(f)};
        alignas(cmsghdr) unsigned char c[CMSG_SPACE(sizeof(int)*2)]{};
        msghdr m{};
        m.msg_iov=&iov;
        m.msg_iovlen=1;
        m.msg_control=c;
        m.msg_controllen=sizeof(c);
        ssize_t n;
        do { n=recvmsg(socket,&m,MSG_CMSG_CLOEXEC); } while (n<0 && errno==EINTR);
        if (n<0) return false;
        unsigned count=0;
        bool malformed=false;
        for (auto* a=CMSG_FIRSTHDR(&m);a;a=CMSG_NXTHDR(&m,a)) {
            if (a->cmsg_level!=SOL_SOCKET || a->cmsg_type!=SCM_RIGHTS
                || a->cmsg_len<CMSG_LEN(sizeof(int))) { malformed=true; continue; }
            for (size_t i=0;i+sizeof(int)<=a->cmsg_len-CMSG_LEN(0);i+=sizeof(int)) {
                int received;
                memcpy(&received,CMSG_DATA(a)+i,sizeof(int));
                if (++count==1) fd=received;
                else close(received);
            }
        }
        if (count!=1 || malformed || n!=ssize_t(sizeof(f)) || m.msg_flags&(MSG_TRUNC|MSG_CTRUNC)
            || !f.layout(storage)) return false;
        struct stat st{};
        // Check seals before size. A mutable fd could otherwise shrink
        // after fstat, including between the header and the GL upload.
        if (fcntl(fd,F_GET_SEALS)!=seals || fstat(fd,&st) || !S_ISREG(st.st_mode)
            || st.st_size!=off_t(f.bytes)) return false;
        auto* p=mmap(nullptr,f.bytes,PROT_READ,MAP_SHARED,fd,0);
        if (p==MAP_FAILED) return false;
        if (memcmp(&f,p,sizeof(f)) || !order.take(f.tag)) {
            munmap(p,f.bytes);
            return false;
        }
        data=p;
        head=f;
        return true;
    }
    const Frame& frame() const { return head; }
    const uint8_t* pixels() const { return data==MAP_FAILED ? nullptr : static_cast<const uint8_t*>(data); }
    const n150_media::LinearSurface& layout() const { return storage; }
    int descriptor() const { return fd; }
};
}
