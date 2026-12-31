// SPDX-License-Identifier: MIT
#pragma once
#include "RenderFrameAbi.h"
#include <OS.h>
#include <fs_info.h>
#include <image.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>

// Only compiled into the opt-in TL18 measurement profile. No permanent
// service port. Each command runs a distinct, packaged foreground client.
namespace n150_qualification {
constexpr int32 requestCode=0x18750101,replyCode=0x18750102;
constexpr int64_t lifetime=15000000;
constexpr const char* tool="/boot/system/bin/n150_desktop_run";
constexpr const char* server="/boot/system/servers/app_server";
struct Request {
	uint32_t op;
	int32 reply;
	int64_t expiry;
};
struct Response {
	Request request;
	uint64_t completed;
	int64_t elapsed;
	uint32_t ok,reserved;
	uint64_t generation,client;
};
static_assert(sizeof(Request)==16 && sizeof(Response)==56,"TL18 local message");

inline const char* name(uint32_t op) {
	return op==N150_FRAME_VP9_0 ? "n150.tl18.vpzero":
		op==N150_FRAME_VP9_2 ? "n150.tl18.vptwo":
		op==N150_FRAME_HEVC_MAIN ? "n150.tl18.main":
		op==N150_FRAME_HEVC_MAIN10 ? "n150.tl18.main10":
		op==N150_FRAME_FINISH ? "n150.tl18.finish":
		op==N150_FRAME_VCS_IDR ? "n150.tl18.vcs":
		op==N150_FRAME_VCS_IP ? "n150.tl18.ip":
		op==N150_FRAME_RCS_DRAW ? "n150.tl18.rcs":nullptr;
}

// A port name or process name cannot authenticate its owner. Require the
// executing main image to refer to the regular file in the system package
// tree. No writable local copy, add-on, renamed executable or symlink.
inline bool packaged(team_id team,const char* path)
{
	struct stat st{};
	fs_info fs{};
	if (team<=0 || lstat(path,&st)!=0 || !S_ISREG(st.st_mode)
		|| !(st.st_mode&S_IXUSR) || (st.st_mode&(S_IWGRP|S_IWOTH)) || st.st_uid!=0
		|| fs_stat_dev(st.st_dev,&fs)!=B_OK || fs.dev!=st.st_dev
		|| strcmp(fs.fsh_name,"packagefs")) return false;
	int32 index=0;
	image_info image{};
	while (get_next_image_info(team,&index,&image)==B_OK) {
		if (image.type==B_APP_IMAGE)
			return image.device==st.st_dev && image.node==st.st_ino
				&& image.text && image.text_size>0;
	}
	return false;
}

inline bool owner(port_id port,team_id team)
{
	port_info info{};
	return port>=0 && team>0 && get_port_info(port,&info)==B_OK && info.port==port
		&& info.team==team && info.capacity==1;
}

template<class Message>
bool consume(port_id port,team_id team,int32 expected,Message& value)
{
	port_message_info info{};
	if (get_port_message_info_etc(port,&info,B_RELATIVE_TIMEOUT,0)!=B_OK
		|| info.size!=sizeof(Message) || info.sender_team!=team || info.sender!=geteuid())
		return false;
	uint8_t data[sizeof(Message)+1];
	int32 code=0;
	if (read_port_etc(port,&code,data,sizeof(data),B_RELATIVE_TIMEOUT,0)
		!=ssize_t(sizeof(Message)) || code!=expected) return false;
	memcpy(&value,data,sizeof(value));
	return true;
}

// The app_server drawing thread already holds the desktop binding. Check
// only after acquiring the frame fd. Never wait for a port or accept a
// device name, object handle, command buffer or address from the sender.
template<class Client>
void service(Client& client)
{
	const uint32_t operations[]={N150_FRAME_VCS_IDR,N150_FRAME_RCS_DRAW,N150_FRAME_VCS_IP,
		N150_FRAME_HEVC_MAIN,N150_FRAME_HEVC_MAIN10,N150_FRAME_VP9_0,N150_FRAME_VP9_2,N150_FRAME_FINISH};
	for (const auto op:operations) {
		const port_id port=find_port(name(op));
		port_info pi{};
		if (port<0 || get_port_info(port,&pi)!=B_OK || pi.capacity!=1 || pi.queue_count!=1
			|| pi.port!=port || strcmp(pi.name,name(op)) || pi.team<=0
			|| pi.team==getpid() || !packaged(pi.team,tool)) continue;
		Request q{};
		if (!consume(port,pi.team,requestCode,q) || q.op!=op || q.reply==port
			|| !owner(q.reply,pi.team) || !owner(port,pi.team)) continue;
		const auto start=system_time();
		if (start<0 || q.expiry<=start || q.expiry-start>lifetime) continue;
		const auto& traffic=client.traffic();
		Response result{q,traffic.completed,0,0,0,traffic.generation,traffic.client};
		result.ok=client.qualify(op);
		result.elapsed=system_time()-start;
		if (owner(q.reply,pi.team))
			write_port_etc(q.reply,replyCode,&result,sizeof(result),B_RELATIVE_TIMEOUT,0);
		return;
	}
}

class Command {
public:
	Command()=default;
	Command(const Command&)=delete;
	Command& operator=(const Command&)=delete;
	~Command() {
		if (inbox>=0) delete_port(inbox);
		if (request.reply>=0) delete_port(request.reply);
	}
	bool start(uint32_t op)
	{
		const auto now=system_time();
		if (inbox>=0 || !name(op) || now<0 || now>INT64_MAX-lifetime
			|| !packaged(getpid(),tool) || find_port(name(op))>=0) return false;
		inbox=create_port(1,name(op));
		if (inbox<0 || find_port(name(op))!=inbox) return false;
		request={op,create_port(1,"n150.tl18.reply"),now+lifetime};
		sent=request.reply>=0 && write_port_etc(inbox,requestCode,&request,
			sizeof(request),B_RELATIVE_TIMEOUT,0)==B_OK;
		return sent;
	}
	// 0 pending, 1 valid reply including a possible refusal, -1 lost/ended.
	// A receipt is delivered at most once; never publish unchecked data.
	int poll(Response& response)
	{
		response={};
		if (!sent || terminal) return -1;
		const auto now=system_time();
		if (now<0 || now>=request.expiry) { terminal=true; return -1; }
		const auto count=port_count(request.reply);
		if (count==0) return 0;
		terminal=true;
		if (count!=1) return -1;
		port_message_info message{};
		Response candidate{};
		if (get_port_message_info_etc(request.reply,&message,B_RELATIVE_TIMEOUT,0)!=B_OK
			|| !packaged(message.sender_team,server)
			|| !consume(request.reply,message.sender_team,replyCode,candidate)
			|| memcmp(&candidate.request,&request,sizeof(request)) || candidate.ok>1
			|| !candidate.generation || !candidate.client || candidate.client>UINT32_MAX
			|| candidate.reserved || candidate.elapsed<0 || candidate.elapsed>lifetime) return -1;
		response=candidate;
		return 1;
	}
private:
	port_id inbox=-1;
	Request request{0,-1,0};
	bool sent=false,terminal=false;
};
}
